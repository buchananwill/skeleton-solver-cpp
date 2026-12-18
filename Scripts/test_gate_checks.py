"""Tests for foundation decision 34's source checks, each planted alone in a scratch copy of the tree's real inputs.

`python Scripts/dev.py tooling` runs them.
"""

from __future__ import annotations

import unittest
from pathlib import Path
from typing import NamedTuple

import gate_checks
import lint_proof
import test_support
from lint_files import VENDORED

GUARD_INCLUDE = '#include "fp_guard.h"\n'
GUARD_END_INCLUDE = '#include "fp_guard_end.h"\n'
LIBRARY_SOURCE = "solver/src/fp_environment.cpp"
GOOGLETEST_SOURCE = f"{VENDORED}src/gtest.cc"


class Edit(NamedTuple):
    path: str
    old: str | None  # the text to replace, which must be there; None creates the file
    new: str | None  # None deletes the file


class Plant(NamedTuple):
    name: str
    edits: tuple[Edit, ...]
    fires: str  # the one check that must say so


def created(path: str, text: str) -> Edit:
    return Edit(path, None, text)


def deleted(path: str) -> Edit:
    return Edit(path, None, None)


GUARDED_SOURCE = f'{GUARD_INCLUDE}\nint extra();\n\n{GUARD_END_INCLUDE}'
SMOKE_WITH_NO_SOURCES = "#include <string_view>\n"

PLANTS = (
    Plant("the guard is not the first directive", (Edit(LIBRARY_SOURCE, GUARD_INCLUDE, ""),), gate_checks.GUARD_FIRST),
    Plant("the end is not the last directive", (Edit(LIBRARY_SOURCE, GUARD_END_INCLUDE, ""),), gate_checks.GUARD_LAST),
    Plant("a source is not in the list", (created("solver/src/extra.cpp", GUARDED_SOURCE),), gate_checks.SOURCE_LIST),
    Plant("the list names a file that is not there",
          (Edit("solver/CMakeLists.txt", "src/fp_environment.cpp", "src/fp_environment.cpp src/gone.cpp"),),
          gate_checks.SOURCE_LIST),
    Plant("the smoke leaves a source out", (created(gate_checks.SMOKE, SMOKE_WITH_NO_SOURCES),),
          gate_checks.SMOKE_INCLUDES),
    Plant("an angle include has a dot", (Edit("solver/include/skeleton_solver/strong_value.h", "<utility>",
                                              "<utility.h>"),), gate_checks.ANGLE_INCLUDE),
    Plant("an angle include has a slash", (Edit(LIBRARY_SOURCE, "<limits>", "<sys/limits>"),),
          gate_checks.ANGLE_INCLUDE),
    Plant("a quoted include resolves outside solver/",
          (created("tests/outside.h", "#pragma once\n"), Edit(LIBRARY_SOURCE, '"fp_environment.h"',
                                                              '"../../tests/outside.h"')),
          gate_checks.QUOTED_INCLUDE),
    Plant("a quoted include resolves to nothing", (Edit(LIBRARY_SOURCE, '"fp_environment.h"', '"nowhere.h"'),),
          gate_checks.QUOTED_INCLUDE),
    Plant("solver/ names the framework", (Edit("solver/THIRD_PARTY_NOTICES.md", "No third-party",
                                               "GoogleTest and no third-party"),), gate_checks.FORBIDDEN_NAME),
    Plant("solver/ names a tool", (Edit("solver/THIRD_PARTY_NOTICES.md", "No third-party",
                                        "clang-tidy and no third-party"),), gate_checks.FORBIDDEN_NAME),
    Plant("solver/ holds a suppression", (Edit("solver/include/skeleton_solver/version.h", "#pragma once",
                                               "#pragma once // NOLINT"),), gate_checks.FORBIDDEN_NAME),
    Plant("a vendored file changes", (Edit(GOOGLETEST_SOURCE, "#include", "// edited\n#include"),),
          gate_checks.VENDORED_DIGEST),
    Plant("a vendored file goes missing", (deleted(GOOGLETEST_SOURCE),), gate_checks.VENDORED_DIGEST),
    Plant("a target is not in snake case", (Edit("tests/CMakeLists.txt", "add_executable(skeleton_solver_tests",
                                                 "add_executable(SkeletonSolverTests"),), gate_checks.TARGET_NAME),
    Plant("an alias is not in snake case", (Edit("solver/CMakeLists.txt", "skeleton_solver::core",
                                                 "skeleton_solver::Core"),), gate_checks.TARGET_NAME),
    Plant("the licences differ", (Edit("solver/LICENSE", "Permission", "Permissions"),), gate_checks.LICENCE),
    Plant("the changelog is behind the version", (Edit("solver/include/skeleton_solver/version.h", '"0.1.0-dev"',
                                                       '"0.2.0-dev"'),), gate_checks.CHANGELOG),
    Plant("the newest entry lacks a section", (Edit("solver/CHANGELOG.md", "### Upgrade steps", "### Upgrades"),),
          gate_checks.CHANGELOG),
)


def check_names(root: Path) -> set[str]:
    return {finding.check for finding in gate_checks.source_findings(root)}


class SourceChecksTest(test_support.ScratchDirectory):
    def seeded(self, name: str) -> Path:
        root = self.root / name
        test_support.seed_repository(root)
        test_support.seed_source_inputs(root)
        return root

    def apply(self, root: Path, edit: Edit) -> None:
        path = root / edit.path
        if edit.new is None:
            path.unlink()
        elif edit.old is None:
            lint_proof.write(root, edit.path, edit.new)
        else:
            text = path.read_text(encoding="utf-8")
            self.assertIn(edit.old, text, f"the plant's text is not in {edit.path}")
            path.write_text(text.replace(edit.old, edit.new, 1), encoding="utf-8", newline="\n")

    def test_the_tree_as_it_stands_is_silent(self):
        self.assertEqual(gate_checks.source_findings(self.seeded("real")), [])

    def test_each_plant_fires_its_check_and_no_other(self):
        for plant in PLANTS:
            with self.subTest(plant=plant.name):
                root = self.seeded(plant.name.replace(" ", "_"))
                for edit in plant.edits:
                    self.apply(root, edit)
                self.assertEqual(check_names(root), {plant.fires})

    def test_a_smoke_that_includes_every_source_is_silent(self):
        root = self.seeded("smoke")
        lint_proof.write(root, gate_checks.SMOKE, '#include "../../solver/src/fp_environment.cpp"\n')
        self.assertEqual(gate_checks.source_findings(root), [])

    def test_a_finding_names_the_file_and_the_line(self):
        root = self.seeded("line")
        self.apply(root, Edit("solver/include/skeleton_solver/strong_value.h", "<utility>", "<utility.h>"))
        found = gate_checks.source_findings(root)
        self.assertEqual([(each.path, each.line, each.check) for each in found],
                         [("solver/include/skeleton_solver/strong_value.h", 3, gate_checks.ANGLE_INCLUDE)])

    def test_a_source_with_no_directive_fails_both_ends(self):
        root = self.seeded("bare")
        lint_proof.write(root, LIBRARY_SOURCE, "int f();\n")
        found = {each.check for each in gate_checks.source_findings(root) if each.path == LIBRARY_SOURCE}
        self.assertEqual(found, {gate_checks.GUARD_FIRST, gate_checks.GUARD_LAST})

    def test_the_guard_inside_a_comment_does_not_count(self):
        root = self.seeded("comment")
        self.apply(root, Edit(LIBRARY_SOURCE, GUARD_INCLUDE, "// " + GUARD_INCLUDE))
        self.assertEqual(check_names(root), {gate_checks.GUARD_FIRST})


if __name__ == "__main__":
    unittest.main()
