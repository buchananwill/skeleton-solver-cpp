"""The proof of the source checks (foundation decision 35): each is planted alone in a scratch tree that this module
makes, and must fire its check and no other; the variants that are fine must leave every check silent.

The tree is small and conforming by construction, so a proof does not read the library's own text.
"""

from __future__ import annotations

import tempfile
from collections.abc import Callable, Sequence
from pathlib import Path
from typing import NamedTuple

import gate_checks
import lint_proof
import programs
from gate_check_cmake import SOLVER_CMAKE, SOURCE_LIST_CHECK, TARGET_NAME_CHECK
from gate_check_digest import VENDOR_BUILD, VENDORED_DIGEST_CHECK, digest_of
from gate_check_version import (CHANGELOG_CHECK, CHANGELOG_PATH, LICENCE_CHECK, ROOT_LICENCE, SOLVER_LICENCE,
                                VERSION_CHECK, VERSION_HEADER)
from gate_checks import (ANGLE_INCLUDE_CHECK, FORBIDDEN_NAME_CHECK, GUARD_FIRST_CHECK, GUARD_LAST_CHECK,
                         INCLUDE_FORM_CHECK, PROBE_LOOSENING, QUOTED_INCLUDE_CHECK, SMOKE_INCLUDES_CHECK,
                         UNITY_PROBE_CHECK)
from lint_files import SMOKE, UNITY_PROBE, VENDORED, Finding, listed_files

Edit = Callable[[Path], None]  # a change to the tree at a root


class Plant(NamedTuple):
    name: str
    edits: tuple[Edit, ...]
    fires: frozenset[str]  # the checks that must say so, and no others


CORE = "solver/src/core.cpp"
CORE_HEADER = "solver/src/core.h"
NOTICES = "solver/THIRD_PARTY_NOTICES.md"
TESTS_CMAKE = "tests/CMakeLists.txt"
VENDORED_SOURCE = f"{VENDORED}src/vendored.cc"
GUARD_INCLUDE = '#include "fp_guard.h"\n'
GUARD_END_INCLUDE = '#include "fp_guard_end.h"\n'
LICENCE_TEXT = "Permission is hereby granted.\n"
CORE_TEXT = f'{GUARD_INCLUDE}\n#include "core.h"\n\n#include <limits>\n\nint core();\n\n{GUARD_END_INCLUDE}'
GUARDED_TEXT = f"{GUARD_INCLUDE}\nint extra();\n\n{GUARD_END_INCLUDE}"
CHANGELOG_TEXT = ("# Changelog\n\n## Versioning policy\n\n- a policy\n\n## 1.2.3-dev\n\n### API changes\n\nnone\n\n"
                  "### Output changes\n\nnone\n\n### Upgrade steps\n\nnone\n")
VERSION_TEXT = ("#pragma once\n\ninline constexpr int version_major = 1;\ninline constexpr int version_minor = 2;\n"
                'inline constexpr int version_patch = 3;\ninline constexpr const char* version_string = "1.2.3-dev";\n')


def loosened_source(source: str) -> str:
    """The probe's lines for one library source, named as the probe includes it."""
    return f'{PROBE_LOOSENING}\n#include "{source}"\n'


TREE = {
    ROOT_LICENCE: LICENCE_TEXT,
    SOLVER_LICENCE: LICENCE_TEXT,
    ".gitignore": "build/\n",
    "CMakeLists.txt": "project(skeleton_solver_development)\n",
    SOLVER_CMAKE: ("add_library(skeleton_solver_core STATIC src/core.cpp)\n"
                   "add_library(skeleton_solver::core ALIAS skeleton_solver_core)\n"),
    CORE: CORE_TEXT,
    CORE_HEADER: "#pragma once\n\n#include <utility>\n",
    "solver/src/fp_guard.h": "// the guard\n",
    "solver/src/fp_guard_end.h": "// its end\n",
    VERSION_HEADER: VERSION_TEXT,
    SMOKE: '#include "core.cpp"\n',
    UNITY_PROBE: loosened_source("core.cpp"),
    CHANGELOG_PATH: CHANGELOG_TEXT,
    NOTICES: "No third-party code is included.\n",
    TESTS_CMAKE: "add_executable(skeleton_solver_tests main.cpp)\n",
    VENDOR_BUILD: "add_library(skeleton_solver_googletest STATIC googletest/src/vendored.cc)\n",
    f"{VENDORED}LICENSE": "A framework licence.\n",
    f"{VENDORED}include/vendored.h": "#pragma once\n",
    VENDORED_SOURCE: '#include "vendored.h"\nint vendored();\n',
}


# -- the changes -------------------------------------------------------------------------------------------------------


def text_at(root: Path, path: str) -> str:
    return (root / path).read_bytes().decode()


def created(path: str, text: str) -> Edit:
    def edit(root: Path) -> None:
        lint_proof.write(root, path, text)

    return edit


def deleted(path: str) -> Edit:
    def edit(root: Path) -> None:
        (root / path).unlink()

    return edit


def replaced(path: str, old: str, new: str) -> Edit:
    def edit(root: Path) -> None:
        text = text_at(root, path)
        if old not in text:
            raise ValueError(f"the plant's text {old!r} is not in {path}")
        lint_proof.write(root, path, text.replace(old, new, 1))

    return edit


def appended(path: str, text: str) -> Edit:
    def edit(root: Path) -> None:
        lint_proof.write(root, path, text_at(root, path) + text)

    return edit


def renamed(path: str, to: str) -> Edit:
    def edit(root: Path) -> None:
        lint_proof.write(root, to, text_at(root, path))
        (root / path).unlink()

    return edit


def with_crlf(path: str) -> Edit:
    def edit(root: Path) -> None:
        (root / path).write_bytes((root / path).read_bytes().replace(b"\n", b"\r\n"))

    return edit


def firing(name: str, check: str, *edits: Edit) -> Plant:
    return Plant(name, edits, frozenset({check}))


def silent(name: str, *edits: Edit) -> Plant:
    return Plant(name, edits, frozenset())


def sub_source() -> tuple[Edit, ...]:
    """A second library source with the basename of the first, beside guards of its own."""
    return (replaced(SOLVER_CMAKE, "src/core.cpp", "src/core.cpp src/sub/core.cpp"),
            created("solver/src/sub/core.cpp", GUARDED_TEXT),
            created("solver/src/sub/fp_guard.h", "// the guard\n"),
            created("solver/src/sub/fp_guard_end.h", "// its end\n"),
            appended(UNITY_PROBE, loosened_source("sub/core.cpp")))


def version_of(string: str, minor: str, patch: str) -> tuple[Edit, ...]:
    return (replaced(VERSION_HEADER, '"1.2.3-dev"', f'"{string}"'), replaced(VERSION_HEADER, "version_minor = 2",
                                                                              f"version_minor = {minor}"),
            replaced(VERSION_HEADER, "version_patch = 3", f"version_patch = {patch}"))


PLANTS = (
    firing("the guard is not the first directive", GUARD_FIRST_CHECK, replaced(CORE, f"{GUARD_INCLUDE}\n", "")),
    firing("the guard is in a branch that is never taken", GUARD_FIRST_CHECK,
           replaced(CORE, GUARD_INCLUDE, f"#if 0\n{GUARD_INCLUDE}#endif\n")),
    firing("the end is not the last directive", GUARD_LAST_CHECK, replaced(CORE, f"\n{GUARD_END_INCLUDE}", "")),
    firing("the end is the line of a macro's body", GUARD_LAST_CHECK,
           replaced(CORE, GUARD_END_INCLUDE, f"#define END \\\n{GUARD_END_INCLUDE}")),
    firing("a source is not in the list", SOURCE_LIST_CHECK, created("solver/src/extra.cpp", GUARDED_TEXT),
           appended(SMOKE, '#include "extra.cpp"\n'),
           appended(UNITY_PROBE, loosened_source("extra.cpp"))),
    firing("the list names a file that is not there", SOURCE_LIST_CHECK,
           replaced(SOLVER_CMAKE, "src/core.cpp", "src/core.cpp src/gone.cpp")),
    firing("the list is a variable", SOURCE_LIST_CHECK, replaced(SOLVER_CMAKE, "src/core.cpp", "${SOURCES}")),
    firing("the smoke leaves a source out", SMOKE_INCLUDES_CHECK, created(SMOKE, "#include <string_view>\n")),
    firing("the smoke includes one of two sources of a name", SMOKE_INCLUDES_CHECK, *sub_source()),
    firing("the smoke is deleted", SMOKE_INCLUDES_CHECK, deleted(SMOKE)),
    firing("the smoke is renamed", SMOKE_INCLUDES_CHECK, renamed(SMOKE, "tests/smoke/smoke.cpp")),
    firing("the probe leaves a source out", UNITY_PROBE_CHECK, created(UNITY_PROBE, f"{PROBE_LOOSENING}\n")),
    firing("the probe is deleted", UNITY_PROBE_CHECK, deleted(UNITY_PROBE)),
    firing("a source of the probe has no pragma before it", UNITY_PROBE_CHECK,
           replaced(UNITY_PROBE, f"{PROBE_LOOSENING}\n", "")),
    firing("the probe's pragma is a comment", UNITY_PROBE_CHECK,
           replaced(UNITY_PROBE, PROBE_LOOSENING, f"// {PROBE_LOOSENING}")),
    firing("the probe's pragma loosens something else", UNITY_PROBE_CHECK,
           replaced(UNITY_PROBE, "fp-contract=fast", "O0")),
    firing("a merge leaves two of the probe's sources under one pragma", UNITY_PROBE_CHECK,
           created("solver/src/extra.cpp", GUARDED_TEXT), appended(SMOKE, '#include "extra.cpp"\n'),
           appended(UNITY_PROBE, '#include "extra.cpp"\n'),
           replaced(SOLVER_CMAKE, "src/core.cpp", "src/core.cpp src/extra.cpp")),
    firing("an angle include has a dot", ANGLE_INCLUDE_CHECK, replaced(CORE_HEADER, "<utility>", "<utility.h>")),
    firing("an angle include has a slash", ANGLE_INCLUDE_CHECK, replaced(CORE, "<limits>", "<sys/limits>")),
    firing("a quoted include resolves outside solver/", QUOTED_INCLUDE_CHECK, created("tests/outside.h", "x\n"),
           replaced(CORE, '"core.h"', '"../../tests/outside.h"')),
    firing("a quoted include resolves to nothing", QUOTED_INCLUDE_CHECK, replaced(CORE, '"core.h"', '"nowhere.h"')),
    firing("an include names a macro", INCLUDE_FORM_CHECK, replaced(CORE, "#include <limits>", "#include HEADER")),
    firing("an include is include_next", INCLUDE_FORM_CHECK,
           replaced(CORE, "#include <limits>", "#include_next <limits>")),
    firing("an include is an import", INCLUDE_FORM_CHECK, replaced(CORE, '#include "core.h"', '#import "core.h"')),
    firing("solver/ names the framework", FORBIDDEN_NAME_CHECK,
           replaced(NOTICES, "No third-party", "GoogleTest and no third-party")),
    firing("solver/ names the framework over a line break", FORBIDDEN_NAME_CHECK,
           replaced(NOTICES, "No third-party", "Google\nMock and no third-party")),
    firing("solver/ names a tool", FORBIDDEN_NAME_CHECK,
           replaced(NOTICES, "No third-party", "clang-tidy and no third-party")),
    firing("solver/ names the demo", FORBIDDEN_NAME_CHECK, replaced(NOTICES, "No third-party", "demo/ and no")),
    firing("solver/ names a demo target", FORBIDDEN_NAME_CHECK,
           appended(SOLVER_CMAKE, "target_link_libraries(skeleton_solver_core PRIVATE skeleton_solver_demo_drawing)\n")),
    firing("solver/ names the demo's command", FORBIDDEN_NAME_CHECK,
           replaced(NOTICES, "No third-party", "skeleton_svg and no third-party")),
    firing("solver/ names the reader", FORBIDDEN_NAME_CHECK,
           replaced(NOTICES, "No third-party", "tools/oracle_reader and no third-party")),
    firing("solver/ includes a header of the reader's namespace", FORBIDDEN_NAME_CHECK,
           replaced(NOTICES, "No third-party", "skeleton_solver_oracle and no third-party")),
    firing("solver/ names the viewer's library", FORBIDDEN_NAME_CHECK,
           replaced(NOTICES, "No third-party", "Dear ImGui and no third-party")),
    firing("a vendored file changes", VENDORED_DIGEST_CHECK, replaced(VENDORED_SOURCE, "int vendored", "int changed")),
    firing("a vendored file goes missing", VENDORED_DIGEST_CHECK, deleted(VENDORED_SOURCE)),
    firing("a vendored file is added", VENDORED_DIGEST_CHECK, created(f"{VENDORED}src/added.cc", "int added();\n")),
    firing("a vendored file is renamed", VENDORED_DIGEST_CHECK, renamed(VENDORED_SOURCE, f"{VENDORED}src/moved.cc")),
    firing("a vendored file takes CRLF line endings", VENDORED_DIGEST_CHECK, with_crlf(VENDORED_SOURCE)),
    firing("the vendored build file changes", VENDORED_DIGEST_CHECK, replaced(VENDOR_BUILD, "STATIC", "SHARED")),
    firing("a vendored file is git-ignored", VENDORED_DIGEST_CHECK, created(".gitignore", "build/\n*.log\n"),
           created(f"{VENDORED}src/hidden.log", "hidden\n")),
    firing("a target is not in snake case", TARGET_NAME_CHECK,
           replaced(TESTS_CMAKE, "add_executable(skeleton_solver_tests", "add_executable(SkeletonSolverTests")),
    firing("a target is made by a command in capitals", TARGET_NAME_CHECK,
           replaced(TESTS_CMAKE, "add_executable(skeleton_solver_tests", "ADD_EXECUTABLE(SkeletonSolverTests")),
    firing("an alias is not in snake case", TARGET_NAME_CHECK,
           replaced(SOLVER_CMAKE, "skeleton_solver::core", "skeleton_solver::Core")),
    firing("a target is named by a variable", TARGET_NAME_CHECK,
           replaced(TESTS_CMAKE, "add_executable(skeleton_solver_tests", "add_executable(${name}")),
    firing("a .cmake file makes a target that is not in snake case", TARGET_NAME_CHECK,
           created("cmake/tools.cmake", "add_custom_target(BadName)\n")),
    firing("the licences differ", LICENCE_CHECK, replaced(SOLVER_LICENCE, "Permission", "Permissions")),
    firing("the root licence is missing", LICENCE_CHECK, deleted(ROOT_LICENCE)),
    firing("the solver's licence is missing", LICENCE_CHECK, deleted(SOLVER_LICENCE)),
    firing("the changelog is behind the version", CHANGELOG_CHECK, *version_of("1.3.0-dev", "3", "0")),
    firing("the newest entry lacks a section", CHANGELOG_CHECK, replaced(CHANGELOG_PATH, "### Upgrade steps",
                                                                         "### Upgrades")),
    firing("the changelog has no entry", CHANGELOG_CHECK, replaced(CHANGELOG_PATH, "## 1.2.3-dev", "")),
    firing("the changelog is missing", CHANGELOG_CHECK, deleted(CHANGELOG_PATH)),
    firing("the numbers differ from the string", VERSION_CHECK, *version_of("1.2.3-dev", "2", "4")),
    firing("the version is declared twice", VERSION_CHECK,
           replaced(VERSION_HEADER, "#pragma once", "#pragma once\n#if 0\nint version_major = 9;\n#endif")),
    firing("the version header is missing", VERSION_CHECK, deleted(VERSION_HEADER)),
    silent("the tree as made"),
    silent("the smoke includes each source by a path beside it",
           created(SMOKE, '#include "../../solver/src/core.cpp"\n')),
    silent("the smoke includes each source through the include directory",
           appended(SMOKE, '#include "sub/core.cpp"\n'), *sub_source()),
    silent("the probe includes a source by a path beside it",
           created(UNITY_PROBE, loosened_source("../../solver/src/core.cpp"))),
    silent("a heading says the entry is breaking", replaced(CHANGELOG_PATH, "## 1.2.3-dev", "## 1.2.3-dev (breaking)")),
    silent("a heading in a code fence is no entry",
           replaced(CHANGELOG_PATH, "## 1.2.3-dev", "```\n## 9.9.9\n```\n\n## 1.2.3-dev")),
    silent("the version in a comment is no declaration", appended(VERSION_HEADER, '// version_string = "9"\n')),
    silent("words that only hold the demo's letters",
           appended(NOTICES, "demonstrates a demolition; causality_oracle\n")),
    silent("a suppression is lint's to refuse", appended(NOTICES, "NOLINT\n")),
    silent("a command in capitals, a quoted name and a path with a dot",
           replaced(SOLVER_CMAKE, "add_library(skeleton_solver_core STATIC src/core.cpp)",
                    'ADD_LIBRARY("skeleton_solver_core" STATIC "./src/core.cpp")')),
    silent("sources are added to a target",
           replaced(SOLVER_CMAKE, "STATIC src/core.cpp)",
                    "STATIC)\ntarget_sources(skeleton_solver_core PRIVATE src/core.cpp)")),
    silent("a bracket comment holds a target that is not in snake case",
           appended(TESTS_CMAKE, "#[[ add_executable(BadName x.cpp) ]]\n# add_executable(AlsoBad)\n")),
)


# -- the proof ---------------------------------------------------------------------------------------------------------


def findings_after(edits: Sequence[Edit]) -> list[Finding]:
    """What the source checks say of the made tree after the changes, held to the digest of the tree as made."""
    with tempfile.TemporaryDirectory() as folder:
        root = Path(folder)
        for path, text in TREE.items():
            lint_proof.write(root, path, text)
        programs.git(root, "init", "-q")
        recorded = digest_of(root, listed_files(root))
        for edit in edits:
            edit(root)
        return gate_checks.source_findings(root, recorded)


def prove_plant(plant: Plant) -> list[str]:
    fired = {finding.check for finding in findings_after(plant.edits)}
    if fired == plant.fires:
        return []
    return [f"{plant.name}: fired {sorted(fired)}, wanted {sorted(plant.fires)}"]
