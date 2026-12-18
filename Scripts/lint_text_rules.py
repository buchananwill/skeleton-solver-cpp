"""The `skeleton-` rules that read the source as text, for what clang-tidy has no check for.

Lint decisions 52 to 56 and 63 to 81. The by-value rule is `lint_value_parameters`, the raw-pointer rules are
`lint_raw_pointers` and the static rules are `lint_statics`.
"""

from __future__ import annotations

import re
from bisect import bisect_right
from collections.abc import Callable, Iterator, Sequence
from functools import partial
from itertools import accumulate
from typing import NamedTuple

from lint_files import GUARDS, Finding, in_solver, in_tests, is_header
from lint_raw_pointers import beyond_boundary_offsets, raw_pointer_member_offsets, raw_pointer_offsets
from lint_scopes import ATTRIBUTES
from lint_source import DIRECTIVE, Source, blank, line_of
from lint_statics import mutable_static_offsets, static_function_offsets
from lint_value_parameters import value_parameter_offsets

PRAGMA_ONCE_CHECK = "skeleton-pragma-once"
FILE_NAME_CHECK = "skeleton-file-name"
SUPPRESSION = "suppression"
SUPPRESSION_CHECK = f"skeleton-{SUPPRESSION}"
RAW_POINTER = "raw-pointer"
RAW_POINTER_MEMBER = f"{RAW_POINTER}-member"
RAW_POINTER_MEMBER_CHECK = f"skeleton-{RAW_POINTER_MEMBER}"


def everywhere(_path: str) -> bool:
    return True


def in_production(path: str) -> bool:
    return not in_tests(path)


def outside_guard(path: str) -> bool:
    return path not in GUARDS


def in_solver_header(path: str) -> bool:
    return in_solver(path) and is_header(path)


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


def angle_ends(text: str) -> dict[int, int]:
    """Past the `>` that closes each `<`, parentheses skipped; a `<` whose statement ends first has none.

    A parenthesis opens a level of its own, and a statement's end, or a `)` that closes the level, ends each `<` open
    in it.
    """
    ends: dict[int, int] = {}
    levels: list[list[int]] = [[]]
    for match in ANGLE_TOKEN.finditer(text):
        token = match[0]
        if token == "(":
            levels.append([])
        elif token == ")":
            if len(levels) > 1:
                levels.pop()
            else:
                levels[0].clear()
        elif token in (";", "{", "}"):
            levels[-1].clear()
        elif token == "<":
            levels[-1].append(match.start())
        elif token == ">" and levels[-1]:
            ends[levels[-1].pop()] = match.end()
    return ends


def template_lists(text: str) -> Iterator[tuple[int, int]]:
    ends = angle_ends(text)
    for opening in TEMPLATE_OPENING.finditer(text):
        if opening.end() in ends:
            yield opening.end(), ends[opening.end()]


# -- line continuations ------------------------------------------------------------------------------------------------

# GCC and clang splice a backslash, blanks and a newline too, with a warning.
LINE_CONTINUATION = re.compile(r"\\[ \t]*\n")


def joined(offsets: Offsets) -> Offsets:
    """The rule read with each backslash-newline removed, as translation phase 2 splices them, at original offsets."""

    def offsets_of_joined(text: str) -> Iterator[int]:
        pieces = LINE_CONTINUATION.split(text)
        joined_starts = list(accumulate((len(piece) for piece in pieces[:-1]), initial=0))
        removed_before = list(accumulate((len(splice[0]) for splice in LINE_CONTINUATION.finditer(text)), initial=0))
        for offset in offsets("".join(pieces)):
            # The piece holding the offset starts after the continuations before it, which took what they spanned.
            yield offset + removed_before[bisect_right(joined_starts, offset) - 1]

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
    rule(RAW_POINTER, outside_solver_header, raw_pointer_offsets),
    rule(RAW_POINTER, in_solver_header, beyond_boundary_offsets),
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
                         r"|__attribute__\s*\(\(\s*(?:__)?suppress"
                         r"|__declspec\s*\((?:(?!__declspec)[^;{}])*?\bsuppress\b"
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
SNAKE_STEM = r"[a-z][a-z0-9_]*"
PATH_PART = re.compile(rf"{SNAKE_STEM}(?:\.h|\.cpp)?")


def pragma_once_findings(relative: str, code: str) -> list[Finding]:
    """Every header includes once but the two guards, which each source of a unity build applies again."""
    if not is_header(relative):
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
