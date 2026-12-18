"""`skeleton-mutable-static` and `skeleton-static-function`: each `static` the code declares.

Lint decisions 63 and 64. The two rules share one scan of the `static` declarations and report different rules, so that
a finding's check names the rule it breaks. The scan is linear in the text.
"""

from __future__ import annotations

import re
from collections.abc import Iterator
from functools import lru_cache
from typing import NamedTuple

from lint_scopes import (ATTRIBUTES, CONSTEXPR, Kind, Scope, cleaned_head, declarations_of,
                         parenthesis_precedes_assignment, segments_holding, without_arguments)

CONST = re.compile(r"\bconst\b")
STATEMENT_START = r"(?<![^;{}])"
STATIC_DECLARATION = re.compile(
    STATEMENT_START + r"(?P<before>[^;{}]*?)(?P<hit>\bstatic\b)\s*" + ATTRIBUTES + r"(?P<after>[^;={}]*)")
THREAD_LOCAL = re.compile(r"\bthread_local\b")


class Static(NamedTuple):
    offset: int
    constant: bool
    function: bool  # its first `(` comes before any `=`: a parameter list, or within a function body an initialiser
    scope: Scope


def is_constant(declaration: re.Match[str]) -> bool:
    # `cleaned_head` drops a type's template arguments and the parentheses of `decltype`, so that the first `(` left
    # ends the declared name. What stands before `static` holds only specifiers, and needs its lists gone alone.
    after = cleaned_head(declaration["after"]).partition("(")[0]
    text = f"{without_arguments(declaration['before'])} {after}"
    # `const` makes the object constant unless a `*` follows it, which leaves the pointer itself writable.
    return bool(CONSTEXPR.search(text) or CONST.search(text.rpartition("*")[2]))


@lru_cache(maxsize=1)  # the two rules read each text in turn
def statics(code: str) -> tuple[Static, ...]:
    read = declarations_of(code)
    declarations = list(STATIC_DECLARATION.finditer(read.text))
    standing: dict[int, tuple[bool, Scope]] = {}
    for segment in segments_holding(read, [declaration.start("hit") for declaration in declarations]):
        function = parenthesis_precedes_assignment(segment.text)
        standing.update((offset, (function, segment.scope)) for offset in segment.offsets)
    return tuple(Static(each.start("hit"), is_constant(each), *standing[each.start("hit")]) for each in declarations)


def mutable_static_offsets(code: str) -> Iterator[int]:
    """`thread_local`, and each `static` that declares an object which can change."""
    yield from (match.start() for match in THREAD_LOCAL.finditer(code))
    # A parenthesis opens a parameter list, but within a function body it opens an initialiser.
    yield from (each.offset for each in statics(code)
                if not each.constant and (not each.function or each.scope.kind == Kind.FUNCTION))


def static_function_offsets(code: str) -> Iterator[int]:
    """Each `static` at namespace scope whose first parenthesis comes before any `=`: a function of internal linkage."""
    return (each.offset for each in statics(code) if each.function and each.scope.namespaces_only)
