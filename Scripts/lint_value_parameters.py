"""`skeleton-value-parameter`: where a parameter of a type taken by value is a reference or pointer to const.

Lint decision 55. `value_parameters` holds the listed types. This file adds the types it declares of the same
kind, which are every `enum class` and every alias of a listed type or of a `strong_value` over one; an alias declared
in another file is not seen. Each pattern is linear in the length of the text, so that no source can stall lint.
"""

from __future__ import annotations

import re
from bisect import bisect_right
from collections import defaultdict
from collections.abc import Iterator

import value_parameters

LISTED = frozenset({*value_parameters.BUILTINS, *value_parameters.STANDARD, *value_parameters.PROJECT})
OWN_NAMESPACES = r"(?:skeleton_solver\w*::)*(?:detail::)?"
TYPE_NAME = r"[\w:]+(?: +[\w:]+)*"
ENUM_CLASS = re.compile(r"\benum\s+class\s+(\w+)")
STRONG_ALIAS = re.compile(rf"\busing\s+(\w+)\s*=\s*(?:\w+::)*strong_value\s*<[^,;<>]*,\s*({TYPE_NAME})\s*>\s*;")
PLAIN_ALIAS = re.compile(rf"\busing\s+(\w+)\s*=\s*({TYPE_NAME})\s*;")
# An angle bracket opens only after a word, as a template's does. A statement's parentheses hold a condition or an
# operand, and an `operator`'s symbol is no bracket.
BRACKET = re.compile(r"(?P<symbol>\boperator\s*(?:<=>|<<=?|<=?|>>=?|>=?|->))|->"
                     r"|(?P<statement>\b(?:if|while|for|switch|sizeof|alignof)\b(?:\s*constexpr)?\s*\()"
                     r"|(?P<lambda>\]\s*\()|\w\s*<|[(){}>;]")
NO_PARAMETERS = "x"  # an open parenthesis that holds none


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
    aliases_of: defaultdict[str, list[str]] = defaultdict(list)  # by the unqualified name of what they alias
    for alias, target in STRONG_ALIAS.findall(code) + PLAIN_ALIAS.findall(code):
        if spelled(target) in LISTED:
            declared.add(alias)
        else:
            aliases_of[spelled(target).rpartition("::")[2]].append(alias)
    # Each name is followed to its aliases once, so that a chain of them costs its length.
    unfollowed = list(declared)
    while unfollowed:
        found = set(aliases_of.pop(unfollowed.pop(), ())) - declared
        declared |= found
        unfollowed += found
    return declared


def type_pattern(side: str) -> str:
    """A listed or a view type, or any other name, which may be one the file declares."""
    listed = "|".join(r"\s+".join(map(re.escape, name.split())) for name in sorted(LISTED, key=len, reverse=True))
    views = "|".join(map(re.escape, value_parameters.VIEW_TEMPLATES))
    known = rf"{OWN_NAMESPACES}(?:(?:{views})\s*{nested_arguments(3)}|(?:{listed})\b)"
    return rf"(?:::)?(?:(?P<{side}_known>{known})|(?:\w+::)*(?P<{side}_named>\w+))"


def value_parameter_pattern() -> re.Pattern[str]:
    # What the rule refuses cannot be written through: a mutable reference is how a caller gets a result out.
    indirection = r"(?:&{1,2}|\*)(?:\s*const\b)?"
    parameter_end = r"(?=\s*(?:\w+\s*)?[,)=\[])"
    east = rf"(?P<east>{type_pattern('east')})\s+const\s*{indirection}"
    west = rf"\bconst\s+(?P<west>{type_pattern('west')})\s*{indirection}"
    return re.compile(rf"(?<![\w:])(?:{east}|{west}){parameter_end}")


VALUE_PARAMETER = value_parameter_pattern()


def close_bracket(opened: list[str], token: str) -> None:
    """Pop what the closing token ends: a `)`, `}` or `;` takes the angle brackets unclosed inside it with it."""
    if token == ">":
        if opened and opened[-1] == "<":
            opened.pop()
    elif token == "}":
        while opened and opened[-1] != "{":
            opened.pop()
        if opened:
            opened.pop()
    else:
        while opened and opened[-1] == "<":
            opened.pop()
        if token == ")" and opened and opened[-1] in ("(", NO_PARAMETERS):
            opened.pop()


def innermost_brackets(code: str) -> tuple[list[int], list[bool]]:
    """The offsets after which the innermost bracket changes, and whether it is then a parameter list's parenthesis."""
    offsets, inside, opened = [0], [False], []
    for match in BRACKET.finditer(code):
        token = match[0]
        if match["symbol"] or token == "->":
            continue
        if match["statement"]:
            opened.append(NO_PARAMETERS)
        elif match["lambda"]:
            opened.append("(")
        elif token == "(":
            # Among a template's arguments it is a function type's, as in `std::function<void(int const&)>`.
            opened.append(NO_PARAMETERS if opened and opened[-1] == "<" else "(")
        elif token.endswith("<"):
            opened.append("<")
        elif token == "{":
            opened.append(token)
        else:
            close_bracket(opened, token)
        offsets.append(match.end())
        inside.append(bool(opened) and opened[-1] == "(")
    return offsets, inside


def value_parameter_offsets(code: str) -> Iterator[int]:
    """Where a parameter of a listed type is a reference or pointer to const, or a view of one."""
    offsets, inside = innermost_brackets(code)
    declared = declared_types(code)
    for match in VALUE_PARAMETER.finditer(code):
        side = "east" if match["east"] else "west"
        listed = match[f"{side}_known"] or match[f"{side}_named"] in declared
        pointer_exempt = "*" in match[0] and spelled(match[side]) in value_parameters.POINTER_EXEMPT
        if listed and inside[bisect_right(offsets, match.start()) - 1] and not pointer_exempt:
            yield match.start()
