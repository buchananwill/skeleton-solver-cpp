"""Foundation decision 34's checks of what the library declares of itself: equal licences, one version, and the newest
changelog entry for it."""

from __future__ import annotations

import re
from collections.abc import Sequence
from itertools import takewhile
from pathlib import Path
from typing import NamedTuple

from lint_files import SOURCE_CHECK_PREFIX, Finding, read_source
from lint_source import scan

LICENCE_CHECK = f"{SOURCE_CHECK_PREFIX}licence"
VERSION_CHECK = f"{SOURCE_CHECK_PREFIX}version"
CHANGELOG_CHECK = f"{SOURCE_CHECK_PREFIX}changelog"

SOLVER_LICENCE = "solver/LICENSE"
ROOT_LICENCE = "LICENSE"
CHANGELOG_PATH = "solver/CHANGELOG.md"
VERSION_HEADER = "solver/include/skeleton_solver/version.h"
POLICY_HEADING = "Versioning policy"
BREAKING_MARKER = "breaking"
CHANGELOG_SECTIONS = ("API changes", "Output changes", "Upgrade steps")
VERSION_NUMBER = re.compile(r"\bversion_(major|minor|patch)\s*=\s*(\d+)")
VERSION_STRING = re.compile(r'\bversion_string\s*=\s*"([^"]*)"')
HEADING = re.compile(r"(#{2,3}) (.+)")
CODE_FENCE = re.compile(r" {0,3}(`{3,}|~{3,})")


def licence_findings(root: Path, listed: Sequence[str]) -> list[Finding]:
    missing = [Finding(name, 1, LICENCE_CHECK, "is missing") for name in (ROOT_LICENCE, SOLVER_LICENCE)
               if name not in listed]
    if missing:
        return missing
    if (root / ROOT_LICENCE).read_bytes() != (root / SOLVER_LICENCE).read_bytes():
        return [Finding(SOLVER_LICENCE, 1, LICENCE_CHECK, f"is not a byte copy of {ROOT_LICENCE}")]
    return []


def declared_version(text: str) -> tuple[str, list[str]]:
    """The header's version_string, and what keeps it from declaring one version; the string is empty then."""
    uncommented = scan(text).uncommented
    problems = []
    numbers = VERSION_NUMBER.findall(uncommented)
    strings = VERSION_STRING.findall(uncommented)
    parts = {part: [value for name, value in numbers if name == part] for part in ("major", "minor", "patch")}
    problems += [f"declares version_{part} {len(values)} times, not once" for part, values in parts.items()
                 if len(values) != 1]
    if len(strings) != 1:
        problems.append(f"declares version_string {len(strings)} times, not once")
    if problems:
        return "", problems
    expected = ".".join(values[0] for values in parts.values())
    if not re.fullmatch(rf"{re.escape(expected)}(?:[-+].*)?", strings[0]):
        return "", [f"has the version_string {strings[0]}, not one that begins with its numbers {expected}"]
    return strings[0], []


class Heading(NamedTuple):
    line: int
    depth: int
    name: str


def headings_of(text: str) -> list[Heading]:
    """The headings of depth two and three, those inside a code fence left out."""
    found = []
    fence = ""
    for number, line in enumerate(text.split("\n"), 1):
        opening = CODE_FENCE.match(line)
        if fence:
            fence = "" if line.lstrip().startswith(fence * 3) else fence
        elif opening:
            fence = opening[1][0]
        elif heading := HEADING.fullmatch(line.rstrip()):
            found.append(Heading(number, len(heading[1]), heading[2]))
    return found


class Entry(NamedTuple):
    heading: Heading
    sections: tuple[str, ...]


def newest_entry(text: str) -> Entry | None:
    """The first version heading with the names of its sections, or None if there is none."""
    headings = headings_of(text)
    versions = [index for index, each in enumerate(headings) if each.depth == 2 and each.name != POLICY_HEADING]
    if not versions:
        return None
    following = takewhile(lambda each: each.depth == 3, headings[versions[0] + 1:])
    return Entry(headings[versions[0]], tuple(each.name for each in following))


def names_version(heading: str, version: str) -> bool:
    """The heading is the version, and before 1.0 it may add the marker that the entry is breaking."""
    rest = heading.removeprefix(version)
    return heading.startswith(version) and (not rest or (rest.startswith(" ") and BREAKING_MARKER in rest.lower()))


def changelog_text_findings(text: str, version: str) -> list[Finding]:
    entry = newest_entry(text)
    if entry is None:
        return [Finding(CHANGELOG_PATH, 1, CHANGELOG_CHECK, "holds no version entry")]
    line, _, name = entry.heading
    if not names_version(name, version):
        return [Finding(CHANGELOG_PATH, line, CHANGELOG_CHECK, f"newest heading is {name}, the version {version}")]
    if entry.sections != CHANGELOG_SECTIONS:
        return [Finding(CHANGELOG_PATH, line, CHANGELOG_CHECK,
                        f"has sections {list(entry.sections)}, not {list(CHANGELOG_SECTIONS)}")]
    return []


def version_findings(root: Path, listed: Sequence[str]) -> list[Finding]:
    """The header declares one version, and the newest changelog entry is for it."""
    found = []
    version = ""
    if VERSION_HEADER not in listed:
        found.append(Finding(VERSION_HEADER, 1, VERSION_CHECK, "is missing"))
    else:
        version, problems = declared_version(read_source(root / VERSION_HEADER))
        found += [Finding(VERSION_HEADER, 1, VERSION_CHECK, problem) for problem in problems]
    if CHANGELOG_PATH not in listed:
        found.append(Finding(CHANGELOG_PATH, 1, CHANGELOG_CHECK, "is missing"))
    elif version:
        found += changelog_text_findings(read_source(root / CHANGELOG_PATH), version)
    return found
