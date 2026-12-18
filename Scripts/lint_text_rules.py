"""The `skeleton-` rules that read the source as text, for what clang-tidy has no check for.

Lint decisions 52 to 56 and 63 to 81. The by-value rule is `lint_value_parameters`, the raw-pointer rules are
`lint_raw_pointers` and the static rules are `lint_statics`.
"""

from __future__ import annotations

import re
from collections.abc import Callable, Iterable, Iterator, Sequence
from functools import partial
from typing import NamedTuple

from lint_files import GUARDS, Finding, in_solver, in_tests, is_header
from lint_raw_pointers import beyond_boundary_offsets, raw_pointer_member_offsets, raw_pointer_offsets
from lint_scopes import ATTRIBUTES
from lint_source import DIRECTIVE, Source, blank, line_finder, scan, splice, without_comment_breaks
from lint_statics import mutable_static_offsets, static_function_offsets
from lint_value_parameters import value_parameter_offsets

PRAGMA_ONCE_CHECK = "skeleton-pragma-once"
FILE_NAME_CHECK = "skeleton-file-name"
SUPPRESSION = "suppression"
SUPPRESSION_CHECK = f"skeleton-{SUPPRESSION}"
RAW_POINTER = "raw-pointer"
RAW_POINTER_MEMBER = f"{RAW_POINTER}-member"
RAW_POINTER_MEMBER_CHECK = f"skeleton-{RAW_POINTER_MEMBER}"
PUBLIC_INCLUDE = "solver/include/"  # the headers a host includes


def everywhere(_path: str) -> bool:
    return True


def in_production(path: str) -> bool:
    return not in_tests(path)


def outside_guard(path: str) -> bool:
    return path not in GUARDS


def in_public_header(path: str) -> bool:
    return path.startswith(PUBLIC_INCLUDE) and is_header(path)


def outside_public_header(path: str) -> bool:
    return not in_public_header(path)


def in_guard(path: str) -> bool:
    return path in GUARDS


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


def blanked(text: str, spans: Iterable[tuple[int, int]]) -> str:
    """The text with each span blanked, in one pass however the spans nest."""
    pieces: list[str] = []
    at = 0
    for start, end in sorted(spans):
        if end > at:
            start = max(start, at)
            pieces += (text[at:start], blank(text[start:end]))
            at = end
    return "".join((*pieces, text[at:]))


def matched_offsets(pattern: re.Pattern[str], exempt: Sequence[Spans], text: str) -> Iterator[int]:
    """Where the pattern matches outside what is exempt, at its group named `hit` where it has one."""
    for spans in exempt:
        text = blanked(text, spans(text))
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
# Refused only as `std::` spells them, as their names are ordinary ones. `std::abs` of a complex number is one of them,
# which the text cannot part from a `double`'s, so the complex type itself is refused.
STD_ONLY_MATH = ("arg|polar|complex|assoc_laguerre|assoc_legendre|beta|comp_ellint_[123]|cyl_bessel_[ijk]|cyl_neumann"
                 "|ellint_[123]|expint|hermite|laguerre|legendre|riemann_zeta|sph_bessel|sph_legendre|sph_neumann")
SORTS = "sort|stable_sort|partial_sort|partial_sort_copy|nth_element|sort_heap"
# A floating literal with the suffix of `float` or of `long double`.
NARROW_OR_EXTENDED_LITERAL = (r"(?<![\w.'])(?:0[xX][\da-fA-F']*(?:\.[\da-fA-F']*)?[pP][+-]?\d+"
                              r"|(?:\d[\d']*\.[\d']*|\.\d[\d']*)(?:[eE][+-]?\d+)?|\d[\d']*[eE][+-]?\d+)[fFlL]\b")
# The pragmas a guard needs: those that set and restore the floating-point mode.
GUARD_PRAGMAS = r"once\b|float_control\b|fp_contract\b|clang[ \t]+fp\b|GCC[ \t]+(?:push_options|pop_options|optimize)\b"
ATTRIBUTE_SPELLINGS = (r"(?:(?:\[\[(?:(?!\[\[)[^\]])*\]\]"
                       r"|(?:__attribute__|__declspec)\s*\((?:[^()]|\((?:[^()]|\([^()]*\))*\))*\))\s*)*")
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
    rule("anonymous-namespace", everywhere, matching(rf"\bnamespace\b\s*{ATTRIBUTE_SPELLINGS}\{{")),
    rule("mutable-static", everywhere, mutable_static_offsets),
    rule("static-function", everywhere, static_function_offsets),
    rule(RAW_POINTER, outside_public_header, raw_pointer_offsets),
    rule(RAW_POINTER, in_public_header, beyond_boundary_offsets),
    rule(RAW_POINTER_MEMBER, everywhere, raw_pointer_member_offsets),
    rule("forced-inline", everywhere, matching(r"\b__forceinline\b|\bforceinline\b|\balways_inline\b")),
    rule("float-type", in_solver, matching(rf"\bfloat\b|\blong\s+double\b|{NARROW_OR_EXTENDED_LITERAL}")),
    # Unqualified, argument-dependent lookup finds the standard's through a standard iterator.
    rule("unstable-sort", in_solver,
         matching(rf"\bstd::(?:ranges::)?(?:{SORTS})\b|(?<![\w.:])(?<!->)(?:{SORTS})\s*\(|\bqsort\b")),
    rule("ambient-header", in_solver, matching(rf"{DIRECTIVE}[ \t]*include[ \t]*[<\"](?:{AMBIENT_HEADERS})[>\"]")),
    rule("test-seam", in_production,
         matching(r"(?<![A-Za-z0-9])(?:for_testing|test_seam|test_only|test_hook)|\bFRIEND_TEST\b", re.IGNORECASE)),
    rule("static-registration", in_tests,
         matching(r"\b(?:(?:GTEST_)?TEST(?:_F|_P)?|TYPED_TEST\w*|INSTANTIATE_\w+|REGISTER_TYPED_TEST\w*)\s*\(")),
    rule("hidden-red", in_tests,
         matching(r"\bGTEST_SKIP\b|\b(?:EXPECT|ASSERT)_(?:NON)?FATAL_FAILURE|gtest-spi\.h"
                  r"|\bScopedFakeTestPartResultReporter\b")),
    rule("hidden-tolerance", in_tests, matching(r"\b(?:EXPECT|ASSERT)_(?:DOUBLE|FLOAT)_EQ\b")),
    rule("platform-math", everywhere,
         matching(rf"\bstd::(?:{MATH}|{STD_ONLY_MATH})[fl]?\b|{DIRECTIVE}[ \t]*include[ \t]*<complex>"
                  rf"|{NOT_A_MEMBER_OR_QUALIFIED}(?:::)?(?:{MATH})[fl]?\s*\(")),
    # Token pasting is refused with them, as it spells a suppression that no rule here could read.
    rule(SUPPRESSION, everywhere,
         matching(r"__clang_analyzer__|__clang_tidy__|\b(?:clang|gsl)::suppress\b"
                  r"|\[\[\s*using\s+(?:clang|gsl)\s*:[^\]]*\bsuppress\b"
                  r"|__attribute__\s*\(\(\s*(?:__)?suppress"
                  r"|__declspec\s*\((?:(?!__declspec)[^;{}])*?\bsuppress\b"
                  r"|\b(?:__)?no_sanitize|\b_Pragma\b|\b__pragma\b|##|%:%:")),
    rule(SUPPRESSION, outside_guard, matching(rf"{DIRECTIVE}[ \t]*pragma\b{NOT_ONCE}")),
    rule(SUPPRESSION, in_guard, matching(rf"{DIRECTIVE}[ \t]*pragma\b(?![ \t]+(?:{GUARD_PRAGMAS}))")),
)
# Read code with comments blanked and literals kept: a test is named by a string, which disables it as a symbol would.
UNCOMMENTED_RULES = (
    rule("hidden-red", in_tests, matching(r"\bDISABLED_")),
)
# Read each comment.
COMMENT_RULES = (
    rule("section-comment", everywhere, matching(r"\A(?://|/\*)[ \t]*(?:[-=*#~_/]{3,}|(?:end)?region\b)")),
    rule("commented-code", everywhere, matching(r"\A(?://.*[;{}][ \t]*|/\*[\s\S]*[;{}]\s*\*/)\Z")),
)
# Read the source as it stands, as each of these acts from inside a comment or a literal.
SOURCE_RULES = (
    rule(SUPPRESSION, everywhere, matching(r"NOLINT|clang-format[ \t]+(?:off|on)|IWYU[ \t]+pragma")),
)
CHECKS = frozenset({each.check for each in (*CODE_RULES, *UNCOMMENTED_RULES, *COMMENT_RULES, *SOURCE_RULES)}
                   | {PRAGMA_ONCE_CHECK, FILE_NAME_CHECK})

PRAGMA_ONCE = re.compile(rf"{DIRECTIVE}[ \t]*pragma[ \t]+once\b", re.MULTILINE)
SNAKE_STEM = r"[a-z][a-z0-9_]*"
PATH_PART = re.compile(rf"{SNAKE_STEM}(?:\.h|\.cpp)?")


def pragma_once_findings(relative: str, code: str, line_at: Callable[[int], int]) -> list[Finding]:
    """Every header includes once but the two guards, which each source of a unity build applies again."""
    if not is_header(relative):
        return []
    guarded = PRAGMA_ONCE.search(code)
    if relative in GUARDS:
        if not guarded:
            return []
        return [Finding(relative, line_at(guarded.start()), PRAGMA_ONCE_CHECK, "a guard carries no include guard")]
    return [] if guarded else [Finding(relative, 1, PRAGMA_ONCE_CHECK, "a header needs #pragma once")]


def text_findings(relative: str, source: Source) -> list[Finding]:
    """Every text rule reads the source as translation phases 2 and 3 leave it, and reports the line it starts on."""
    spliced = splice(source.text)
    read = scan(spliced.text)
    code = without_comment_breaks(read.code, read.comments)
    line_of_original = line_finder(source.text)

    def line_at(offset: int) -> int:
        return line_of_original(spliced.original_offset(offset))

    readings = [(CODE_RULES, 0, code), (SOURCE_RULES, 0, read.text),
                (UNCOMMENTED_RULES, 0, without_comment_breaks(read.uncommented, read.comments)),
                *((COMMENT_RULES, start, comment) for start, comment in read.comments)]
    found = [Finding(relative, line_at(start + offset), each.check, "refused by a text rule")
             for rules, start, view in readings
             for each in rules if each.applies(relative)
             for offset in each.offsets(view)]
    found += pragma_once_findings(relative, code, line_at)
    if not all(PATH_PART.fullmatch(part) for part in relative.split("/")):
        found.append(Finding(relative, 1, FILE_NAME_CHECK, "files and directories are snake_case"))
    return found


def suppression_findings(relative: str, source: Source) -> list[Finding]:
    """What no file may hold, not one that is otherwise unlinted."""
    return [finding for finding in text_findings(relative, source) if finding.check == SUPPRESSION_CHECK]
