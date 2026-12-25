"""Foundation decision 34's checks of the CMake text: target names in snake case, and the library's list of sources."""

from __future__ import annotations

import posixpath
import re
from collections.abc import Sequence
from pathlib import Path
from typing import NamedTuple

from lint_files import SOURCE_CHECK_PREFIX, VENDORED, Finding, read_source, solver_files
from lint_source import line_finder
from lint_text_rules import SNAKE_STEM

SOURCE_LIST_CHECK = f"{SOURCE_CHECK_PREFIX}source-list"
TARGET_NAME_CHECK = f"{SOURCE_CHECK_PREFIX}target-name"

SOLVER_CMAKE = "solver/CMakeLists.txt"
ROOT_CMAKE = "CMakeLists.txt"
SNAKE_CASE = re.compile(SNAKE_STEM)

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
