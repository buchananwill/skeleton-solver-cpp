"""Foundation decision 34's source checks, the gate's detectors that need no build: what the tree's text must hold.

Each check reads the files `git` lists and returns findings in lint's form, so `check` prints one list. None of them
can be waived: `check` joins them to lint's list after the waivers apply. Every pattern here is linear in the text,
and a line number comes from one pass over its file.
"""

from __future__ import annotations

import hashlib
import posixpath
import re
from collections.abc import Callable, Iterable, Sequence
from itertools import pairwise, takewhile
from pathlib import Path
from typing import NamedTuple

import programs
from lint_files import (GUARD, GUARD_END, PUBLIC_INCLUDE, SMOKE, UNITY_PROBE, VENDORED, Finding, has_house_suffix,
                        in_solver, listed_files, read_source)
from lint_source import DIRECTIVE, DIRECTIVE_WITH_CONTINUATIONS, Source, line_finder, scan
from lint_text_rules import SNAKE_STEM
from vendored_digest import RECORDED_DIGEST

PREFIX = "source-"
GUARD_FIRST_CHECK = f"{PREFIX}guard-first"
GUARD_LAST_CHECK = f"{PREFIX}guard-last"
SOURCE_LIST_CHECK = f"{PREFIX}source-list"
SMOKE_INCLUDES_CHECK = f"{PREFIX}smoke-includes"
UNITY_PROBE_CHECK = f"{PREFIX}unity-probe"
ANGLE_INCLUDE_CHECK = f"{PREFIX}angle-include"
QUOTED_INCLUDE_CHECK = f"{PREFIX}quoted-include"
INCLUDE_FORM_CHECK = f"{PREFIX}include-form"
FORBIDDEN_NAME_CHECK = f"{PREFIX}forbidden-name"
VENDORED_DIGEST_CHECK = f"{PREFIX}vendored-digest"
TARGET_NAME_CHECK = f"{PREFIX}target-name"
LICENCE_CHECK = f"{PREFIX}licence"
VERSION_CHECK = f"{PREFIX}version"
CHANGELOG_CHECK = f"{PREFIX}changelog"

SOLVER_CMAKE = "solver/CMakeLists.txt"
ROOT_CMAKE = "CMakeLists.txt"
SOLVER_LICENCE = "solver/LICENSE"
ROOT_LICENCE = "LICENSE"
CHANGELOG_PATH = "solver/CHANGELOG.md"
VERSION_HEADER = "solver/include/skeleton_solver/version.h"
VENDOR_BUILD = "tests/third_party/CMakeLists.txt"
SOURCE_INPUTS = (ROOT_CMAKE, ROOT_LICENCE, "tests/CMakeLists.txt", "tests/run_suite.cmake", SMOKE, UNITY_PROBE,
                 "solver", "tests/third_party")  # what the checks read of a tree: files and directories
PROBE_LOOSENING = '#pragma GCC optimize("fp-contract=fast")'  # numeric decision 28's, before every library source
POLICY_HEADING = "Versioning policy"
BREAKING_MARKER = "breaking"
CHANGELOG_SECTIONS = ("API changes", "Output changes", "Upgrade steps")
PUBLIC_INCLUDES = (PUBLIC_INCLUDE,)
SMOKE_INCLUDES = (*PUBLIC_INCLUDES, "solver/src")

INCLUDING_DIRECTIVE = re.compile(rf"{DIRECTIVE}[ \t]*(?P<keyword>include\w*|import)\b[ \t]*"
                                 r"(?:<(?P<angle>[^>\n]*)>|\"(?P<quoted>[^\"\n]*)\")?", re.MULTILINE)
NAMED_THING = re.compile(r"gtest|gmock|google[\s_-]*(?:test|mock)|clang[\s_-]*(?:format|tidy)", re.IGNORECASE)
# The layers built on solver/ (headless demo decision 4): their directories, targets and namespaces.
LATER_LAYER = re.compile(r"(?<![a-z])demo(?![a-z])|oracle[\s_-]*reader|skeleton_solver_oracle|skeleton_svg",
                         re.IGNORECASE)
# The window over the demo (viewer decision 9 and exit 8): SDL, Dear ImGui and the viewer's own names.
VIEWER_LAYER = re.compile(r"(?<![a-z])sdl(?![a-z])|imgui|(?<![a-z])viewer(?![a-z])", re.IGNORECASE)
FORBIDDEN_NAMES = ((NAMED_THING, "the framework or a tool"), (LATER_LAYER, "the demo or the reader"),
                   (VIEWER_LAYER, "SDL, Dear ImGui or the viewer"))
# The test groups that the gate's ThreadSanitizer row runs (interactive demo exit decision 21).
THREAD_CHECKED_TESTS = tuple(f"skeleton.interactive_demo.{group}"
                             for group in ("worker", "worker_environment", "solved", "solving", "session"))
VERSION_NUMBER = re.compile(r"\bversion_(major|minor|patch)\s*=\s*(\d+)")
VERSION_STRING = re.compile(r'\bversion_string\s*=\s*"([^"]*)"')
HEADING = re.compile(r"(#{2,3}) (.+)")
CODE_FENCE = re.compile(r" {0,3}(`{3,}|~{3,})")
SNAKE_CASE = re.compile(SNAKE_STEM)

# -- source files ------------------------------------------------------------------------------------------------------


def solver_files(listed: Sequence[str], suffix: str = "") -> list[str]:
    return [name for name in listed if in_solver(name) and name.endswith(suffix)]


class Include(NamedTuple):
    line: int
    keyword: str  # include, include_next, import
    bracket: str  # `<` or `"`, empty where the directive names no literal
    target: str


def include_of(found: re.Match[str], line: int) -> Include:
    if found["angle"] is not None:
        return Include(line, found["keyword"], "<", found["angle"])
    if found["quoted"] is not None:
        return Include(line, found["keyword"], '"', found["quoted"])
    return Include(line, found["keyword"], "", "")


def includes_of(code: str, line_at: Callable[[int], int]) -> list[Include]:
    """Each include-like directive of a source's code, as scanned, with its line."""
    return [include_of(found, line_at(found.start())) for found in INCLUDING_DIRECTIVE.finditer(code)]


def include_candidates(relative: str, target: str, roots: Sequence[str]) -> list[str]:
    """The paths a quoted include can name: beside the file, or beneath one of the include directories."""
    return [posixpath.normpath(posixpath.join(base, target)) for base in (posixpath.dirname(relative), *roots)]


def resolves_inside_solver(listed: Sequence[str], relative: str, target: str) -> bool:
    return any(in_solver(candidate) and candidate in listed
               for candidate in include_candidates(relative, target, PUBLIC_INCLUDES))


def include_findings(listed: Sequence[str], relative: str, includes: Sequence[Include]) -> list[Finding]:
    found = []
    for line, keyword, bracket, target in includes:
        if keyword != "include" or not bracket:
            found.append(Finding(relative, line, INCLUDE_FORM_CHECK,
                                 f"#{keyword} is not an include of a quoted or angle-bracket literal, so it cannot "
                                 "be checked"))
        elif bracket == "<" and re.search(r"[./]", target):
            found.append(Finding(relative, line, ANGLE_INCLUDE_CHECK, f"<{target}> has a dot or a slash"))
        elif bracket == '"' and not resolves_inside_solver(listed, relative, target):
            found.append(Finding(relative, line, QUOTED_INCLUDE_CHECK,
                                 f'"{target}" resolves to no file inside solver/'))
    return found


def guard_findings(relative: str, source: Source, line_at: Callable[[int], int]) -> list[Finding]:
    """The guard's include is the first directive of a library source and its end the last.

    A directive runs through its line continuations, so a line of a macro's body is never a directive of its own.
    """
    directives = list(DIRECTIVE_WITH_CONTINUATIONS.finditer(source.code))
    if not directives:
        return [Finding(relative, 1, check, f"has no directive, so none is {which}")
                for check, which in ((GUARD_FIRST_CHECK, "the guard's"), (GUARD_LAST_CHECK, "its end"))]
    wanted = ((GUARD_FIRST_CHECK, "first", GUARD, directives[0]), (GUARD_LAST_CHECK, "last", GUARD_END, directives[-1]))
    found = []
    for check, which, guard, directive in wanted:
        include = f'#include "{Path(guard).name}"'
        if re.sub(r"\s+", "", directive[0]) != re.sub(r"\s+", "", include):
            message = f"the {which} directive is not {include}"
            found.append(Finding(relative, line_at(directive.start()), check, message))
    return found


def name_findings(relative: str, text: str, line_at: Callable[[int], int]) -> list[Finding]:
    """solver/ names no framework, tool, demo or reader; lint refuses a suppression itself."""
    return [Finding(relative, line_at(found.start()), FORBIDDEN_NAME_CHECK,
                    f"names {what}: {' '.join(found[0].split())}")
            for pattern, what in FORBIDDEN_NAMES for found in pattern.finditer(text)]


def solver_text_findings(listed: Sequence[str], relative: str, text: str) -> list[Finding]:
    line_at = line_finder(text)
    found = name_findings(relative, text, line_at)
    if has_house_suffix(relative):
        source = scan(text)
        found += include_findings(listed, relative, includes_of(source.code, line_at))
        if relative.endswith(".cpp"):
            found += guard_findings(relative, source, line_at)
    return found


def solver_file_findings(root: Path, listed: Sequence[str]) -> list[Finding]:
    return [each for relative in solver_files(listed)
            for each in solver_text_findings(listed, relative, read_source(root / relative))]


def smoke_findings(root: Path, listed: Sequence[str]) -> list[Finding]:
    """The unity smoke exists and includes every library source, each by the path it resolves to."""
    if SMOKE not in listed:
        return [Finding(SMOKE, 1, SMOKE_INCLUDES_CHECK, "is missing, so no unity build holds the library's sources")]
    named = paths_included(SMOKE, [scan(read_source(root / SMOKE)).code])
    return [Finding(SMOKE, 1, SMOKE_INCLUDES_CHECK, f"does not include {name}")
            for name in solver_files(listed, ".cpp") if name not in named]


def paths_included(relative: str, texts: Iterable[str]) -> set[str]:
    """Each path that a quoted include of the texts can name, seen from the file at `relative`."""
    return {path for text in texts for each in includes_of(text, line_finder(text)) if each.bracket == '"'
            for path in include_candidates(relative, each.target, SMOKE_INCLUDES)}


def is_loosening(directive: str) -> bool:
    return re.sub(r"\s+", "", directive) == re.sub(r"\s+", "", PROBE_LOOSENING)


def unity_probe_findings(root: Path, listed: Sequence[str]) -> list[Finding]:
    """The probe exists and includes every library source, each straight after the pragma, as each source's guard
    restores the mode it found and an unloosened source proves nothing (numeric decision 28)."""
    if UNITY_PROBE not in listed:
        return [Finding(UNITY_PROBE, 1, UNITY_PROBE_CHECK, "is missing, so no build loosens the library's sources")]
    code = scan(read_source(root / UNITY_PROBE)).uncommented  # which keeps the pragma's literal
    directives = [found[0] for found in DIRECTIVE_WITH_CONTINUATIONS.finditer(code)]
    named = paths_included(UNITY_PROBE, directives)
    loosened = paths_included(UNITY_PROBE, [each for before, each in pairwise(directives) if is_loosening(before)])
    sources = solver_files(listed, ".cpp")
    return ([Finding(UNITY_PROBE, 1, UNITY_PROBE_CHECK, f"does not include {name}")
             for name in sources if name not in named]
            + [Finding(UNITY_PROBE, 1, UNITY_PROBE_CHECK, f"includes {name} with no {PROBE_LOOSENING} straight before")
               for name in sources if name in named and name not in loosened])


# -- CMake -------------------------------------------------------------------------------------------------------------

# A bracket comment or argument that is never closed runs to the end of the text, as the quoted one cannot be left open.
CMAKE_TOKEN = re.compile(
    r"(?P<space>\s+)"
    r"|(?P<comment>#(?:\[(?P<comment_level>=*)\[.*?(?:\](?P=comment_level)\]|\Z)|[^\n]*))"
    r"|(?P<bracket>\[(?P<level>=*)\[.*?(?:\](?P=level)\]|\Z))"
    r'|(?P<quoted>"(?:\\.|[^"\\])*")'
    r"|(?P<parenthesis>[()])"
    r'|(?P<word>(?:\\.|[^\s()#"\\])+)'
    r"|(?P<stray>.)", re.DOTALL)
UNREADABLE = re.compile(r"[$\\]|@\w+@")  # a variable, a generator expression or an escape: its value is not known here
TARGET_COMMANDS = frozenset({"add_library", "add_executable", "add_custom_target"})
NOT_COMPILED = frozenset({"ALIAS", "INTERFACE", "IMPORTED"})
CMAKE_KEYWORDS = frozenset({"STATIC", "SHARED", "MODULE", "OBJECT", "EXCLUDE_FROM_ALL", "PRIVATE", "PUBLIC",
                            "INTERFACE", "FILE_SET", "BASE_DIRS", "FILES", "TYPE", "HEADERS", "CXX_MODULES"})


class Argument(NamedTuple):
    text: str
    line: int
    readable: bool


class Command(NamedTuple):
    name: str  # in lower case: CMake reads a command's name in any case
    line: int
    arguments: tuple[Argument, ...]


def argument_of(token: re.Match[str], line: int) -> list[Argument]:
    if token.lastgroup == "bracket":
        level = token["level"]
        return [Argument(token[0][len(level) + 2:].removesuffix(f"]{level}]"), line, True)]
    if token.lastgroup == "quoted":
        return [Argument(token[0][1:-1], line, not UNREADABLE.search(token[0]))]
    return [Argument(part, line, not UNREADABLE.search(part)) for part in token[0].split(";") if part]


def cmake_commands(text: str) -> list[Command]:
    """Each command with its arguments, comments dropped and quotes read; an unclosed command is dropped."""
    line_at = line_finder(text)
    commands: list[Command] = []
    name: re.Match[str] | None = None
    arguments: list[Argument] | None = None
    depth = 0
    for token in CMAKE_TOKEN.finditer(text):
        kind = token.lastgroup
        if kind in ("space", "comment"):
            continue
        if arguments is None:
            if kind == "word":
                name = token
            elif name is not None and token[0] == "(":
                arguments, depth = [], 1
            else:
                name = None
            continue
        if kind == "parenthesis":
            depth += 1 if token[0] == "(" else -1
        if depth == 0 and name is not None:
            commands.append(Command(name[0].lower(), line_at(name.start()), tuple(arguments)))
            name, arguments = None, None
        elif kind != "parenthesis":
            arguments += argument_of(token, line_at(token.start()))
    return commands


def cmake_files(listed: Sequence[str]) -> list[str]:
    return [name for name in listed if not name.startswith(VENDORED)
            and (Path(name).name == "CMakeLists.txt" or Path(name).suffix.lower() == ".cmake")]


def target_name_findings(relative: str, commands: Sequence[Command]) -> list[Finding]:
    found = []
    for each in commands:
        if each.name not in TARGET_COMMANDS or not each.arguments:
            continue
        name = each.arguments[0]
        if not name.readable:
            found.append(Finding(relative, name.line, TARGET_NAME_CHECK,
                                 f"the target name {name.text} cannot be read here, so its case is not checked"))
        elif not all(SNAKE_CASE.fullmatch(part) for part in name.text.split("::")):
            found.append(Finding(relative, name.line, TARGET_NAME_CHECK, f"{name.text} is not in snake case"))
    return found


def listed_sources(commands: Sequence[Command]) -> list[Argument]:
    """What the library commands list: a library's sources, and those `target_sources` adds."""
    listed: list[Argument] = []
    for each in commands:
        if each.name == "add_library" and each.arguments[1:2] and each.arguments[1].text.upper() not in NOT_COMPILED:
            listed += each.arguments[1:]
        elif each.name == "target_sources":
            listed += each.arguments[1:]
    return [argument for argument in listed if argument.text.upper() not in CMAKE_KEYWORDS]


def source_list_findings(listed: Sequence[str], commands: Sequence[Command]) -> list[Finding]:
    arguments = listed_sources(commands)
    unread = [Finding(SOLVER_CMAKE, each.line, SOURCE_LIST_CHECK,
                      f"{each.text} is a source that cannot be read here, so the list is not checked")
              for each in arguments if not each.readable]
    if unread:
        return unread
    named = [(each.line, each.text, posixpath.normpath(f"solver/{each.text}"))
             for each in arguments if each.text.endswith(".cpp")]
    sources = solver_files(listed, ".cpp")
    paths = {path for _, _, path in named}
    return ([Finding(SOLVER_CMAKE, line, SOURCE_LIST_CHECK, f"lists {text}, which is no file")
             for line, text, path in named if path not in sources]
            + [Finding(name, 1, SOURCE_LIST_CHECK, f"not in the library's list in {SOLVER_CMAKE}")
               for name in sources if name not in paths])


def cmake_findings(root: Path, listed: Sequence[str]) -> list[Finding]:
    found = []
    for relative in cmake_files(listed):
        commands = cmake_commands(read_source(root / relative))
        found += target_name_findings(relative, commands)
        if relative == SOLVER_CMAKE:
            found += source_list_findings(listed, commands)
    if SOLVER_CMAKE not in listed:
        found.append(Finding(SOLVER_CMAKE, 1, SOURCE_LIST_CHECK, "the solver has no CMakeLists.txt"))
    return found


# -- the vendored framework --------------------------------------------------------------------------------------------


def digest_of(root: Path, listed: Sequence[str]) -> str:
    """One SHA-256 over the vendored files and the file that builds them, each framed by its length and its bytes'."""
    digest = hashlib.sha256()
    for name in sorted(each for each in listed if each.startswith(VENDORED) or each == VENDOR_BUILD):
        for part in (name.encode(), (root / name).read_bytes()):
            digest.update(len(part).to_bytes(8, "big") + part)
    return digest.hexdigest()


def ignored_vendored(root: Path) -> list[str]:
    """Files beneath the vendored tree that git ignores, which the listing, and so the digest, never sees."""
    ignored = programs.git(root, "ls-files", "-z", "--others", "--ignored", "--exclude-standard", "--", VENDORED)
    return sorted(name for name in ignored.split("\0") if name and (root / name).is_file())


def digest_findings(root: Path, listed: Sequence[str], recorded: str) -> list[Finding]:
    found = [Finding(name, 1, VENDORED_DIGEST_CHECK, "is git-ignored inside the vendored tree, out of the digest")
             for name in ignored_vendored(root)]
    actual = digest_of(root, listed)
    if actual != recorded:
        found.append(Finding(VENDORED.rstrip("/"), 1, VENDORED_DIGEST_CHECK,
                             f"the vendored files and {VENDOR_BUILD} hash to {actual}, not the recorded {recorded}"))
    return found


# -- licence, version and changelog ------------------------------------------------------------------------------------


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


CHECKS: tuple[Callable[[Path, Sequence[str]], list[Finding]], ...] = (
    solver_file_findings, cmake_findings, smoke_findings, unity_probe_findings, licence_findings, version_findings)


def source_findings(root: Path, recorded: str = RECORDED_DIGEST) -> list[Finding]:
    """Everything decision 34 refuses in the tree at `root`, the vendored files held to the recorded digest."""
    listed = listed_files(root)
    found = [each for check in CHECKS for each in check(root, listed)]
    return sorted({*found, *digest_findings(root, listed, recorded)})
