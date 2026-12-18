"""Foundation decision 34's source checks: what the tree's text must hold, found without a build.

Each check reads the files `git` lists and returns findings in the form lint reports, so `check` prints one list.
"""

from __future__ import annotations

import hashlib
import posixpath
import re
from collections.abc import Callable, Sequence
from pathlib import Path

from lint_files import GUARD, GUARD_END, VENDORED, Finding, in_solver, listed_files, read_source
from lint_source import line_of, scan

PREFIX = "skeleton-source-"
GUARD_FIRST = f"{PREFIX}guard-first"
GUARD_LAST = f"{PREFIX}guard-last"
SOURCE_LIST = f"{PREFIX}source-list"
SMOKE_INCLUDES = f"{PREFIX}smoke-includes"
ANGLE_INCLUDE = f"{PREFIX}angle-include"
QUOTED_INCLUDE = f"{PREFIX}quoted-include"
FORBIDDEN_NAME = f"{PREFIX}forbidden-name"
VENDORED_DIGEST = f"{PREFIX}vendored-digest"
TARGET_NAME = f"{PREFIX}target-name"
LICENCE = f"{PREFIX}licence"
CHANGELOG = f"{PREFIX}changelog"

SOLVER_CMAKE = "solver/CMakeLists.txt"
SOLVER_LICENCE = "solver/LICENSE"
ROOT_LICENCE = "LICENSE"
CHANGELOG_PATH = "solver/CHANGELOG.md"
VERSION_HEADER = "solver/include/skeleton_solver/version.h"
SMOKE = "tests/smoke/unity_smoke.cpp"
RECORDED_DIGEST = "87a4bd810dbd970c2ca8c112ff3d2509a0fa389674e129c1376f54fdca0a004c"
POLICY_HEADING = "Versioning policy"
CHANGELOG_SECTIONS = ["API changes", "Output changes", "Upgrade steps"]

DIRECTIVE_LINE = re.compile(r"^[ \t]*#.*$", re.MULTILINE)
INCLUDE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*([<"])([^>"\n]*)[>"]', re.MULTILINE)
LIBRARY_SOURCES = re.compile(r"add_library\(\s*[\w:]+\s+STATIC\s+([^)]*)\)")
TARGET = re.compile(r"\b(?:add_library|add_executable|add_custom_target)\(\s*([^\s)]+)")
SNAKE_CASE = re.compile(r"[a-z][a-z0-9_]*")
NAMED_THING = re.compile(r"gtest|googletest|google[ _]test|clang[-_ ]?(?:format|tidy)|NOLINT", re.IGNORECASE)
VERSION_STRING = re.compile(r'version_string\s*=\s*"([^"]*)"')
HEADING = re.compile(r"^(#{2,3}) (.+?)[ \t]*$", re.MULTILINE)


def solver_files(listed: Sequence[str], suffix: str = "") -> list[str]:
    return [name for name in listed if in_solver(name) and name.endswith(suffix)]


def without_cmake_comments(text: str) -> str:
    return re.sub(r"#[^\n]*", "", text)


def guard_findings(relative: str, text: str) -> list[Finding]:
    """The guard's include is the first directive of a library source and its end the last."""
    code = scan(text).code
    directives = [(line_of(code, found.start()), re.sub(r"\s+", "", found[0]))
                  for found in DIRECTIVE_LINE.finditer(code)] or [(1, "")]
    wanted = ((GUARD_FIRST, "first", GUARD, directives[0]), (GUARD_LAST, "last", GUARD_END, directives[-1]))
    return [Finding(relative, line, check, f'the {which} directive is not #include "{Path(guard).name}"')
            for check, which, guard, (line, directive) in wanted if directive != f'#include"{Path(guard).name}"']


def listed_sources(cmake: str) -> list[tuple[int, str]]:
    """Each source the solver's library lists, with its line in the text."""
    found = LIBRARY_SOURCES.search(cmake)
    if not found:
        return []
    return [(line_of(cmake, found.start(1) + token.start()), token[0])
            for token in re.finditer(r"\S+", found[1])]


def source_list_findings(root: Path, listed: Sequence[str]) -> list[Finding]:
    if SOLVER_CMAKE not in listed:
        return [Finding(SOLVER_CMAKE, 1, SOURCE_LIST, "the solver has no CMakeLists.txt")]
    sources = solver_files(listed, ".cpp")
    named = listed_sources(without_cmake_comments(read_source(root / SOLVER_CMAKE)))
    named_paths = {f"solver/{each}" for _, each in named}
    return ([Finding(SOLVER_CMAKE, line, SOURCE_LIST, f"lists {each}, which is no file")
             for line, each in named if f"solver/{each}" not in sources]
            + [Finding(name, 1, SOURCE_LIST, f"not in the library's list in {SOLVER_CMAKE}")
               for name in sources if name not in named_paths])


def included(text: str) -> list[tuple[int, str, str]]:
    """Each include of a source as (line, bracket, target)."""
    code = scan(text).code
    return [(line_of(code, found.start()), found[1], found[2]) for found in INCLUDE.finditer(code)]


def smoke_findings(root: Path, listed: Sequence[str]) -> list[Finding]:
    """The unity smoke, once it exists, includes every library source."""
    if SMOKE not in listed:
        return []
    targets = {Path(target).name for _, _, target in included(read_source(root / SMOKE))}
    return [Finding(SMOKE, 1, SMOKE_INCLUDES, f"does not include {name}")
            for name in solver_files(listed, ".cpp") if Path(name).name not in targets]


def resolves_inside_solver(listed: Sequence[str], relative: str, target: str) -> bool:
    beside = posixpath.normpath(posixpath.join(posixpath.dirname(relative), target))
    public = posixpath.normpath(posixpath.join("solver/include", target))
    return any(in_solver(candidate) and candidate in listed for candidate in (beside, public))


def include_findings(listed: Sequence[str], relative: str, text: str) -> list[Finding]:
    found = []
    for line, bracket, target in included(text):
        if bracket == "<" and re.search(r"[./]", target):
            found.append(Finding(relative, line, ANGLE_INCLUDE, f"<{target}> has a dot or a slash"))
        elif bracket == '"' and not resolves_inside_solver(listed, relative, target):
            found.append(Finding(relative, line, QUOTED_INCLUDE, f'"{target}" resolves to no file inside solver/'))
    return found


def forbidden_name_findings(relative: str, text: str) -> list[Finding]:
    return [Finding(relative, line_of(text, found.start()), FORBIDDEN_NAME,
                    f"names the framework, a tool or a suppression: {found[0]}")
            for found in NAMED_THING.finditer(text)]


def per_solver_file(root: Path, listed: Sequence[str]) -> list[Finding]:
    found = []
    for relative in solver_files(listed):
        text = read_source(root / relative)
        found += forbidden_name_findings(relative, text)
        if relative.endswith((".h", ".cpp")):
            found += include_findings(listed, relative, text)
        if relative.endswith(".cpp"):
            found += guard_findings(relative, text)
    return found


def digest_of(root: Path, listed: Sequence[str]) -> str:
    """One SHA-256 over every vendored file's path beneath VENDORED and its bytes, in path order."""
    digest = hashlib.sha256()
    for name in sorted(each for each in listed if each.startswith(VENDORED)):
        digest.update(name.removeprefix(VENDORED).encode() + b"\0" + (root / name).read_bytes() + b"\0")
    return digest.hexdigest()


def digest_findings(root: Path, listed: Sequence[str]) -> list[Finding]:
    actual = digest_of(root, listed)
    if actual == RECORDED_DIGEST:
        return []
    return [Finding(VENDORED.rstrip("/"), 1, VENDORED_DIGEST, f"the vendored files hash to {actual}, not the recorded "
                                                               f"{RECORDED_DIGEST}")]


def target_name_findings(root: Path, listed: Sequence[str]) -> list[Finding]:
    found = []
    for relative in listed:
        if relative.startswith(VENDORED) or Path(relative).name != "CMakeLists.txt":
            continue
        text = without_cmake_comments(read_source(root / relative))
        found += [Finding(relative, line_of(text, each.start(1)), TARGET_NAME, f"{each[1]} is not in snake case")
                  for each in TARGET.finditer(text)
                  if not all(SNAKE_CASE.fullmatch(part) for part in each[1].split("::"))]
    return found


def licence_findings(root: Path, listed: Sequence[str]) -> list[Finding]:
    if not {ROOT_LICENCE, SOLVER_LICENCE} <= set(listed):
        return [Finding(SOLVER_LICENCE, 1, LICENCE, f"{ROOT_LICENCE} and {SOLVER_LICENCE} must both exist")]
    if (root / ROOT_LICENCE).read_bytes() != (root / SOLVER_LICENCE).read_bytes():
        return [Finding(SOLVER_LICENCE, 1, LICENCE, f"is not a byte copy of {ROOT_LICENCE}")]
    return []


def newest_entry(text: str) -> tuple[int, str, list[str]] | None:
    """The first version heading with its line and the names of its sections, or None if there is none."""
    headings = [(line_of(text, each.start()), len(each[1]), each[2]) for each in HEADING.finditer(text)]
    versions = [index for index, (_, depth, name) in enumerate(headings) if depth == 2 and name != POLICY_HEADING]
    if not versions:
        return None
    line, _, name = headings[versions[0]]
    entry = []
    for _, depth, section in headings[versions[0] + 1:]:
        if depth == 2:
            break
        entry.append(section)
    return line, name, entry


def changelog_findings(root: Path, listed: Sequence[str]) -> list[Finding]:
    if not {CHANGELOG_PATH, VERSION_HEADER} <= set(listed):
        return [Finding(CHANGELOG_PATH, 1, CHANGELOG, f"{CHANGELOG_PATH} and {VERSION_HEADER} must both exist")]
    version = VERSION_STRING.search(read_source(root / VERSION_HEADER))
    entry = newest_entry(read_source(root / CHANGELOG_PATH))
    if not version or not entry:
        return [Finding(CHANGELOG_PATH, 1, CHANGELOG, "holds no version entry, or the header no version_string")]
    line, name, sections = entry
    if name != version[1]:
        return [Finding(CHANGELOG_PATH, line, CHANGELOG, f"newest heading is {name}, the version {version[1]}")]
    if sections != CHANGELOG_SECTIONS:
        return [Finding(CHANGELOG_PATH, line, CHANGELOG, f"has sections {sections}, not {CHANGELOG_SECTIONS}")]
    return []


def source_findings(root: Path) -> list[Finding]:
    """Everything decision 34 refuses in the tree at `root`."""
    listed = listed_files(root)
    checks: list[Callable[[Path, Sequence[str]], list[Finding]]] = [
        per_solver_file, source_list_findings, smoke_findings, digest_findings, target_name_findings,
        licence_findings, changelog_findings]
    return sorted({each for check in checks for each in check(root, listed)})
