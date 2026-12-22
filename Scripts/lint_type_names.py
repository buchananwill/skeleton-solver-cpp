"""`skeleton-duplicate-type`: a class or enum defined more than once in one namespace, whichever files define it.

Two libraries that each define one are a violation of the one-definition rule that no compiler or linker need report
(SSC.D472, SSC.D473). Nested and function-local types, specializations, aliases and declarations without a body are not
read. Of a conditional's branches only the first is read, so a type that only a later one defines is not.
"""

from __future__ import annotations

import re
from collections.abc import Iterator, Sequence
from pathlib import Path
from typing import NamedTuple

from lint_files import NOT_LINTED, Finding, read_source
from lint_scopes import ATTRIBUTE, declarations_of, segments_holding, without_non_parameter_lists
from lint_source import blank, translate
from lint_tidy import CONDITIONAL

CHECK = "skeleton-duplicate-type"
TYPE_KEYWORDS = "class|struct|union|enum"
TYPE_KEYWORD = re.compile(rf"\b(?:{TYPE_KEYWORDS})\b")
# What may stand before the name, its parentheses already taken out: an attribute, a specifier or an export macro.
SPECIFIER = rf"(?:{ATTRIBUTE}|(?:alignas|__declspec|__attribute__)\b|[A-Z][A-Z0-9_]+\s)\s*"
# From the keyword to the brace that opens the definition: the specifiers, the name, and any base list. A name followed
# by `<` is a specialization's, and a template parameter's `class` is followed by no body.
DEFINITION = re.compile(
    rf"(?:{TYPE_KEYWORDS})(?:(?<=enum)\s+(?:class|struct))?\s+(?:{SPECIFIER})*"
    r"(?P<name>(?:\w+\s*::\s*)*\w+)(?:\s+final)?\s*(?::(?!:).*)?", re.DOTALL)


class Definition(NamedTuple):
    name: str  # qualified by its namespaces
    path: str
    line: int


def first_branches(code: str) -> str:
    """The code with each `#elif` and `#else` branch blanked. The branches exclude one another, so reading one of them
    gives one definition of what each defines, and the braces that it alone would close."""
    later: list[bool] = []  # of each conditional open, whether a later branch of it is being read
    lines: list[str] = []
    for line in code.split("\n"):
        found = CONDITIONAL.match(line)
        directive = found[1] if found else ""
        if directive.startswith("if"):
            later.append(False)
        elif directive == "endif":
            del later[-1:]
        elif directive and later:
            later[-1] = True
        lines.append(blank(line) if any(later) else line)
    return "\n".join(lines)


def definitions(relative: str, text: str) -> Iterator[Definition]:
    """Each class and enum the file defines at namespace scope."""
    read, line_at = translate(text)
    declarations = declarations_of(first_branches(read.code))
    keywords = [found.start() for found in TYPE_KEYWORD.finditer(declarations.text)]
    for segment in segments_holding(declarations, keywords):
        if segment.terminator != "{" or segment.in_macro or not segment.scope.namespaces_only:
            continue
        for offset in segment.offsets:
            defined = DEFINITION.fullmatch(without_non_parameter_lists(segment.text[offset - segment.start:]))
            if defined:
                name = "::".join((*segment.scope.names, *re.findall(r"\w+", defined["name"])))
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
