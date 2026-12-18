"""The `skeleton-` rules that read the source as text, for what clang-tidy has no check for.

Foundation decisions 52 to 56, and the by-value list that decision 55 reads from `value_parameters`.
"""

from __future__ import annotations

import re
from collections.abc import Callable, Iterator, Sequence
from functools import partial
from typing import NamedTuple

import value_parameters
from lint_files import GUARDS, Finding, in_solver, in_tests
from lint_source import DIRECTIVE, Source, blank, line_of

PRAGMA_ONCE_CHECK = "skeleton-pragma-once"
FILE_NAME_CHECK = "skeleton-file-name"
SUPPRESSION = "suppression"
SUPPRESSION_CHECK = f"skeleton-{SUPPRESSION}"


def everywhere(_path: str) -> bool:
    return True


def in_production(path: str) -> bool:
    return not in_tests(path)


def outside_guard(path: str) -> bool:
    return path not in GUARDS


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

ATTRIBUTES = r"(?:\[\[[^\]]*\]\]\s*|\balignas\s*\([^()]*\)\s*)*"
TEMPLATE_ARGUMENTS = re.compile(r"<[^<>;{}]*>")
PARENTHESISED = re.compile(r"\([^()]*\)")
# The names and parentheses a requires-clause joins, each parenthesis collapsed to `#` first.
REQUIRES_CLAUSE = re.compile(r"\brequires\b\s*(?:[\w:]+|#)(?:\s*(?:&&|\|\|)\s*(?:[\w:]+|#))*")
PREPROCESSOR_LINE = re.compile(rf"{DIRECTIVE}.*$", re.MULTILINE)
DECLARING_KEYWORD = re.compile(r"\b(?:class|struct|union|namespace|enum|extern)\b")
# `const` makes the object constant unless a `*` follows it, which leaves the pointer itself writable.
CONSTANT = re.compile(r"\bconstexpr\b|\bconst\b(?![^*]*\*)")
STATEMENT_START = r"(?<![^;{}])"
STATIC_DECLARATION = re.compile(
    STATEMENT_START + r"(?P<before>[^;{}]*?)(?P<hit>\bstatic\b)\s*" + ATTRIBUTES
    + r"(?P<after>[^;={(]*)(?P<end>[;={(])")
THREAD_LOCAL = re.compile(r"\bthread_local\b")
BRACES_IN_AN_EXPRESSION = re.compile(r"\{\}(?=\s*[)>,])")  # they open no scope, and would cut a head in two


def collapsed(pattern: re.Pattern[str], replacement: str, text: str) -> str:
    """The text with the pattern replaced until none is left, so that what nests goes from the inside out."""
    replaced = 1
    while replaced:
        text, replaced = pattern.subn(replacement, text)
    return text


def without_arguments(text: str) -> str:
    """The text without its attributes and its template argument lists, which say nothing of what it declares."""
    return collapsed(TEMPLATE_ARGUMENTS, "", re.sub(ATTRIBUTES, "", text))


def opens_function(head: str) -> bool:
    """Whether the brace after this head opens something other than a class or a namespace."""
    head = without_arguments(PREPROCESSOR_LINE.sub("", head))
    # A constrained class head holds parentheses that are no parameter list.
    head = REQUIRES_CLAUSE.sub("", collapsed(PARENTHESISED, "#", head))
    return bool(re.search(r"[(#]", head)) or not DECLARING_KEYWORD.search(head)


def in_function_body(code: str, offset: int) -> bool:
    opened: list[bool] = []  # for each brace still open, whether a function's body or a block within one
    head_start = 0
    code = BRACES_IN_AN_EXPRESSION.sub("  ", code[:offset])
    for match in re.finditer(r"[;{}]", code):
        if match[0] == "{":
            opened.append(opens_function(code[head_start:match.start()]))
        elif match[0] == "}" and opened:
            opened.pop()
        head_start = match.end()
    return bool(opened) and opened[-1]


def mutable_static_offsets(code: str) -> Iterator[int]:
    """`thread_local`, and each `static` that declares an object which can change."""
    yield from matched_offsets(THREAD_LOCAL, (), code)
    for declaration in STATIC_DECLARATION.finditer(code):
        if CONSTANT.search(without_arguments(f"{declaration['before']} {declaration['after']}")):
            continue
        # A parenthesis opens a parameter list, but within a function body it opens an initialiser.
        if declaration["end"] != "(" or in_function_body(code, declaration.start("hit")):
            yield declaration.start("hit")


# -- by-value parameters -----------------------------------------------------------------------------------------------

ENUM_CLASS = re.compile(r"\benum\s+class\s+(\w+)")
STRONG_ALIAS = re.compile(r"\busing\s+(\w+)\s*=\s*(?:\w+::)*strong_value\s*<[^,;]+,\s*([^;]+?)\s*>\s*;")
PLAIN_ALIAS = re.compile(r"\busing\s+(\w+)\s*=\s*([\w: ]+?)\s*;")
OWN_NAMESPACES = r"(?:skeleton_solver\w*::)*(?:detail::)?"
BRACKETS = re.compile(r"[(){}]")


def spelled(name: str) -> str:
    """The type's name as one run of single spaces, with the library's own namespaces dropped."""
    return re.sub(rf"^{OWN_NAMESPACES}", "", " ".join(name.split()))


def by_value_types(code: str) -> set[str]:
    """The listed types, and what this file declares of the same kind: its enum classes and their aliases."""
    names = {*value_parameters.BUILTINS, *value_parameters.STANDARD, *value_parameters.PROJECT}
    names.update(ENUM_CLASS.findall(code))
    aliases = STRONG_ALIAS.findall(code) + PLAIN_ALIAS.findall(code)
    while found := {alias for alias, target in aliases if spelled(target) in names} - names:
        names |= found
    return names


def within_parameter_lists(code: str) -> list[bool]:
    """For each offset, whether the innermost bracket around it is a parenthesis, as in a parameter list."""
    opened: list[str] = []
    inside = []
    for character in code:
        inside.append(bool(opened) and opened[-1] == "(")
        if character in "({":
            opened.append(character)
        elif character in ")}" and opened:
            opened.pop()
    return inside


def value_parameter_pattern(code: str) -> re.Pattern[str]:
    names = "|".join(r"\s+".join(map(re.escape, name.split()))
                     for name in sorted(by_value_types(code), key=len, reverse=True))
    views = "|".join(map(re.escape, value_parameters.VIEW_TEMPLATES))
    kind = rf"{OWN_NAMESPACES}(?:(?:{views})\s*<[^;(){{}}]*?>|{names})"
    # A parameter, named or not, that is a reference or pointer to const; an `&&` or a plain `&` without const passes.
    indirection = r"(?:&{1,2}|\*)(?:\s*const\b)?"
    parameter_end = r"(?=\s*(?:\w+\s*)?[,)=\[])"
    return re.compile(rf"(?<![\w:])(?:(?P<east>{kind})\s+const\s*{indirection}|\bconst\s+(?P<west>{kind})\s*{indirection})"
                      + parameter_end)


def value_parameter_offsets(code: str) -> Iterator[int]:
    """Where a parameter of a listed type is a reference or pointer to const, or a view of one."""
    inside = within_parameter_lists(code)
    for match in value_parameter_pattern(code).finditer(code):
        is_c_string = "*" in match[0] and (match["east"] or match["west"]) == "char"
        if inside[match.start()] and not is_c_string:
            yield match.start()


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
         matching(r"__clang_analyzer__|__clang_tidy__|\b(?:clang|gsl)::suppress\b"
                  r"|\[\[\s*using\s+(?:clang|gsl)\s*:[^\]]*\bsuppress\b|__attribute__\s*\(\(\s*(?:__)?suppress"
                  r"|__declspec\s*\([^;{}]*?\bsuppress\b|\b(?:__)?no_sanitize|\b_Pragma\b|\b__pragma\b")),
    rule(SUPPRESSION, outside_guard, matching(rf"{DIRECTIVE}[ \t]*pragma\b{NOT_ONCE}")),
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
CHECKS = frozenset({each.check for each in (*CODE_RULES, *COMMENT_RULES, *SOURCE_RULES)}
                   | {PRAGMA_ONCE_CHECK, FILE_NAME_CHECK})

PRAGMA_ONCE = re.compile(r"^[ \t]*#[ \t]*pragma[ \t]+once\b", re.MULTILINE)
PATH_PART = re.compile(r"[a-z][a-z0-9_]*(?:\.h|\.cpp)?")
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
