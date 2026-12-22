"""`skeleton-duplicate-type`: a class or enum defined more than once in one namespace, whichever files define it.

Two libraries that each define one are a violation of the one-definition rule that no compiler or linker need report
(SSC.D472, SSC.D473). Nested and function-local types, specializations, aliases and declarations without a body are not
read.
"""

from __future__ import annotations

import re
from collections.abc import Iterator, Sequence
from pathlib import Path
from typing import NamedTuple

from lint_files import NOT_LINTED, Finding, read_source
from lint_scopes import ATTRIBUTES, PARENTHESISED, declarations_of, segments_holding
from lint_source import translate

CHECK = "skeleton-duplicate-type"
TYPE_KEYWORD = re.compile(r"\b(?:class|struct|union|enum)\b")
# From the keyword to the brace that opens the definition: an export macro or attribute, the name, and any base list. A
# name followed by `<` is a specialization's, and a template parameter's `class` is followed by no body.
DEFINITION = re.compile(
    rf"(?:class|struct|union|enum(?:\s+(?:class|struct))?)\s+{ATTRIBUTES}(?:[A-Z][A-Z0-9_]+\s*(?:{PARENTHESISED})?\s+)?"
    r"(?P<name>(?:\w+\s*::\s*)*\w+)(?:\s+final)?\s*(?::(?!:).*)?", re.DOTALL)


class Definition(NamedTuple):
    name: str  # qualified by its namespaces
    path: str
    line: int


def definitions(relative: str, text: str) -> Iterator[Definition]:
    """Each class and enum the file defines at namespace scope."""
    read, line_at = translate(text)
    declarations = declarations_of(read.code)
    keywords = [found.start() for found in TYPE_KEYWORD.finditer(declarations.text)]
    for segment in segments_holding(declarations, keywords):
        if segment.terminator != "{" or segment.in_macro or not segment.scope.namespaces_only:
            continue
        for offset in segment.offsets:
            defined = DEFINITION.fullmatch(segment.text, offset - segment.start)
            if defined:
                parts = (*segment.scope.names, *re.findall(r"\w+", defined["name"]))
                name = "::".join(part for part in parts if part != "inline")
                yield Definition(name, relative, line_at(offset))
                break  # `enum class` holds two keywords of one definition


def duplicate_type_findings(root: Path, names: Sequence[str]) -> list[Finding]:
    """A finding at each definition of a name that the named files define more than once."""
    found: dict[str, list[Definition]] = {}
    for relative in names:
        if relative not in NOT_LINTED:
            for each in definitions(relative, read_source(root / relative)):
                found.setdefault(each.name, []).append(each)
    return [Finding(each.path, each.line, CHECK,
                    f"{each.name} is also defined at "
                    + ", ".join(f"{other.path}:{other.line}" for other in every if other != each))
            for every in found.values() if len(every) > 1 for each in every]
