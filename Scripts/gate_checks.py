"""Foundation decision 34's source checks, the gate's detectors that need no build: what the tree's text must hold.

Each check reads the files `git` lists and returns findings in lint's form, so `check` prints one list. None of them
can be waived: `check` joins them to lint's list after the waivers apply. Every pattern here is linear in the text,
and a line number comes from one pass over its file.
"""

from __future__ import annotations

import posixpath
import re
from collections.abc import Callable, Iterable, Sequence
from itertools import pairwise
from pathlib import Path
from typing import NamedTuple

from gate_check_cmake import ROOT_CMAKE, cmake_findings
from gate_check_digest import digest_findings
from gate_check_version import ROOT_LICENCE, licence_findings, version_findings
from lint_files import (GUARD, GUARD_END, PUBLIC_INCLUDE, SMOKE, SOURCE_CHECK_PREFIX, UNITY_PROBE, Finding,
                        has_house_suffix, in_solver, listed_files, read_source, solver_files)
from lint_source import DIRECTIVE, DIRECTIVE_WITH_CONTINUATIONS, Source, line_finder, scan
from vendored_digest import RECORDED_DIGEST

GUARD_FIRST_CHECK = f"{SOURCE_CHECK_PREFIX}guard-first"
GUARD_LAST_CHECK = f"{SOURCE_CHECK_PREFIX}guard-last"
SMOKE_INCLUDES_CHECK = f"{SOURCE_CHECK_PREFIX}smoke-includes"
UNITY_PROBE_CHECK = f"{SOURCE_CHECK_PREFIX}unity-probe"
ANGLE_INCLUDE_CHECK = f"{SOURCE_CHECK_PREFIX}angle-include"
QUOTED_INCLUDE_CHECK = f"{SOURCE_CHECK_PREFIX}quoted-include"
INCLUDE_FORM_CHECK = f"{SOURCE_CHECK_PREFIX}include-form"
FORBIDDEN_NAME_CHECK = f"{SOURCE_CHECK_PREFIX}forbidden-name"

SOURCE_INPUTS = (ROOT_CMAKE, ROOT_LICENCE, "tests/CMakeLists.txt", "tests/run_suite.cmake", SMOKE, UNITY_PROBE,
                 "solver", "tests/third_party")  # what the checks read of a tree: files and directories
PROBE_LOOSENING = '#pragma GCC optimize("fp-contract=fast")'  # numeric decision 28's, before every library source
PUBLIC_INCLUDES = (PUBLIC_INCLUDE,)
UNITY_INCLUDES = (*PUBLIC_INCLUDES, "solver/src")  # where a quoted include of the smoke or the probe can resolve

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
        if not is_same_directive(directive[0], include):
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


def is_same_directive(directive: str, wanted: str) -> bool:
    """Whether the two differ in nothing but white space."""
    return re.sub(r"\s+", "", directive) == re.sub(r"\s+", "", wanted)


def paths_included(relative: str, texts: Iterable[str]) -> set[str]:
    """Each path that a quoted include of the texts can name, seen from the file at `relative`."""
    return {path for text in texts for each in includes_of(text, line_finder(text)) if each.bracket == '"'
            for path in include_candidates(relative, each.target, UNITY_INCLUDES)}


def unity_findings(root: Path, listed: Sequence[str], unity: str, check: str, missing: str) -> list[Finding]:
    """The unity file exists and includes every library source, each by the path it resolves to."""
    if unity not in listed:
        return [Finding(unity, 1, check, f"is missing, so {missing}")]
    named = paths_included(unity, [scan(read_source(root / unity)).code])
    return [Finding(unity, 1, check, f"does not include {name}")
            for name in solver_files(listed, ".cpp") if name not in named]


def smoke_findings(root: Path, listed: Sequence[str]) -> list[Finding]:
    return unity_findings(root, listed, SMOKE, SMOKE_INCLUDES_CHECK, "no unity build holds the library's sources")


def unity_probe_findings(root: Path, listed: Sequence[str]) -> list[Finding]:
    """The probe holds every library source, each straight after the pragma, as each source's guard restores the mode
    it found and an unloosened source proves nothing (numeric decision 28). It lists both kinds of source at once."""
    found = unity_findings(root, listed, UNITY_PROBE, UNITY_PROBE_CHECK, "no build loosens the library's sources")
    if UNITY_PROBE not in listed:
        return found
    source = scan(read_source(root / UNITY_PROBE))
    directives = [each[0] for each in DIRECTIVE_WITH_CONTINUATIONS.finditer(source.uncommented)]  # keeps the literal
    named = paths_included(UNITY_PROBE, [source.code])
    loosened = paths_included(UNITY_PROBE, [each for before, each in pairwise(directives)
                                            if is_same_directive(before, PROBE_LOOSENING)])
    return found + [Finding(UNITY_PROBE, 1, UNITY_PROBE_CHECK,
                            f"includes {name} with no {PROBE_LOOSENING} straight before")
                    for name in solver_files(listed, ".cpp") if name in named and name not in loosened]


CHECKS: tuple[Callable[[Path, Sequence[str]], list[Finding]], ...] = (
    solver_file_findings, cmake_findings, smoke_findings, unity_probe_findings, licence_findings, version_findings)


def source_findings(root: Path, recorded: str = RECORDED_DIGEST) -> list[Finding]:
    """Everything decision 34 refuses in the tree at `root`, the vendored files held to the recorded digest."""
    listed = listed_files(root)
    found = [each for check in CHECKS for each in check(root, listed)]
    return sorted({*found, *digest_findings(root, listed, recorded)})
