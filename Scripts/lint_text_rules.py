"""The `skeleton-` rules that read the source as text, for what clang-tidy has no check for.

Foundation decisions 52 to 56.
"""

from __future__ import annotations

import re
from collections.abc import Callable, Iterator
from functools import partial
from typing import NamedTuple

from lint_files import GUARDS, Finding, in_solver, in_tests

PRAGMA_ONCE_CHECK = "skeleton-pragma-once"
FILE_NAME_CHECK = "skeleton-file-name"


def everywhere(_path: str) -> bool:
    return True


def in_production(path: str) -> bool:
    return not in_tests(path)


def outside_guard(path: str) -> bool:
    return path not in GUARDS


class Rule(NamedTuple):
    check: str
    applies: Callable[[str], bool]
    offsets: Callable[[str], Iterator[int]]  # where in the text it reads the rule is broken


def matched_offsets(pattern: re.Pattern[str], text: str) -> Iterator[int]:
    """Where the pattern matches; one with a group named `hit` counts only the matches that fill it."""
    grouped = "hit" in pattern.groupindex
    for match in pattern.finditer(text):
        start = match.start("hit") if grouped else match.start()
        if start >= 0:
            yield start


def rule(name: str, applies: Callable[[str], bool], pattern: str, flags: int = 0) -> Rule:
    return Rule(f"skeleton-{name}", applies, partial(matched_offsets, re.compile(pattern, re.MULTILINE | flags)))


# -- static state ------------------------------------------------------------------------------------------------------

ATTRIBUTES = r"(?:\[\[[^\]]*\]\]\s*|\balignas\s*\([^()]*\)\s*)*"
TEMPLATE_ARGUMENTS = re.compile(r"<[^<>;{}]*>")
PREPROCESSOR_LINE = re.compile(r"^[ \t]*#.*$", re.MULTILINE)
DECLARING_KEYWORD = re.compile(r"\b(?:class|struct|union|namespace|enum|extern)\b")
# `const` makes the object constant unless a `*` follows it, which leaves the pointer itself writable.
CONSTANT = re.compile(r"\bconstexpr\b|\bconst\b(?![^*]*\*)")
STATEMENT_START = r"(?<![^;{}])"
STATIC_DECLARATION = re.compile(
    STATEMENT_START + r"(?P<before>[^;{}]*?)(?P<hit>\bstatic\b)\s*" + ATTRIBUTES
    + r"(?P<after>[^;={(]*)(?P<end>[;={(])")
THREAD_LOCAL = re.compile(r"\bthread_local\b")
BRACES_IN_AN_EXPRESSION = re.compile(r"\{\}(?=\s*[)>,])")  # they open no scope, and would cut a head in two


def without_arguments(text: str) -> str:
    """The text without its attributes and its template argument lists, which say nothing of what it declares."""
    text = re.sub(ATTRIBUTES, "", text)
    found = 1
    while found:
        text, found = TEMPLATE_ARGUMENTS.subn("", text)
    return text


def opens_function(head: str) -> bool:
    """Whether the brace after this head opens something other than a class or a namespace."""
    head = without_arguments(PREPROCESSOR_LINE.sub("", head))
    return "(" in head or not DECLARING_KEYWORD.search(head)


def in_function_body(code: str, offset: int) -> bool:
    opened: list[bool] = []  # for each brace still open, whether a function's body or a block within one
    head = 0
    code = BRACES_IN_AN_EXPRESSION.sub("  ", code[:offset])
    for match in re.finditer(r"[;{}]", code):
        if match[0] == "{":
            opened.append(opens_function(code[head:match.start()]))
        elif match[0] == "}" and opened:
            opened.pop()
        head = match.end()
    return bool(opened) and opened[-1]


def mutable_static_offsets(code: str) -> Iterator[int]:
    """`thread_local`, and each `static` that declares an object which can change."""
    yield from matched_offsets(THREAD_LOCAL, code)
    for found in STATIC_DECLARATION.finditer(code):
        if CONSTANT.search(without_arguments(f"{found['before']} {found['after']}")):
            continue
        # A parenthesis opens a parameter list, but within a function body it opens an initialiser.
        if found["end"] != "(" or in_function_body(code, found.start("hit")):
            yield found.start("hit")


# -- the rules ---------------------------------------------------------------------------------------------------------

HOST_MACROS = "check|verify|ensure|min|max|near|far|small|interface"
NOT_QUALIFIED = r"(?<!::)"
NOT_PARENTHESISED = r"(?!\s*\))"
USING_ENUM = r"\busing\s+enum\b"  # it declares no enum
DELETED_FUNCTION = r"=\s*delete\b"
NEW_HEADER = r"<new>"
TEMPLATE_PARAMETERS = r"\btemplate\s*<(?:[^<>;{}]|<[^<>;{}]*>)*>"
CONDITION_DECLARATION = r"\b(?:if|while|for|switch)\s*(?:constexpr\s*)?\(\s*(?:const\s+)?bool\b"
DEFAULT_ARGUMENT = r"=(?:->|<[^<>;(){}]*>|\([^;(){}]*\)|\{[^;{}]*\}|[^,;<>(){}])*"
BOOL_PARAMETER = (r"[(,]\s*" + ATTRIBUTES + r"(?:const\s+)?(?P<hit>bool)(?:\s+const)?\s+" + ATTRIBUTES
                  + r"[a-z_]\w*\s*" + ATTRIBUTES + rf"(?:[,)]|{DEFAULT_ARGUMENT}[,)])")
MATH = "a?(?:sin|cos|tan)h?|atan2|exp|exp2|expm1|log|log2|log10|log1p|pow|hypot|cbrt|erf|erfc|lgamma|tgamma"
NOT_A_MEMBER_OR_QUALIFIED = r"(?<![\w.:>])"
AMBIENT_HEADERS = r"chrono|ctime|time\.h|random|locale|clocale|locale\.h|thread|future|execution"
NOT_ONCE = r"(?![ \t]+once[ \t]*$)"

# Read code with comments and literal contents blanked.
CODE_RULES = (
    rule("host-macro-name", everywhere,
         rf"{NOT_QUALIFIED}\b(?:{HOST_MACROS})\b|::(?:min|max)\b{NOT_PARENTHESISED}"),
    rule("enum-class", everywhere, rf"{USING_ENUM}|(?P<hit>\benum\b)(?!\s+class\b)"),
    rule("implicit-capture", everywhere, r"\[\s*[&=]\s*[,\]]"),
    rule("bool-parameter", everywhere, rf"{TEMPLATE_PARAMETERS}|{CONDITION_DECLARATION}|{BOOL_PARAMETER}"),
    rule("new-delete", everywhere, rf"{DELETED_FUNCTION}|{NEW_HEADER}|(?P<hit>\bnew\b|\bdelete\b)"),
    rule("anonymous-namespace", everywhere, r"\bnamespace\s*\{"),
    Rule("skeleton-mutable-static", everywhere, mutable_static_offsets),
    rule("forced-inline", everywhere, r"\b__forceinline\b|\bforceinline\b|\balways_inline\b"),
    rule("float-type", in_solver, r"\bfloat\b|\blong\s+double\b"),
    rule("unstable-sort", in_solver,
         r"\bstd::(?:ranges::)?(?:sort|stable_sort|partial_sort|partial_sort_copy|nth_element|sort_heap)\b|\bqsort\b"),
    rule("ambient-header", in_solver, rf"^[ \t]*#[ \t]*include[ \t]*[<\"](?:{AMBIENT_HEADERS})[>\"]"),
    rule("test-seam", in_production,
         r"(?<![A-Za-z0-9])(?:for_testing|test_seam|test_only|test_hook)|\bFRIEND_TEST\b", re.IGNORECASE),
    rule("static-registration", in_tests,
         r"\b(?:(?:GTEST_)?TEST(?:_F|_P)?|TYPED_TEST\w*|INSTANTIATE_\w+|REGISTER_TYPED_TEST\w*)\s*\("),
    rule("hidden-red", in_tests,
         r"\bGTEST_SKIP\b|\bDISABLED_|\b(?:EXPECT|ASSERT)_(?:NON)?FATAL_FAILURE|gtest-spi\.h"
         r"|\bScopedFakeTestPartResultReporter\b"),
    rule("hidden-tolerance", in_tests, r"\b(?:EXPECT|ASSERT)_(?:DOUBLE|FLOAT)_EQ\b"),
    rule("platform-math", everywhere,
         rf"\bstd::(?:{MATH})[fl]?\b|{NOT_A_MEMBER_OR_QUALIFIED}(?:::)?(?:{MATH})[fl]?\s*\("),
    rule("suppression", everywhere,
         r"__clang_analyzer__|__clang_tidy__|\b(?:clang|gsl)::suppress\b"
         r"|\[\[\s*using\s+(?:clang|gsl)\s*:[^\]]*\bsuppress\b|__attribute__\s*\(\(\s*(?:__)?suppress"
         r"|\bno_sanitize|\b_Pragma\b|\b__pragma\b"),
    rule("suppression", outside_guard, rf"^[ \t]*#[ \t]*pragma\b{NOT_ONCE}"),
)
# Read each comment.
COMMENT_RULES = (
    rule("section-comment", everywhere, r"\A(?://|/\*)[ \t]*(?:[-=*#~_/]{3,}|(?:end)?region\b)"),
    rule("commented-code", everywhere, r"\A(?://.*[;{}][ \t]*|/\*[\s\S]*[;{}]\s*\*/)\Z"),
)
# Read the source as it stands, as each of these acts from inside a comment or a literal.
SOURCE_RULES = (
    rule("suppression", everywhere, r"NOLINT|clang-format[ \t]+(?:off|on)|IWYU[ \t]+pragma"),
)
CHECKS = frozenset({each.check for each in (*CODE_RULES, *COMMENT_RULES, *SOURCE_RULES)}
                   | {PRAGMA_ONCE_CHECK, FILE_NAME_CHECK})

PRAGMA_ONCE = re.compile(r"^[ \t]*#[ \t]*pragma[ \t]+once\b", re.MULTILINE)
PATH_PART = re.compile(r"[a-z][a-z0-9_]*(?:\.h|\.cpp)?")
DIGRAPH_HASH = re.compile(r"^([ \t]*)%:", re.MULTILINE)
TOKEN = re.compile(
    r"""(?P<comment>//(?:\\\n|[^\n])*|/\*.*?\*/)"""
    r"""|(?P<literal>R"(?P<delimiter>[^()\\\s]{0,16})\(.*?\)(?P=delimiter)"|"(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*')"""
    r"""|(?P<number>(?<!\w)\.?\d(?:[eEpP][+-]|'?[\w.])*)""",
    re.DOTALL)


class Source(NamedTuple):
    text: str
    uncommented: str  # comments blanked
    code: str  # comments and literal contents blanked; include paths kept
    comments: list[tuple[int, str]]  # each comment, with the line it starts on


def line_of(text: str, offset: int) -> int:
    return text.count("\n", 0, offset) + 1


def blank(text: str) -> str:
    return re.sub(r"[^\n]", " ", text)


def scan(text: str) -> Source:
    uncommented = list(text)
    code = list(text)
    comments = []
    for match in TOKEN.finditer(text):
        start, end = match.span()
        before = text[text.rfind("\n", 0, start) + 1:start]
        if match["comment"]:
            uncommented[start:end] = code[start:end] = blank(match[0])
            comments.append((line_of(text, start), match[0]))
        elif match["literal"] and not re.fullmatch(r"\s*(?:#|%:)\s*include\s*", before):
            inside = start + re.search(r"[\"']", match[0]).end()
            code[inside:end - 1] = blank(text[inside:end - 1])
    # `%:` is the digraph of `#`, and a directive spelt with it is read as one.
    directives = [DIGRAPH_HASH.sub(r"\1 #", "".join(each)) for each in (uncommented, code)]
    return Source(text, directives[0], directives[1], comments)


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
