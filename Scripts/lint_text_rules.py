"""The `skeleton-` rules that read the source as text, for what clang-tidy has no check for.

Lint decisions 52 to 56 and 63 to 81. The by-value rule is `lint_value_parameters`, the raw-pointer rules are
`lint_raw_pointers`.
"""

from __future__ import annotations

import re
from bisect import bisect_right
from collections.abc import Callable, Iterator, Sequence
from functools import partial
from itertools import accumulate
from typing import NamedTuple

from lint_files import GUARDS, Finding, in_solver, in_tests
from lint_raw_pointers import beyond_boundary_offsets, raw_pointer_member_offsets, raw_pointer_offsets
from lint_scopes import ATTRIBUTES, at_namespace_scope, in_function_body, without_arguments
from lint_source import DIRECTIVE, Source, blank, line_of
from lint_value_parameters import value_parameter_offsets

PRAGMA_ONCE_CHECK = "skeleton-pragma-once"
FILE_NAME_CHECK = "skeleton-file-name"
SUPPRESSION = "suppression"
SUPPRESSION_CHECK = f"skeleton-{SUPPRESSION}"
RAW_POINTER_MEMBER = "raw-pointer-member"
RAW_POINTER_MEMBER_CHECK = f"skeleton-{RAW_POINTER_MEMBER}"


def everywhere(_path: str) -> bool:
    return True


def in_production(path: str) -> bool:
    return not in_tests(path)


def outside_guard(path: str) -> bool:
    return path not in GUARDS


def in_solver_header(path: str) -> bool:
    return in_solver(path) and path.endswith(".h")


def outside_solver_header(path: str) -> bool:
    return not in_solver_header(path)


Offsets = Callable[[str], Iterator[int]]
Spans = Callable[[str], Iterator[tuple[int, int]]]  # where in a text something stands


class Rule(NamedTuple):
    check: str
    applies: Callable[[str], bool]
    offsets: Offsets  # where in the text it reads the rule is broken


def pattern_spans(pattern: str, text: str) -> Iterator[tuple[int, int]]:
    return (match.span() for match in re.finditer(pattern, text))


def spans_of(pattern: str) -> Spans:
    return partial(pattern_spans, pattern)


def matched_offsets(pattern: re.Pattern[str], exempt: Sequence[Spans], text: str) -> Iterator[int]:
    """Where the pattern matches outside what is exempt, at its group named `hit` where it has one."""
    for spans in exempt:
        for start, end in spans(text):
            text = text[:start] + blank(text[start:end]) + text[end:]
    for match in pattern.finditer(text):
        yield match.start("hit") if "hit" in pattern.groupindex else match.start()


def matching(pattern: str, flags: int = 0, exempt: Sequence[Spans] = ()) -> Offsets:
    return partial(matched_offsets, re.compile(pattern, re.MULTILINE | flags), exempt)


def rule(name: str, applies: Callable[[str], bool], offsets: Offsets) -> Rule:
    return Rule(f"skeleton-{name}", applies, offsets)


# -- template lists ----------------------------------------------------------------------------------------------------

TEMPLATE_OPENING = re.compile(r"(?:\btemplate\s*|\]\s*)(?=<)")  # a template's list, or a template lambda's
ANGLE_TOKEN = re.compile(r"->|[<>();{}]")


def closing_angle(text: str, opening: int) -> int | None:
    """Past the `>` that closes the `<` at `opening`, parentheses skipped; None where the statement ends first."""
    angles = parentheses = 0
    for match in ANGLE_TOKEN.finditer(text, opening):
        token = match[0]
        if token == "(":
            parentheses += 1
        elif token == ")" and parentheses:
            parentheses -= 1
        elif token in (")", ";", "{", "}") and not parentheses:
            return None
        elif token in ("<", ">") and not parentheses:
            angles += 1 if token == "<" else -1
            if not angles:
                return match.end()
    return None


def template_lists(text: str) -> Iterator[tuple[int, int]]:
    for opening in TEMPLATE_OPENING.finditer(text):
        end = closing_angle(text, opening.end())
        if end is not None:
            yield opening.end(), end


# -- static state ------------------------------------------------------------------------------------------------------

# `const` makes the object constant unless a `*` follows it, which leaves the pointer itself writable.
CONSTANT = re.compile(r"\bconstexpr\b|\bconst\b(?![^*]*\*)")
STATEMENT_START = r"(?<![^;{}])"
STATIC_DECLARATION = re.compile(
    STATEMENT_START + r"(?P<before>[^;{}]*?)(?P<hit>\bstatic\b)\s*" + ATTRIBUTES
    + r"(?P<after>[^;={(]*)(?P<end>[;={(])")
THREAD_LOCAL = re.compile(r"\bthread_local\b")


def mutable_static_offsets(code: str) -> Iterator[int]:
    """`thread_local`, and each `static` that declares an object which can change."""
    yield from matched_offsets(THREAD_LOCAL, (), code)
    for declaration in STATIC_DECLARATION.finditer(code):
        if CONSTANT.search(without_arguments(f"{declaration['before']} {declaration['after']}")):
            continue
        # A parenthesis opens a parameter list, but within a function body it opens an initialiser.
        if declaration["end"] != "(" or in_function_body(code, declaration.start("hit")):
            yield declaration.start("hit")


def static_function_offsets(code: str) -> Iterator[int]:
    """Each `static` at namespace scope whose first parenthesis comes before any `=`: a function of internal linkage."""
    for declaration in STATIC_DECLARATION.finditer(code):
        if declaration["end"] == "(" and at_namespace_scope(code, declaration.start("hit")):
            yield declaration.start("hit")


# -- line continuations ------------------------------------------------------------------------------------------------

LINE_CONTINUATION = re.compile(r"\\\n")


def joined(offsets: Offsets) -> Offsets:
    """The rule read with each backslash-newline removed, as translation phase 2 splices them, at original offsets."""

    def offsets_of_joined(text: str) -> Iterator[int]:
        pieces = LINE_CONTINUATION.split(text)
        joined_starts = list(accumulate((len(piece) for piece in pieces[:-1]), initial=0))
        for offset in offsets("".join(pieces)):
            # The piece holding the offset starts that many continuations further on in the original.
            yield offset + 2 * (bisect_right(joined_starts, offset) - 1)

    return offsets_of_joined


# -- the rules ---------------------------------------------------------------------------------------------------------

HOST_MACROS = "check|verify|ensure|min|max|near|far|small|interface"
NOT_QUALIFIED = r"(?<!::)"
NOT_PARENTHESISED = r"(?!\s*\))"
USING_ENUM = r"\busing\s+enum\b"  # it declares no enum
DELETED_FUNCTION = r"=\s*delete\b"
NEW_HEADER = r"<new>"
CONDITION_DECLARATION = r"\b(?:if|while|for|switch)\s*(?:constexpr\s*)?\(\s*(?:const\s+)?bool\b"
# By value or by reference to const: a reference that can be written through reports, and names no mode.
BOOL_PARAMETER = (r"[(,]\s*" + ATTRIBUTES + r"(?P<hit>(?:const\s+bool|bool\s+const)(?:\s*&|\b)|bool\b)\s*"
                  + ATTRIBUTES + r"[a-z_]\w*\s*" + ATTRIBUTES + r"[,)=]")
MATH = "a?(?:sin|cos|tan)h?|atan2|exp|exp2|expm1|log|log2|log10|log1p|pow|hypot|cbrt|erf|erfc|lgamma|tgamma"
NOT_A_MEMBER_OR_QUALIFIED = r"(?<![\w.:>])"
AMBIENT_HEADERS = r"chrono|ctime|time\.h|random|locale|clocale|locale\.h|thread|future|execution"
NOT_ONCE = r"(?![ \t]+once[ \t]*$)"

# Read code with comments and literal contents blanked.
CODE_RULES = (
    rule("host-macro-name", everywhere,
         matching(rf"{NOT_QUALIFIED}\b(?:{HOST_MACROS})\b|::(?:min|max)\b{NOT_PARENTHESISED}")),
    rule("enum-class", everywhere, matching(r"\benum\b(?!\s+class\b)", exempt=(spans_of(USING_ENUM),))),
    rule("implicit-capture", everywhere, matching(r"\[\s*[&=]\s*[,\]]")),
    rule("bool-parameter", everywhere,
         matching(BOOL_PARAMETER, exempt=(template_lists, spans_of(CONDITION_DECLARATION)))),
    rule("value-parameter", everywhere, value_parameter_offsets),
    rule("new-delete", everywhere,
         matching(r"\bnew\b|\bdelete\b", exempt=(spans_of(DELETED_FUNCTION), spans_of(NEW_HEADER)))),
    rule("anonymous-namespace", everywhere, matching(r"\bnamespace\s*\{")),
    rule("mutable-static", everywhere, mutable_static_offsets),
    rule("static-function", everywhere, static_function_offsets),
    rule("raw-pointer", outside_solver_header, raw_pointer_offsets),
    rule("raw-pointer", in_solver_header, beyond_boundary_offsets),
    rule(RAW_POINTER_MEMBER, everywhere, raw_pointer_member_offsets),
    rule("forced-inline", everywhere, matching(r"\b__forceinline\b|\bforceinline\b|\balways_inline\b")),
    rule("float-type", in_solver, matching(r"\bfloat\b|\blong\s+double\b")),
    rule("unstable-sort", in_solver,
         matching(r"\bstd::(?:ranges::)?(?:sort|stable_sort|partial_sort|partial_sort_copy|nth_element|sort_heap)\b"
                  r"|\bqsort\b")),
    rule("ambient-header", in_solver, matching(rf"{DIRECTIVE}[ \t]*include[ \t]*[<\"](?:{AMBIENT_HEADERS})[>\"]")),
    rule("test-seam", in_production,
         matching(r"(?<![A-Za-z0-9])(?:for_testing|test_seam|test_only|test_hook)|\bFRIEND_TEST\b", re.IGNORECASE)),
    rule("static-registration", in_tests,
         matching(r"\b(?:(?:GTEST_)?TEST(?:_F|_P)?|TYPED_TEST\w*|INSTANTIATE_\w+|REGISTER_TYPED_TEST\w*)\s*\(")),
    rule("hidden-red", in_tests,
         matching(r"\bGTEST_SKIP\b|\bDISABLED_|\b(?:EXPECT|ASSERT)_(?:NON)?FATAL_FAILURE|gtest-spi\.h"
                  r"|\bScopedFakeTestPartResultReporter\b")),
    rule("hidden-tolerance", in_tests, matching(r"\b(?:EXPECT|ASSERT)_(?:DOUBLE|FLOAT)_EQ\b")),
    rule("platform-math", everywhere,
         matching(rf"\bstd::(?:{MATH})[fl]?\b|{NOT_A_MEMBER_OR_QUALIFIED}(?:::)?(?:{MATH})[fl]?\s*\(")),
    rule(SUPPRESSION, everywhere,
         joined(matching(r"__clang_analyzer__|__clang_tidy__|\b(?:clang|gsl)::suppress\b"
                         r"|\[\[\s*using\s+(?:clang|gsl)\s*:[^\]]*\bsuppress\b"
                         r"|__attribute__\s*\(\(\s*(?:__)?suppress|__declspec\s*\([^;{}]*?\bsuppress\b"
                         r"|\b(?:__)?no_sanitize|\b_Pragma\b|\b__pragma\b"))),
    rule(SUPPRESSION, outside_guard, joined(matching(rf"{DIRECTIVE}[ \t]*pragma\b{NOT_ONCE}"))),
)
# Read each comment.
COMMENT_RULES = (
    rule("section-comment", everywhere, matching(r"\A(?://|/\*)[ \t]*(?:[-=*#~_/]{3,}|(?:end)?region\b)")),
    rule("commented-code", everywhere, matching(r"\A(?://.*[;{}][ \t]*|/\*[\s\S]*[;{}]\s*\*/)\Z")),
)
# Read the source as it stands, as each of these acts from inside a comment or a literal.
SOURCE_RULES = (
    rule(SUPPRESSION, everywhere, joined(matching(r"NOLINT|clang-format[ \t]+(?:off|on)|IWYU[ \t]+pragma"))),
)
CHECKS = frozenset({each.check for each in (*CODE_RULES, *COMMENT_RULES, *SOURCE_RULES)}
                   | {PRAGMA_ONCE_CHECK, FILE_NAME_CHECK})

PRAGMA_ONCE = re.compile(rf"{DIRECTIVE}[ \t]*pragma[ \t]+once\b", re.MULTILINE)
PATH_PART = re.compile(r"[a-z][a-z0-9_]*(?:\.h|\.cpp)?")


def pragma_once_findings(relative: str, code: str) -> list[Finding]:
    """Every header includes once but the two guards, which each source of a unity build applies again."""
    if not relative.endswith(".h"):
        return []
    guarded = PRAGMA_ONCE.search(code)
    if relative in GUARDS:
        if not guarded:
            return []
        line = line_of(code, guarded.start())
        return [Finding(relative, line, PRAGMA_ONCE_CHECK, "a guard carries no include guard")]
    return [] if guarded else [Finding(relative, 1, PRAGMA_ONCE_CHECK, "a header needs #pragma once")]


def text_findings(relative: str, source: Source) -> list[Finding]:
    readings = [(CODE_RULES, 1, source.code), (SOURCE_RULES, 1, source.text),
                *((COMMENT_RULES, line, comment) for line, comment in source.comments)]
    found = [Finding(relative, first + line_of(read, offset) - 1, each.check, "refused by a text rule")
             for rules, first, read in readings
             for each in rules if each.applies(relative)
             for offset in each.offsets(read)]
    found += pragma_once_findings(relative, source.code)
    if not all(PATH_PART.fullmatch(part) for part in relative.split("/")):
        found.append(Finding(relative, 1, FILE_NAME_CHECK, "files and directories are snake_case"))
    return found
