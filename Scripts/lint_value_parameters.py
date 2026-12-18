"""`skeleton-value-parameter`: where a parameter of a type taken by value is a reference or pointer to const.

Foundation decision 55. `value_parameters` holds the listed types. This file adds the types it declares of the same
kind, which are every `enum class` and every alias of a listed type or of a `strong_value` over one; an alias declared
in another file is not seen. Each pattern is linear in the length of the text, so that no source can stall lint.
"""

from __future__ import annotations

import re
from bisect import bisect_right
from collections.abc import Iterator

import value_parameters

LISTED = frozenset({*value_parameters.BUILTINS, *value_parameters.STANDARD, *value_parameters.PROJECT})
OWN_NAMESPACES = r"(?:skeleton_solver\w*::)*(?:detail::)?"
TYPE_NAME = r"[\w:]+(?: +[\w:]+)*"
ENUM_CLASS = re.compile(r"\benum\s+class\s+(\w+)")
STRONG_ALIAS = re.compile(rf"\busing\s+(\w+)\s*=\s*(?:\w+::)*strong_value\s*<[^,;<>]*,\s*({TYPE_NAME})\s*>\s*;")
PLAIN_ALIAS = re.compile(rf"\busing\s+(\w+)\s*=\s*({TYPE_NAME})\s*;")
BRACKET = re.compile(r"->|\w\s*<|[(){}>]")  # an angle bracket opens only after a word, as a template's does


def nested_arguments(depth: int) -> str:
    """An angle-bracketed argument list that holds up to `depth - 1` more, and runs on past no statement."""
    arguments = r"<[^<>;(){}]*>"
    for _ in range(depth - 1):
        arguments = rf"<(?:[^<>;(){{}}]|{arguments})*>"
    return arguments


def spelled(name: str) -> str:
    """The type's name as one run of single spaces, with the library's own namespaces dropped."""
    return re.sub(rf"^(?:::)?{OWN_NAMESPACES}", "", " ".join(name.split()))


def declared_types(code: str) -> set[str]:
    """What this file declares of the listed kind: its enum classes, and its aliases of them or of a listed type."""
    declared = set(ENUM_CLASS.findall(code))
    aliases = STRONG_ALIAS.findall(code) + PLAIN_ALIAS.findall(code)
    while found := {alias for alias, target in aliases
                    if spelled(target) in LISTED or spelled(target).rpartition("::")[2] in declared} - declared:
        declared |= found
    return declared


def type_pattern(declared: set[str]) -> str:
    """A listed or a view type, or one declared here under any qualification, which a nested enum is spelt with."""
    listed = "|".join(r"\s+".join(map(re.escape, name.split())) for name in sorted(LISTED, key=len, reverse=True))
    views = "|".join(map(re.escape, value_parameters.VIEW_TEMPLATES))
    kinds = [rf"{OWN_NAMESPACES}(?:(?:{views})\s*{nested_arguments(3)}|{listed})"]
    if declared:
        kinds.append(rf"(?:\w+::)*(?:{'|'.join(map(re.escape, sorted(declared, key=len, reverse=True)))})")
    return rf"(?:::)?(?:{'|'.join(kinds)})"


def value_parameter_pattern(code: str) -> re.Pattern[str]:
    kind = type_pattern(declared_types(code))
    # What the rule refuses cannot be written through: a mutable reference is how a caller gets a result out.
    indirection = r"(?:&{1,2}|\*)(?:\s*const\b)?"
    parameter_end = r"(?=\s*(?:\w+\s*)?[,)=\[])"
    return re.compile(rf"(?<![\w:])(?:(?P<east>{kind})\s+const\s*{indirection}|\bconst\s+(?P<west>{kind})\s*{indirection})"
                      + parameter_end)


def close_bracket(opened: list[str], token: str) -> None:
    """Pop what the closing token ends: a `)` or `}` takes the angle brackets unclosed inside it with it."""
    if token == ">":
        if opened and opened[-1] == "<":
            opened.pop()
    elif token == ")":
        while opened and opened[-1] == "<":
            opened.pop()
        if opened and opened[-1] == "(":
            opened.pop()
    else:
        while opened and opened[-1] != "{":
            opened.pop()
        if opened:
            opened.pop()


def innermost_brackets(code: str) -> tuple[list[int], list[bool]]:
    """The offsets after which the innermost bracket changes, and whether it is then a parenthesis."""
    offsets, inside, opened = [0], [False], []
    for match in BRACKET.finditer(code):
        token = match[0]
        if token.endswith("<"):
            opened.append("<")
        elif token in ("(", "{"):
            opened.append(token)
        elif token != "->":
            close_bracket(opened, token)
        offsets.append(match.end())
        inside.append(bool(opened) and opened[-1] == "(")
    return offsets, inside


def value_parameter_offsets(code: str) -> Iterator[int]:
    """Where a parameter of a listed type is a reference or pointer to const, or a view of one."""
    offsets, inside = innermost_brackets(code)
    for match in value_parameter_pattern(code).finditer(code):
        pointer_exempt = "*" in match[0] and spelled(match["east"] or match["west"]) in value_parameters.POINTER_EXEMPT
        if inside[bisect_right(offsets, match.start()) - 1] and not pointer_exempt:
            yield match.start()
