"""`skeleton-raw-pointer` and `skeleton-raw-pointer-member`: each pointer type the code writes.

Lint decisions 67 to 74. A pointer type is spelt as the formatter lays it out, with its `*` against the type before it,
or as a function-pointer declarator. Each is judged by what stands around it: a data member's goes to the member rule,
which no waiver reaches, and a function a host calls, declared in a header of `solver/include/` outside `detail`, is
the one place a raw pointer may stand unwaived. The scan is one sweep of the braces, so that its cost is linear in the
text.
"""

from __future__ import annotations

import re
from collections.abc import Iterator
from functools import lru_cache
from typing import NamedTuple

from lint_scopes import (CALLING_CONVENTION, PARENTHESISED, POINTER_DECLARATOR, TAKES_AN_EXPRESSION, TYPE_OF, Kind,
                         Segment, declarations_of, declares_object, parenthesis_precedes_assignment, segments_holding)

# A `*` straight after a word or a `>`, but for `operator*` and `->*`; the second `*` of `**` follows a `*`.
WRITTEN_STAR = re.compile(r"(?<=[\w>])(?<!operator)(?<!->)\*")
# The same after the parentheses of `decltype` or `typeof`; the formatter leaves any other `)*`, as `(a)*b`, to a
# multiplication.
DECLTYPE_STAR = re.compile(rf"\b{TYPE_OF}\s*{PARENTHESISED}(?P<hit>\*)")
# A declarator after a type that is no keyword that takes an expression. The formatter spaces a declarator's `(` from
# its type, and a call's from nothing, so that the required space parts one from the other. A `>` that closes a
# template's list stands against what it closes, where the formatter spaces a comparison and a shift.
FUNCTION_POINTER = re.compile(rf"(?P<word>(?<!\w)\w+|(?<=\w)&&?|(?<![\s>])>+)\s+(?P<hit>{POINTER_DECLARATOR})")
# A declarator that names a calling convention is laid out against its type: `void(__stdcall* callback)(int)`.
CONVENTION_POINTER = re.compile(rf"(?<=[\w>&*])(?P<hit>(?=\(\s*{CALLING_CONVENTION}){POINTER_DECLARATOR})")
ALIAS = re.compile(r"\s*(?:using|typedef)\b")


class Placement(NamedTuple):
    offset: int
    member: bool  # a data member's pointer type
    at_boundary: bool  # the parameter or return type of a function a host calls


def written_pointer_types(code: str) -> list[int]:
    declarators = [match.start("hit") for match in FUNCTION_POINTER.finditer(code)
                   if match["word"] not in TAKES_AN_EXPRESSION]
    declarators += [match.start("hit") for match in CONVENTION_POINTER.finditer(code)]
    stars = {match.start() for match in WRITTEN_STAR.finditer(code)}
    stars |= {match.start("hit") for match in DECLTYPE_STAR.finditer(code)}
    # A declarator is judged at its `(`, so the `*` that stands against a convention inside it is not judged again.
    stars -= {code.index("*", offset) for offset in declarators}
    return sorted(stars.union(declarators))


def placements_in(segment: Segment) -> Iterator[Placement]:
    """Each pointer type of one segment, which is a part of a declaration between two of `;{}`."""
    declaration, scope = segment.text, segment.scope
    function = parenthesis_precedes_assignment(declaration) and not (
        scope.kind == Kind.NAMESPACE and declares_object(declaration, segment.terminator))
    is_alias = bool(ALIAS.match(declaration))
    depth, at = 0, 0
    for offset in segment.offsets:
        within = offset - segment.start
        depth += declaration.count("(", at, within) - declaration.count(")", at, within)
        at = within
        member = scope.kind == Kind.CLASS and depth == 0 and not function and not is_alias
        boundary = not segment.in_macro and not scope.within_function and not scope.within_detail and function
        yield Placement(offset, member, boundary)


@lru_cache(maxsize=1)  # the three rules read each text in turn
def placements(code: str) -> tuple[Placement, ...]:
    declarations = declarations_of(code)
    return tuple(placement
                 for segment in segments_holding(declarations, written_pointer_types(declarations.text))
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
