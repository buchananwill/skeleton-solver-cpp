"""`skeleton-raw-pointer` and `skeleton-raw-pointer-member`: each pointer type the code writes.

Lint decisions 67 to 74. A pointer type is spelt as the formatter lays it out, with its `*` against the type before it,
or as a function-pointer declarator. Each is judged by what stands around it: a data member's goes to the member rule,
which no waiver reaches, and a function a host calls, declared in a header of `solver/` outside `detail`, is the one
place a raw pointer may stand unwaived. The scan is one sweep of the braces, so that its cost is linear in the text.
"""

from __future__ import annotations

import re
from collections.abc import Iterator
from functools import lru_cache
from typing import NamedTuple

from lint_scopes import DECLARATOR, PREPROCESSOR_LINE, Kind, Segment, declares_function, segments_holding

# A `*` straight after a word or a `>`, but for `operator*` and `->*`; the second `*` of `**` follows a `*`.
WRITTEN_STAR = re.compile(r"(?<=[\w>])(?<!operator)(?<!->)\*")
# The same after a `decltype`'s parentheses; the formatter leaves any other `)*`, as `(a)*b`, to a multiplication.
DECLTYPE_STAR = re.compile(r"\bdecltype\s*\((?:[^()]|\((?:[^()]|\([^()]*\))*\))*\)(?P<hit>\*)")
# A declarator after a type that is no keyword that takes an expression. The formatter spaces a declarator's `(` from
# its type, and a call's from nothing, so that the required space parts one from the other.
FUNCTION_POINTER = re.compile(rf"(?P<word>(?<!\w)\w+|(?<=\w)&&?|>)\s+(?P<hit>{DECLARATOR}\s*[(\[])")
TAKES_AN_EXPRESSION = frozenset({
    "alignof", "and", "and_eq", "bitand", "bitor", "case", "catch", "co_await", "co_return", "co_yield", "compl",
    "constexpr", "decltype", "delete", "do", "else", "for", "if", "new", "noexcept", "not", "not_eq", "or", "or_eq",
    "requires", "return", "sizeof", "static_assert", "switch", "throw", "typeid", "while", "xor", "xor_eq"})
ALIAS = re.compile(r"\s*(?:using|typedef)\b")


class Placement(NamedTuple):
    offset: int
    member: bool  # a data member's pointer type
    at_boundary: bool  # the parameter or return type of a function a host calls


def written_pointer_types(code: str) -> list[int]:
    functions = [match.start("hit") for match in FUNCTION_POINTER.finditer(code)
                 if match["word"] not in TAKES_AN_EXPRESSION]
    decltypes = [match.start("hit") for match in DECLTYPE_STAR.finditer(code)]
    return sorted([match.start() for match in WRITTEN_STAR.finditer(code)] + decltypes + functions)


def placements_in(segment: Segment) -> Iterator[Placement]:
    """Each pointer type of one segment, which is a part of a declaration between two of `;{}`."""
    declaration, scope = segment.text, segment.scope
    function = declares_function(declaration)
    is_alias = bool(ALIAS.match(PREPROCESSOR_LINE.sub("", declaration)))
    depth, at = 0, 0
    for offset in segment.offsets:
        within = offset - segment.start
        depth += declaration.count("(", at, within) - declaration.count(")", at, within)
        at = within
        member = scope.kind == Kind.CLASS and depth == 0 and not function and not is_alias
        boundary = not scope.within_function and not scope.within_detail and function
        yield Placement(offset, member, boundary)


@lru_cache(maxsize=1)  # the three rules read each text in turn
def placements(code: str) -> tuple[Placement, ...]:
    return tuple(placement for segment in segments_holding(code, written_pointer_types(code))
                 for placement in placements_in(segment))


def raw_pointer_offsets(code: str) -> Iterator[int]:
    """Each written pointer type but a data member's."""
    return (each.offset for each in placements(code) if not each.member)


def beyond_boundary_offsets(code: str) -> Iterator[int]:
    """The same, less the parameters and returns of the functions a host calls."""
    return (each.offset for each in placements(code) if not each.member and not each.at_boundary)


def raw_pointer_member_offsets(code: str) -> Iterator[int]:
    """Each written pointer type of a data member, which no waiver excuses."""
    return (each.offset for each in placements(code) if each.member)
