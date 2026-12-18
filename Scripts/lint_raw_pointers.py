"""`skeleton-raw-pointer` and `skeleton-raw-pointer-member`: each pointer type the code writes.

Lint decisions 67 to 74. A pointer type is spelt as the formatter lays it out, with its `*` against the type before it,
or as a function-pointer declarator. Each is judged by what stands around it: a data member's goes to the member rule,
which no waiver reaches, and a function a host calls, declared in a header of `solver/` outside `detail`, is the one
place a raw pointer may stand unwaived. The scan is one sweep of the braces, so that its cost is linear in the text.
"""

from __future__ import annotations

import re
from bisect import bisect_left
from collections.abc import Iterator
from functools import lru_cache
from typing import NamedTuple

from lint_scopes import (CLASS, FUNCTION, NAMESPACE, PREPROCESSOR_LINE, SCOPE_TOKEN, head_kind, namespace_components,
                         without_arguments, without_expression_braces)

# A `*` straight after a word or a `>`, but for `operator*` and `->*`; the second `*` of `**` follows a `*`.
WRITTEN_STAR = re.compile(r"(?<=[\w>])(?<!operator)(?<!->)\*")
# `(*`, an optional name and `)` then `(`, after a type that is not a keyword that takes an expression.
FUNCTION_POINTER = re.compile(r"(?P<word>(?<!\w)\w+|>)\s+(?P<hit>\(\s*\*+\s*\w*\s*\)\s*\()")
TAKES_AN_EXPRESSION = frozenset({"return", "co_return", "co_yield", "throw", "case"})
OPERATOR_NAME = re.compile(r"\boperator\s*(?:\(\s*\)|[^\w\s(]+)")  # its symbol is no `=` or `(` of the declaration
ALIAS = re.compile(r"\s*(?:using|typedef)\b")
DETAIL = "detail"


class Open(NamedTuple):
    """A brace still open: what it opens, and whether it or one outside it is a function body or a `detail` namespace."""

    kind: str
    within_function: bool
    within_detail: bool


class Placement(NamedTuple):
    offset: int
    member: bool  # a data member's pointer type
    at_boundary: bool  # the parameter or return type of a function a host calls


def written_pointer_types(code: str) -> list[int]:
    functions = [match.start("hit") for match in FUNCTION_POINTER.finditer(code)
                 if match["word"] not in TAKES_AN_EXPRESSION]
    return sorted([match.start() for match in WRITTEN_STAR.finditer(code)] + functions)


def opened(head: str, enclosing: list[Open]) -> Open:
    kind = head_kind(head)
    outer = enclosing[-1] if enclosing else Open(NAMESPACE, False, False)
    return Open(kind, outer.within_function or kind == FUNCTION,
                outer.within_detail or (kind == NAMESPACE and DETAIL in namespace_components(head)))


def is_function_like(declaration: str) -> bool:
    """Whether the declaration's first `(` comes before any `=`: a function, whose `*` is a parameter or a return."""
    declaration = OPERATOR_NAME.sub("operator", without_arguments(PREPROCESSOR_LINE.sub("", declaration)))
    opening, assignment = declaration.find("("), declaration.find("=")
    return opening != -1 and (assignment == -1 or opening < assignment)


def placements_in(code: str, start: int, end: int, within: Open, offsets: list[int]) -> Iterator[Placement]:
    """Each pointer type of one segment of the text, which is a part of a declaration between two of `;{}`."""
    declaration = code[start:end]
    function_like = is_function_like(declaration)
    is_alias = bool(ALIAS.match(PREPROCESSOR_LINE.sub("", declaration)))
    depth, at = 0, start
    for offset in offsets:
        depth += code.count("(", at, offset) - code.count(")", at, offset)
        at = offset
        member = within.kind == CLASS and depth == 0 and not function_like and not is_alias
        boundary = not within.within_function and not within.within_detail and function_like
        yield Placement(offset, member, boundary)


@lru_cache(maxsize=1)  # the three rules read each text in turn
def placements(code: str) -> tuple[Placement, ...]:
    code = without_expression_braces(code)
    pointers = written_pointer_types(code)
    found: list[Placement] = []
    enclosing: list[Open] = []
    start = taken = 0
    for token in [*SCOPE_TOKEN.finditer(code), None]:
        end = token.start() if token else len(code)
        upto = bisect_left(pointers, end, taken)
        segment = pointers[taken:upto]
        if segment:
            within = enclosing[-1] if enclosing else Open(NAMESPACE, False, False)
            found.extend(placements_in(code, start, end, within, segment))
            taken = upto
        if token and token[0] == "{":
            enclosing.append(opened(code[start:end], enclosing))
        elif token and token[0] == "}" and enclosing:
            enclosing.pop()
        start = end + 1
    return tuple(found)


def raw_pointer_offsets(code: str) -> Iterator[int]:
    """Each written pointer type but a data member's."""
    return (each.offset for each in placements(code) if not each.member)


def beyond_boundary_offsets(code: str) -> Iterator[int]:
    """The same, less the parameters and returns of the functions a host calls."""
    return (each.offset for each in placements(code) if not each.member and not each.at_boundary)


def raw_pointer_member_offsets(code: str) -> Iterator[int]:
    """Each written pointer type of a data member, which no waiver excuses."""
    return (each.offset for each in placements(code) if each.member)
