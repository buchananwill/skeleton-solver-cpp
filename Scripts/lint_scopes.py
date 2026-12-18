"""Where a position in a C++ source stands: the braces open around it, what each of them opens, and whether its
statement declares a function.

Lint decisions 54, 63 and 73. The text rules that read static state, `static` functions and pointer types share this
walk, so that it has one home. Each scan here is linear in the text.
"""

from __future__ import annotations

import re
from bisect import bisect_left
from collections.abc import Iterator, Sequence
from enum import Enum
from typing import NamedTuple

from lint_source import DIRECTIVE, blank

ATTRIBUTES = r"(?:\[\[(?:(?!\[\[)[^\]])*\]\]\s*|\balignas\s*\([^()]*\)\s*)*"
ATTRIBUTE_LIST = re.compile(ATTRIBUTES)
# The names and parentheses a requires-clause joins, each parenthesis collapsed to `#` first.
REQUIRES_CLAUSE = re.compile(r"\brequires\b\s*(?:[\w:]+|#)(?:\s*(?:&&|\|\|)\s*(?:[\w:]+|#))*")
PREPROCESSOR_LINE = re.compile(rf"{DIRECTIVE}.*$", re.MULTILINE)
# What of a directive is no code: the whole line, but of a macro whose body opens a brace only its name and parameters,
# so that the body's braces have the heads that stand in it.
DIRECTIVE_NOT_CODE = re.compile(
    rf"{DIRECTIVE}[ \t]*define[ \t]+\w++(?:\([^()\n]*\))?(?=[^\n]*\{{)|{DIRECTIVE}[^\n]*", re.MULTILINE)
NAME_BEFORE_PARENTHESIS = re.compile(r"\b(\w+)\s*\(")
# The parentheses after these hold no parameter list: an attribute's, a type's, or an export macro's.
NOT_A_PARAMETER_LIST_AFTER = re.compile(
    r"__declspec|__attribute__|alignas|decltype|typeof|__typeof__|[A-Z][A-Z0-9_]+")
BRACES_IN_AN_EXPRESSION = re.compile(r"\{\}(?=\s*[)>,])")  # they open no scope, and would cut a head in two
SCOPE_TOKEN = re.compile(r"[;{}]")
OPERATOR_NAME = re.compile(r"\boperator\s*(?:\(\s*\)|[^\w\s(]+)")  # its symbol is no `=` or `(` of the declaration
# `(*`, its qualifiers and name, and `)`: the declarator of a function pointer or of a pointer to an array. A calling
# convention stands against the `*`, and an array of such pointers has its bounds inside.
DECLARATOR = r"\(\s*(?:\w+(?=\*))?\*(?:\s*(?:\*|&|\b\w+\b))*(?:\s*\[[^\[\]()]*\])*\s*\)"
DECLARATOR_OF_A_POINTER = re.compile(DECLARATOR + r"\s*[(\[]")
DETAIL = "detail"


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
    within_detail: bool  # a namespace whose qualified name has the component `detail`
    namespaces_only: bool  # every brace open is a namespace's


FILE_SCOPE = Scope(Kind.NAMESPACE, False, False, True)


class Segment(NamedTuple):
    """A part of the text between two of `;{}`, and the offsets asked for within it."""

    start: int
    text: str
    scope: Scope  # what is open around it
    offsets: list[int]


def outermost_groups(text: str, brackets: str, resets: str = "") -> list[tuple[int, int]]:
    """The spans of the outermost matched pairs of the two brackets; a reset character ends every pair open."""
    opening, closing = brackets
    starts: list[int] = []
    groups: list[tuple[int, int]] = []
    for match in re.finditer(f"[{re.escape(brackets + resets)}]", text):
        if match[0] == opening:
            starts.append(match.start())
        elif match[0] != closing:
            starts.clear()
        elif starts:
            start = starts.pop()
            while groups and groups[-1][0] > start:
                groups.pop()
            groups.append((start, match.end()))
    return groups


def spans_replaced(text: str, spans: Sequence[tuple[int, int]], replacement: str) -> str:
    pieces: list[str] = []
    at = 0
    for start, end in spans:
        pieces += (text[at:start], replacement)
        at = end
    return "".join((*pieces, text[at:]))


def without_arguments(text: str) -> str:
    """The text without its attributes and its template argument lists, which say nothing of what it declares."""
    text = ATTRIBUTE_LIST.sub("", text)
    return spans_replaced(text, outermost_groups(text, "<>", ";{}"), "")


def without_non_parameter_lists(text: str) -> str:
    names = {match.end() - 1: match[1] for match in NAME_BEFORE_PARENTHESIS.finditer(text)}
    return spans_replaced(
        text, [group for group in outermost_groups(text, "()")
               if NOT_A_PARAMETER_LIST_AFTER.fullmatch(names.get(group[0], ""))], "")


def cleaned_head(head: str) -> str:
    """A head or a declaration without its directives, its attributes, its template argument lists and the
    parentheses that hold no parameter list."""
    return without_non_parameter_lists(without_arguments(PREPROCESSOR_LINE.sub("", head)))


def head_kind(head: str) -> Kind:
    """What the brace after this head opens."""
    head = cleaned_head(head)
    keyword = DECLARING_KEYWORD.search(head)
    if not keyword:
        return Kind.FUNCTION
    # A constrained class head holds parentheses that are no parameter list.
    collapsed = REQUIRES_CLAUSE.sub("", spans_replaced(head, outermost_groups(head, "()"), "#"))
    return Kind.FUNCTION if re.search(r"[(#]", collapsed) else KINDS[keyword[0]]


def namespace_components(head: str) -> list[str]:
    """The names a namespace head qualifies: `skeleton_solver` and `detail` for `skeleton_solver::detail`."""
    return re.findall(r"\w+", cleaned_head(head).partition("namespace")[2])


def declares_function(declaration: str) -> bool:
    """Whether the declaration's first `(` comes before any `=` and opens no function pointer's declarator."""
    declaration = OPERATOR_NAME.sub("operator", cleaned_head(declaration))
    opening, assignment = declaration.find("("), declaration.find("=")
    return (opening != -1 and (assignment == -1 or opening < assignment)
            and not DECLARATOR_OF_A_POINTER.match(declaration, opening))


def entered(head: str, enclosing: Scope) -> Scope:
    kind = head_kind(head)
    return Scope(kind, enclosing.within_function or kind == Kind.FUNCTION,
                 enclosing.within_detail or (kind == Kind.NAMESPACE and DETAIL in namespace_components(head)),
                 enclosing.namespaces_only and kind == Kind.NAMESPACE)


def segments_holding(code: str, offsets: Sequence[int]) -> Iterator[Segment]:
    """Each segment of the text that holds any of the offsets, which are in order, with the scope around it."""
    code = DIRECTIVE_NOT_CODE.sub(lambda directive: blank(directive[0]), code)
    code = BRACES_IN_AN_EXPRESSION.sub("  ", code)
    open_scopes: list[Scope] = []
    start = taken = 0
    for token in [*SCOPE_TOKEN.finditer(code), None]:
        end = token.start() if token else len(code)
        innermost = open_scopes[-1] if open_scopes else FILE_SCOPE
        upto = bisect_left(offsets, end, taken)
        if upto > taken:
            yield Segment(start, code[start:end], innermost, list(offsets[taken:upto]))
            taken = upto
        if token and token[0] == "{":
            open_scopes.append(entered(code[start:end], innermost))
        elif token and token[0] == "}" and open_scopes:
            open_scopes.pop()
        start = end + 1
