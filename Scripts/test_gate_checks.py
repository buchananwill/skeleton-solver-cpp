"""Tests for foundation decision 34's source checks. `python Scripts/dev.py tooling` runs them.

The plants are `gate_plants`'; what is here is each reading on its own, and the hostile texts that must not stall one.
"""

from __future__ import annotations

import unittest
from collections.abc import Callable, Sequence

import gate_check_cmake
import gate_check_digest
import gate_check_version
import gate_checks
import gate_plants
import lint
import test_support
from lint_files import SMOKE, UNITY_PROBE, VENDORED, Finding
from lint_waivers import Waiver

LISTED = ("solver/src/a.cpp", "solver/src/a.h", "solver/src/fp_guard.h", "solver/src/fp_guard_end.h")
GUARDED = '#include "fp_guard.h"\n\n#include <limits>\n\nint a();\n\n#include "fp_guard_end.h"\n'
SOLVER_CMAKE_LISTED = (*LISTED, gate_check_cmake.SOLVER_CMAKE)
HUGE = 100_000


def solver_findings(text: str, relative: str = "solver/src/a.cpp") -> list[Finding]:
    return gate_checks.solver_text_findings(LISTED, relative, text)


def checks_of(findings: list[Finding]) -> list[str]:
    return [each.check for each in findings]


class PlantsTest(unittest.TestCase):
    def test_each_plant_fires_its_checks_and_no_other(self):
        for index, plant in enumerate(gate_plants.PLANTS):
            with self.subTest(index=index, plant=plant.name):
                self.assertEqual(gate_plants.prove_plant(plant), [])

    def test_a_plant_that_fires_the_wrong_check_is_reported(self):
        wrong = gate_plants.Plant("a guard that stays", (), frozenset({gate_checks.GUARD_FIRST_CHECK}))
        self.assertEqual(len(gate_plants.prove_plant(wrong)), 1)

    def test_a_finding_names_the_file_and_the_line(self):
        found = gate_plants.findings_after([gate_plants.replaced(gate_plants.CORE_HEADER, "<utility>", "<utility.h>")])
        self.assertEqual([(each.path, each.line, each.check) for each in found],
                         [(gate_plants.CORE_HEADER, 3, gate_checks.ANGLE_INCLUDE_CHECK)])


class SolverTextTest(unittest.TestCase):
    def test_a_conforming_source_is_silent(self):
        self.assertEqual(solver_findings(GUARDED), [])

    def test_a_source_with_no_directive_fails_both_ends(self):
        self.assertEqual(checks_of(solver_findings("int f();\n")),
                         [gate_checks.GUARD_FIRST_CHECK, gate_checks.GUARD_LAST_CHECK])

    def test_the_guard_inside_a_comment_does_not_count(self):
        self.assertEqual(checks_of(solver_findings("// " + GUARDED)), [gate_checks.GUARD_FIRST_CHECK])

    def test_an_include_of_a_form_that_cannot_be_read_is_a_finding_whatever_its_keyword(self):
        for directive in ("#include MACRO", "#include_next <limits>", "#import <limits>", "# include HEADER"):
            with self.subTest(directive=directive):
                found = solver_findings(GUARDED.replace("#include <limits>", directive))
                self.assertEqual(checks_of(found), [gate_checks.INCLUDE_FORM_CHECK])
                self.assertEqual(found[0].line, 3)

    def test_the_guard_may_be_spelt_with_blanks_or_the_digraph(self):
        self.assertEqual(solver_findings(GUARDED.replace("#include", "# include", 1).replace("#include", "%:include")),
                         [])

    def test_a_suppression_is_lints_to_report_and_not_this_check(self):
        self.assertEqual(solver_findings(GUARDED + "// NOLINT\n"), [])

    def test_each_forbidden_name_is_found_in_any_spelling_and_line(self):
        names = {
            "the framework or a tool": ("gtest", "GTEST", "gmock", "GoogleTest", "google test", "Google  Test",
                                        "Google\nTest", "google_mock", "clang-tidy", "clang tidy", "ClangFormat"),
            "the demo or the reader": ("demo", "Demo/source", "skeleton_solver_demo_source", "oracle_reader",
                                       "Oracle Reader", "skeleton_solver_oracle_reader",
                                       "skeleton_solver_oracle::read_case", "skeleton_svg"),
            "SDL, Dear ImGui or the viewer": ("SDL", "sdl3-static", "SDL_Init", "imgui", "Dear ImGui",
                                              "ImGui_ImplSDL3", "viewer", "Viewer", "skeleton_viewer",
                                              "skeleton_solver_demo_viewer", "SKELETON_SOLVER_VIEWER"),
        }
        for layer, spellings in names.items():
            for name in spellings:
                with self.subTest(layer=layer, name=name):
                    found = solver_findings(f"// a\n// {name}\n", "solver/notes.md")
                    self.assertEqual({(each.check, each.line) for each in found},
                                     {(gate_checks.FORBIDDEN_NAME_CHECK, 2)})

    def test_text_that_only_resembles_a_name_is_silent(self):
        self.assertEqual(solver_findings("goo gle test\nclangs\nformats\nbest\ndemonstrate\nmodemo\ncausality_oracle\n"
                                         "sdls\nmsdl\nviewers\nreviewer\npreviewer\nsd l\nim gui\n",
                                         "solver/notes.md"), [])


class SmokeTest(unittest.TestCase):
    def test_a_tree_without_the_smoke_is_a_finding_even_with_no_library_source(self):
        for listed in (LISTED, ()):
            with self.subTest(listed=listed):
                found = gate_checks.smoke_findings(test_support.REPOSITORY, listed)
                self.assertEqual([(each.path, each.check) for each in found],
                                 [(SMOKE, gate_checks.SMOKE_INCLUDES_CHECK)])
                self.assertIn("is missing", found[0].message)


class UnityProbeTest(test_support.ScratchDirectory):
    SOURCES = ("solver/src/a.cpp", "solver/src/b.cpp")
    LOOSENING = gate_checks.PROBE_LOOSENING

    def messages(self, text: str) -> list[str]:
        self.write(UNITY_PROBE, text)
        found = gate_checks.unity_probe_findings(self.root, (*self.SOURCES, UNITY_PROBE))
        self.assertEqual({each.check for each in found} - {gate_checks.UNITY_PROBE_CHECK}, set())
        return [each.message for each in found]

    def test_every_source_after_its_pragma_is_silent(self):
        self.assertEqual(self.messages(f'{self.LOOSENING}\n#include "a.cpp"\n{self.LOOSENING}\n#include "b.cpp"\n'), [])

    def test_a_source_left_out_is_named(self):
        self.assertEqual(self.messages(f'{self.LOOSENING}\n#include "a.cpp"\n'),
                         ["does not include solver/src/b.cpp"])

    def test_a_source_that_a_merge_left_without_its_pragma_is_named_and_the_one_before_it_is_not(self):
        found = self.messages(f'{self.LOOSENING}\n#include "a.cpp"\n#include "b.cpp"\n')
        self.assertEqual(len(found), 1)
        self.assertIn("includes solver/src/b.cpp", found[0])

    def test_a_source_left_out_and_a_source_without_its_pragma_are_named_together_and_once_each(self):
        self.assertEqual(self.messages('#include "a.cpp"\n'),
                         ["does not include solver/src/b.cpp",
                          f"includes solver/src/a.cpp with no {self.LOOSENING} straight before"])

    def test_a_pragma_that_a_comment_holds_or_a_line_between_separates_does_not_count(self):
        for before in (f"// {self.LOOSENING}\n", f"{self.LOOSENING}\n#include <cmath>\n"):
            with self.subTest(before=before):
                found = self.messages(f'{before}#include "a.cpp"\n{self.LOOSENING}\n#include "b.cpp"\n')
                self.assertEqual(len(found), 1)
                self.assertIn("includes solver/src/a.cpp", found[0])

    def test_a_tree_without_the_probe_is_a_finding_even_with_no_library_source(self):
        for listed in (self.SOURCES, ()):
            with self.subTest(listed=listed):
                found = gate_checks.unity_probe_findings(self.root, listed)
                self.assertEqual([(each.path, each.check) for each in found],
                                 [(UNITY_PROBE, gate_checks.UNITY_PROBE_CHECK)])
                self.assertIn("is missing", found[0].message)


class CmakeReadingTest(unittest.TestCase):
    def commands(self, text: str) -> list[tuple[str, list[str]]]:
        return [(each.name, [argument.text for argument in each.arguments])
                for each in gate_check_cmake.cmake_commands(text)]

    def test_commands_are_read_in_any_case_with_their_arguments_and_lines(self):
        found = gate_check_cmake.cmake_commands("Add_Library(a STATIC\n  b.cpp)\n")
        self.assertEqual([(each.name, each.line, [(argument.text, argument.line) for argument in each.arguments])
                          for each in found], [("add_library", 1, [("a", 1), ("STATIC", 1), ("b.cpp", 2)])])

    def test_comments_are_dropped_and_quoted_arguments_are_one_whole_argument(self):
        text = ('# add_library(a)\n#[[ add_library(b) ]] add_library(c "d e#f" # g\n   h;i)\n#[==[ x ]] y ]==]\n'
                'add_library (j [=[k l]=])\n')
        self.assertEqual(self.commands(text),
                         [("add_library", ["c", "d e#f", "h", "i"]), ("add_library", ["j", "k l"])])

    def test_a_nested_parenthesis_does_not_end_a_command(self):
        self.assertEqual(self.commands("if((a) AND b)\nset(x)\n"), [("if", ["a", "AND", "b"]), ("set", ["x"])])

    def test_what_is_not_known_here_is_marked_unreadable(self):
        found = gate_check_cmake.cmake_commands('f(${a} $<b> "c${d}" "e\\"f" @g@ plain)')[0].arguments
        self.assertEqual([each.readable for each in found], [False, False, False, False, False, True])

    def test_an_unclosed_command_is_dropped(self):
        self.assertEqual(self.commands("a(b)\nc(d"), [("a", ["b"])])

    def test_a_target_name_it_cannot_read_is_a_finding_that_says_so(self):
        found = gate_check_cmake.target_name_findings(
            "CMakeLists.txt",
            gate_check_cmake.cmake_commands('add_library(${n} STATIC)\nadd_executable("Bad_Name" x)\n'))
        self.assertEqual([(each.line, each.check) for each in found], [(1, gate_check_cmake.TARGET_NAME_CHECK),
                                                                       (2, gate_check_cmake.TARGET_NAME_CHECK)])
        self.assertIn("cannot be read", found[0].message)
        self.assertIn("not in snake case", found[1].message)

    def test_a_list_it_cannot_read_is_a_finding_that_says_so_and_no_other(self):
        commands = gate_check_cmake.cmake_commands("add_library(a STATIC src/a.cpp ${more})\n")
        found = gate_check_cmake.source_list_findings(SOLVER_CMAKE_LISTED, commands)
        self.assertEqual([(each.check, each.line) for each in found], [(gate_check_cmake.SOURCE_LIST_CHECK, 1)])
        self.assertIn("cannot be read", found[0].message)

    def test_a_source_listed_by_target_sources_in_another_spelling_counts(self):
        text = 'add_library(a STATIC)\ntarget_sources(a PRIVATE "./src/a.cpp")\n'
        found = gate_check_cmake.source_list_findings(SOLVER_CMAKE_LISTED, gate_check_cmake.cmake_commands(text))
        self.assertEqual(found, [])

    def test_a_commented_out_source_is_not_listed(self):
        found = gate_check_cmake.source_list_findings(
            SOLVER_CMAKE_LISTED, gate_check_cmake.cmake_commands("add_library(a STATIC #[[ src/a.cpp ]])\n"))
        self.assertEqual([each.path for each in found], ["solver/src/a.cpp"])


class VersionAndChangelogTest(unittest.TestCase):
    def test_a_header_declares_one_version_that_its_string_begins_with(self):
        header = gate_plants.VERSION_TEXT
        self.assertEqual(gate_check_version.declared_version(header), ("1.2.3-dev", []))
        self.assertEqual(gate_check_version.declared_version(header.replace("-dev", "")), ("1.2.3", []))
        self.assertEqual(gate_check_version.declared_version(header.replace('"1.2.3-dev"', '"1.2.34-dev"'))[0], "")

    def test_a_declaration_in_a_comment_does_not_count_and_one_in_a_branch_makes_two(self):
        header = gate_plants.VERSION_TEXT
        comments = '/* version_major = 7; */ // version_string = "7"\n'
        self.assertEqual(gate_check_version.declared_version(comments + header)[0], "1.2.3-dev")
        self.assertEqual(gate_check_version.declared_version("#if 0\n" + header + "#endif\n" + header)[0], "")

    def test_the_heading_names_the_version_alone_or_with_the_breaking_marker(self):
        cases = (("1.2.3-dev", True), ("1.2.3-dev (breaking)", True), ("1.2.3-dev BREAKING", True),
                 ("1.2.3-dev (new)", False), ("1.2.3-dev-breaking", False), ("1.2.30-dev", False), ("1.2", False))
        for heading, expected in cases:
            with self.subTest(heading=heading):
                self.assertEqual(gate_check_version.names_version(heading, "1.2.3-dev"), expected)

    def test_a_fenced_heading_is_no_heading(self):
        text = "## a\n```\n## b\n```\n## c\n~~~\n### d\n~~~\n### e\n"
        self.assertEqual([each.name for each in gate_check_version.headings_of(text)], ["a", "c", "e"])

    def test_each_failure_of_the_changelog_is_named_apart(self):
        entry = gate_plants.CHANGELOG_TEXT
        cases = ((entry.replace("## 1.2.3-dev", ""), "holds no version entry"),
                 (entry.replace("1.2.3", "1.2.4"), "newest heading is 1.2.4-dev"),
                 (entry.replace("### Output changes", "### Output"), "has sections"))
        for text, message in cases:
            with self.subTest(message=message):
                found = gate_check_version.changelog_text_findings(text, "1.2.3-dev")
                self.assertEqual(len(found), 1)
                self.assertIn(message, found[0].message)


class DigestTest(test_support.ScratchDirectory):
    def digest_of(self, files: dict[str, bytes]) -> str:
        for name, data in files.items():
            (self.root / name).parent.mkdir(parents=True, exist_ok=True)
            (self.root / name).write_bytes(data)
        return gate_check_digest.digest_of(self.root, sorted(files))

    def test_two_trees_that_run_together_in_a_plain_join_hash_apart(self):
        a = f"{VENDORED}a"
        b = f"{VENDORED}b"
        one = self.digest_of({a: b"x\0b\0y"})
        (self.root / a).unlink()
        two = self.digest_of({a: b"x", b: b"y"})
        self.assertNotEqual(one, two)

    def test_the_vendored_build_file_is_in_the_digest_and_other_files_are_not(self):
        files = {f"{VENDORED}a": b"x", gate_check_digest.VENDOR_BUILD: b"y", "tests/CMakeLists.txt": b"z"}
        before = self.digest_of(files)
        (self.root / "tests/CMakeLists.txt").write_bytes(b"changed")
        self.assertEqual(gate_check_digest.digest_of(self.root, sorted(files)), before)
        (self.root / gate_check_digest.VENDOR_BUILD).write_bytes(b"changed")
        self.assertNotEqual(gate_check_digest.digest_of(self.root, sorted(files)), before)


class UnwaivableTest(test_support.ScratchDirectory):
    def test_a_waiver_cannot_reach_a_source_finding_and_is_itself_reported(self):
        finding = Finding("solver/a.md", 1, gate_checks.FORBIDDEN_NAME_CHECK, "names the framework")
        waived = lint.apply_waivers(self.root, [], [Waiver("solver/a.md", finding.check, "gtest", "a reason")])
        joined = lint.joined_with(lint.Report(waived, []), [finding])
        self.assertEqual([(each.check, each.path) for each in joined.findings],
                         [(lint.WAIVER_CHECK, "solver/a.md"), (finding.check, finding.path)])


class HostileTextTest(unittest.TestCase):
    """Each text is large and shaped to make a pattern or a line count run over the text again and again."""

    def assert_linear(self, probes_of: Callable[[int], Sequence[str]], read) -> None:
        test_support.assert_scanned_in_linear_time(self, probes_of, HUGE, read)

    def test_a_solver_source(self):
        def probes(size: int) -> list[str]:
            return ['#include "a.h"\n' * size, '#include <a>\n#define A \\\n' * size, 'R"(' * size, "/*" * size,
                    "// a\n" * size, '"" ' * size, "google" + " " * 2 * size, "google " * size, "gtest\n" * size,
                    "#" * 2 * size, "#include" + " " * 2 * size, "#include MACRO\n" * size,
                    "oracle" + " " * 2 * size, "demo" * size, "oracle " * size]

        self.assert_linear(probes, lambda text: solver_findings(text))

    def test_cmake(self):
        def probes(size: int) -> list[str]:
            return ["#[[" * size, "[[" * size, "#[=" * size, '"' * size, '"\\' * size, "a(" * size,
                    "add_library(a " * size, "a;" * size, "(" * 2 * size,
                    "add_library(b x.cpp)\n" * size, "\\" * 2 * size]

        self.assert_linear(probes, lambda text: gate_check_cmake.cmake_commands(text))

    def test_the_cmake_checks_over_what_the_reading_returns(self):
        def probes(size: int) -> list[str]:
            return ["add_library(Bad x.cpp)\n" * size]

        self.assert_linear(probes, lambda read: gate_check_cmake.target_name_findings(
            "CMakeLists.txt", gate_check_cmake.cmake_commands(read)))
        self.assert_linear(probes, lambda read: gate_check_cmake.source_list_findings(
            SOLVER_CMAKE_LISTED, gate_check_cmake.cmake_commands(read)))

    def test_a_version_header_and_a_changelog(self):
        def header(size: int) -> list[str]:
            return ["version_major = 1;\n" * size, "version_string" + " " * 2 * size, "version_string = " * size,
                    "/*" * size]

        def changelog(size: int) -> list[str]:
            return ["## a\n" * size, "```\n" * size, "#" * 2 * size + " ", "### a\n## b\n" * size, " " * 2 * size]

        self.assert_linear(header, gate_check_version.declared_version)
        self.assert_linear(changelog, lambda text: gate_check_version.changelog_text_findings(text, "1.2.3"))


if __name__ == "__main__":
    unittest.main()
