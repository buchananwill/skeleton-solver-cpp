"""Where a position in a C++ source stands: the braces open around it, what each of them opens, and what its
statement declares.

Lint decisions 54, 63 and 73. The text rules that read static state, `static` functions, pointer types and parameters
share these walks, so that each has one home. Each scan here is linear in the text, or sorts what one found.
"""

from __future__ import annotations

import re
from bisect import bisect_left, bisect_right
from collections.abc import Iterator, Sequence
from enum import Enum
from functools import lru_cache
from typing import NamedTuple

from lint_source import DIRECTIVE, blank, with_spans_replaced

ATTRIBUTE = r"\[\[(?:(?!\[\[)[^\]])*\]\]"  # a standard one
ATTRIBUTES = rf"(?:{ATTRIBUTE}\s*|\balignas\s*\([^()]*\)\s*)*"
ATTRIBUTE_LIST = re.compile(ATTRIBUTES)
PARENTHESISED = r"\((?:[^()]|\((?:[^()]|\([^()]*\))*\))*\)"  # with up to two levels inside
TYPE_OF = r"(?:decltype|__decltype|typeof|__typeof|__typeof__)"
CONDITION_KEYWORDS = "if|while|for|switch"
TAKES_AN_EXPRESSION = frozenset({
    "alignof", "and", "and_eq", "bitand", "bitor", "case", "catch", "co_await", "co_return", "co_yield", "compl",
    "constexpr", "decltype", "delete", "do", "else", "for", "if", "new", "noexcept", "not", "not_eq", "or", "or_eq",
    "requires", "return", "sizeof", "static_assert", "switch", "throw", "typeid", "while", "xor", "xor_eq"})
# The names and parentheses a requires-clause joins, each parenthesis held aside under its number first.
REQUIRES_CLAUSE = re.compile(r"\brequires\b\s*(?:[\w:]+|\0\d+\0)(?:\s*(?:&&|\|\|)\s*(?:[\w:]+|\0\d+\0))*")
HELD_PARENTHESES = re.compile(r"\0(\d+)\0")
# A directive, and of a macro's the name and parameters, after which its replacement list stands.
DIRECTIVE_LINE = re.compile(
    rf"{DIRECTIVE}(?P<define>[ \t]*define[ \t]+\w++(?:\([^()\n]*\))?)?[^\n]*\n?", re.MULTILINE)
NAME_BEFORE_PARENTHESIS = re.compile(r"\b(\w+)\s*\(")
# The parentheses after these hold no parameter list: an attribute's, a type's, or an export macro's.
NOT_A_PARAMETER_LIST_AFTER = re.compile(rf"__declspec|__attribute__|alignas|{TYPE_OF}|[A-Z][A-Z0-9_]+")
BRACES_IN_AN_EXPRESSION = re.compile(r"\{\}(?=\s*[)>,])")  # they open no scope, and would cut a head in two
SCOPE_TOKEN = re.compile(r"[;{}]")
OPERATOR_NAME = re.compile(r"\boperator\s*(?:\(\s*\)|[^\w\s(]+)")  # its symbol is no bracket, `=` or `(`
# A shift or a comparison with `=` opens no template's list, where `>>` closes two.
ANGLE_TOKEN = re.compile(rf"(?P<neither>{OPERATOR_NAME.pattern}|->|<<=?|<=>?)|[<>();{{}}]")
CALLING_CONVENTION = r"\w+(?=\*)"  # it stands against the `*`
# `(*`, its qualifiers and name, and `)`: the declarator of a function pointer or of a pointer to an array, an array of
# such pointers having its bounds inside; and after it what it points to takes.
DECLARATOR = rf"\(\s*(?:{CALLING_CONVENTION})?\*(?:\s*(?:\*|&|\b\w+\b))*(?:\s*\[[^\[\]()]*\])*\s*\)"
POINTER_DECLARATOR = DECLARATOR + r"\s*[(\[]"
DECLARATOR_OF_A_POINTER = re.compile(POINTER_DECLARATOR)
CONSTEXPR = re.compile(r"\bconstexpr\b")
# A by-value return is never `const` (CPS.R20), so a `const` straight before the name declares an object.
CONST_OBJECT = re.compile(r"[^(]*?\bconst\s+(?:\w+::)*\w+\s*\(")
# No parameter list starts with a value, so these parentheses hold an initialiser.
INITIALISER = re.compile(
    r"""[^(=]*\(\s*(?:[-&!~"'{\d]|\.\d|(?:nullptr|true|false|this|sizeof|alignof|new|\w+_cast)\b)""")
DETAIL = "detail"
NOT_A_NAMESPACE_NAME = frozenset({"inline", "__attribute__", "__declspec"})  # what a namespace's head can also hold


class Kind(Enum):
    FUNCTION = "function"  # a function's body, or any block within one
    NAMESPACE = "namespace"  # a namespace's, or an `extern` block's
    CLASS = "class"  # a class's, struct's or union's
    ENUM = "enum"


KINDS = {"class": Kind.CLASS, "struct": Kind.CLASS, "union": Kind.CLASS, "namespace": Kind.NAMESPACE,
         "extern": Kind.NAMESPACE, "enum": Kind.ENUM}
DECLARING_KEYWORD = re.compile(rf"\b(?:{'|'.join(KINDS)})\b")


class Scope(NamedTuple):
    """A brace still open: what it opens, and what it and the braces outside it are."""

    kind: Kind
    within_function: bool
    names: tuple[str, ...]  # the components of the enclosing namespaces' qualified names
    namespaces_only: bool  # every brace open is a namespace's

    @property
    def within_detail(self) -> bool:
        return DETAIL in self.names


FILE_SCOPE = Scope(Kind.NAMESPACE, False, (), True)


class Declarations(NamedTuple):
    """The code as its declarations are read: each directive blanked, but that a macro's replacement list stands as a
    statement of its own, its `#` and its newline each read as `;`."""

    text: str
    macros: tuple[tuple[int, int], ...]  # the span of each macro's directive


class Segment(NamedTuple):
    """A part of the declarations between two of `;{}`, and the offsets asked for within it."""

    start: int
    text: str
    scope: Scope  # what is open around it
    offsets: list[int]
    terminator: str  # which of `;{}` ends it, empty where the text does
    in_macro: bool  # it is a macro's replacement list, or a part of one


@lru_cache(maxsize=1)  # the rules read each text in turn
def declarations_of(code: str) -> Declarations:
    macros: list[tuple[int, int]] = []

    def as_read(directive: re.Match[str]) -> str:
        if directive["define"] is None:
            return blank(directive[0])
        macros.append(directive.span())
        named = directive.end("define") - directive.start()
        return ";" + blank(directive[0][1:named]) + directive[0][named:].replace("\n", ";")

    return Declarations(DIRECTIVE_LINE.sub(as_read, code), tuple(macros))


def parenthesised_groups(text: str) -> list[tuple[int, int]]:
    """The spans of the outermost matched pairs of parentheses."""
    starts: list[int] = []
    groups: list[tuple[int, int]] = []
    for match in re.finditer(r"[()]", text):
        if match[0] == "(":
            starts.append(match.start())
        elif starts:
            start = starts.pop()
            while groups and groups[-1][0] > start:
                groups.pop()
            groups.append((start, match.end()))
    return groups


def angle_lists(text: str) -> list[tuple[int, int]]:
    """The span from each `<` to past the `>` that closes it; a `<` whose statement ends first has none.

    A parenthesis opens a level of its own, and a statement's end, or a `)` that closes the level, ends each `<` open
    in it.
    """
    lists: list[tuple[int, int]] = []
    levels: list[list[int]] = [[]]
    for match in ANGLE_TOKEN.finditer(text):
        token = match[0]
        if match["neither"]:
            continue
        if token == "(":
            levels.append([])
        elif token == ")":
            if len(levels) > 1:
                levels.pop()
            else:
                levels[0].clear()
        elif token == "<":
            levels[-1].append(match.start())
        elif token != ">":
            levels[-1].clear()
        elif levels[-1]:
            lists.append((levels[-1].pop(), match.end()))
    return lists


def erased(_held: str) -> str:
    return ""


def without_arguments(text: str) -> str:
    """The text without its attributes and its template argument lists, which say nothing of what it declares."""
    text = ATTRIBUTE_LIST.sub("", text)
    return with_spans_replaced(text, angle_lists(text), erased)


def without_non_parameter_lists(text: str) -> str:
    names = {match.end() - 1: match[1] for match in NAME_BEFORE_PARENTHESIS.finditer(text)}
    return with_spans_replaced(
        text, [group for group in parenthesised_groups(text)
               if NOT_A_PARAMETER_LIST_AFTER.fullmatch(names.get(group[0], ""))], erased)


def without_requires_clauses(text: str) -> str:
    """The text without its requires-clauses, whose parentheses are no parameter list however deep they go."""
    held: list[str] = []

    def numbered(parentheses: str) -> str:
        held.append(parentheses)
        return f"\0{len(held) - 1}\0"

    collapsed = with_spans_replaced(text, parenthesised_groups(text), numbered)
    return HELD_PARENTHESES.sub(lambda number: held[int(number[1])], REQUIRES_CLAUSE.sub("", collapsed))


def cleaned_head(head: str) -> str:
    """A head or a declaration without its attributes, its template argument lists, its requires-clauses and the
    parentheses that hold no parameter list."""
    return without_requires_clauses(without_non_parameter_lists(without_arguments(head)))


def head_kind(head: str) -> Kind:
    """What the brace after this head opens."""
    head = cleaned_head(head)
    keyword = DECLARING_KEYWORD.search(head)
    return Kind.FUNCTION if not keyword or "(" in head else KINDS[keyword[0]]


def namespace_components(head: str) -> list[str]:
    """The names a namespace head qualifies: `skeleton_solver` and `detail` for `skeleton_solver::detail`."""
    words = re.findall(r"\w+", cleaned_head(head).partition("namespace")[2])
    return [word for word in words if word not in NOT_A_NAMESPACE_NAME]


def declarator_text(declaration: str) -> str:
    """What is left of a declaration to tell by its `(` and `=` what it declares."""
    return OPERATOR_NAME.sub("operator", cleaned_head(declaration))


def parenthesis_precedes_assignment(declaration: str) -> bool:
    """Whether the first `(` comes before any `=` and opens no function pointer's declarator: a parameter list, or the
    initialiser of an object."""
    text = declarator_text(declaration)
    opening, assignment = text.find("("), text.find("=")
    return (opening != -1 and (assignment == -1 or opening < assignment)
            and not DECLARATOR_OF_A_POINTER.match(text, opening))


def declares_object(declaration: str, terminator: str) -> bool:
    """Whether those parentheses initialise an object, as far as a namespace-scope declaration's text tells."""
    text = declarator_text(declaration)
    # A `constexpr` function is defined where it is declared, so one that ends at `;` after its `)` is an object.
    ended_as_object = terminator == ";" and CONSTEXPR.search(text) and text.rstrip().endswith(")")
    return bool(CONST_OBJECT.match(text) or INITIALISER.match(text) or ended_as_object)


def is_function(segment: Segment) -> bool:
    """Whether the segment declares a function, as far as its text and scope tell."""
    declaration, scope = segment.text, segment.scope
    return parenthesis_precedes_assignment(declaration) and not (
        scope.kind == Kind.NAMESPACE and declares_object(declaration, segment.terminator))


def is_host_called(segment: Segment) -> bool:
    """Whether the segment declares a function a host calls: written outside a macro, a function body and `detail`."""
    scope = segment.scope
    return is_function(segment) and not segment.in_macro and not scope.within_function and not scope.within_detail


def entered(head: str, enclosing: Scope) -> Scope:
    kind = head_kind(head)
    names = namespace_components(head) if kind == Kind.NAMESPACE else []
    return Scope(kind, enclosing.within_function or kind == Kind.FUNCTION,
                 (*enclosing.names, *names),
                 enclosing.namespaces_only and kind == Kind.NAMESPACE)


def segments_holding(declarations: Declarations, offsets: Sequence[int]) -> Iterator[Segment]:
    """Each segment that holds any of the offsets, which are in order, with the scope around it."""
    code = BRACES_IN_AN_EXPRESSION.sub("  ", declarations.text)
    macro_starts = [start for start, _ in declarations.macros]
    open_scopes: list[Scope] = []
    start = taken = 0
    for token in [*SCOPE_TOKEN.finditer(code), None]:
        end = token.start() if token else len(code)
        innermost = open_scopes[-1] if open_scopes else FILE_SCOPE
        upto = bisect_left(offsets, end, taken)
        if upto > taken:
            before = bisect_right(macro_starts, start)
            in_macro = before > 0 and start < declarations.macros[before - 1][1]
            terminator = token[0] if token else ""
            yield Segment(start, code[start:end], innermost, list(offsets[taken:upto]), terminator, in_macro)
            taken = upto
        if token and token[0] == "{":
            open_scopes.append(entered(code[start:end], innermost))
        elif token and token[0] == "}" and open_scopes:
            open_scopes.pop()
        start = end + 1
