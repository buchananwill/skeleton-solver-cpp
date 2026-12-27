"""Tests for how lint compiles a file. `python Scripts/dev.py tooling` runs them."""

from __future__ import annotations

import contextlib
import io
import re
import subprocess
import unittest
from pathlib import Path
from unittest import mock

import hosts
import lint
import lint_files
import lint_tidy
import programs
from lint_waivers import Waiver
from test_support import ScratchDirectory, resolved_toolchain, ScratchRepository, standard_targets
from programs import Refusal
from toolchains import REPOSITORY, Toolchain
from verdicts import Verdict

TARGETS = hosts.LINT.targets
TARGET = TARGETS[0]
OFF = '"exceptions_and_rtti": {"off": {"gnu_and_clang": [], "windows_definitions": []}}'
SOURCE = "solver/src/a.cpp"
LIST_END = "\nWarningsAsErrors"
CUSTOM_CHECK = """  - Name: demo
    Query: |
      {query}
    Diagnostic:
      - {{BindName: f, Message: found, Level: Warning}}
"""
FOUND_FUNCTION = 'match functionDecl(hasName("f")).bind("f")'
UNPARSABLE = 'match noSuchMatcher().bind("f")'
WRONG_TYPES = (
    ('{"warnings": {"gnu_and_clang": "-Wall", "clang": []}, ' + OFF + "}").encode(),
    ('{"warnings": {"gnu_and_clang": [1], "clang": []}, ' + OFF + "}").encode(),
    ('{"warnings": {"gnu_and_clang": [], "clang": {}}, ' + OFF + "}").encode(),
)


def setUpModule() -> None:
    global TOOLCHAIN
    TOOLCHAIN = resolved_toolchain()


class BranchTest(unittest.TestCase):
    def test_joins_a_continued_line_and_numbers_where_it_starts(self):
        self.assertEqual([(first, joined) for first, _, joined in lint_tidy.logical_lines("a \\\nb\nc \\")],
                         [(1, "a b"), (3, "c ")])

    def test_names_the_branches_that_hold_code_of_their_own(self):
        source = "\n".join([
            "#if A", "#error no", "#elif B \\", "    || C", "int b();", "#else", "#if D", "#define E 1", "#endif",
            "#include <x>", "#endif", "int outside();", ""])
        marked, branches = lint_tidy.mark_branches(source)
        self.assertEqual([branch.line for branch in branches], [3, 7])
        self.assertEqual(marked.split("\n")[4:6], ["    || C", "#pragma lint_branch 1"])


def holds_pair(flags: list[str], pair: list[str]) -> bool:
    """The two flags stand side by side, in this order."""
    return any(flags[index:index + 2] == pair for index in range(len(flags) - 1))


class CompileFlagsTest(ScratchRepository):
    def flags(self, relative: str) -> list[str]:
        return lint_tidy.compile_flags(self.root, relative, TARGET, lint_tidy.read_flags(self.root))

    def test_takes_the_clang_set_whole_with_exceptions_and_rtti_off(self):
        flags = self.flags("solver/src/a.cpp")
        warnings = [flag for flag in flags if flag.startswith("-W")]
        # The warning spec's roster: nineteen shared by GCC and clang, and clang's eleven.
        self.assertEqual(len(set(warnings)), 30)
        self.assertLessEqual({"-Wall", "-Wswitch-enum", "-Wshadow-all", "-Wexit-time-destructors"}, set(warnings))
        self.assertLessEqual({"-fno-exceptions", "-fno-rtti", "-D_HAS_EXCEPTIONS=0"}, set(flags))

    def test_only_a_file_outside_solver_sees_the_tests_and_the_framework(self):
        self.assertNotIn("-isystem", self.flags("solver/src/a.cpp"))
        self.assertIn("-isystem", self.flags("tests/a.cpp"))

    def test_a_file_outside_solver_sees_what_the_demo_and_the_tools_publish(self):
        self.write("demo/CMakeLists.txt", "target_include_directories(first PUBLIC one/include)\n"
                   "target_include_directories(second PRIVATE no)\n")
        self.write("tools/reader/CMakeLists.txt", "target_include_directories(third PUBLIC include)\n")
        self.write("demo/viewer/CMakeLists.txt", "target_include_directories(viewer PUBLIC .)\n")
        flags = self.flags("tests/a.cpp")
        self.assertIn(str(self.root / "demo" / "viewer" / "."), flags)
        self.assertIn(str(self.root / "demo" / "one" / "include"), flags)
        self.assertIn(str(self.root / "tools" / "reader" / "include"), flags)
        self.assertNotIn(str(self.root / "demo" / "no"), flags)
        self.assertNotIn(str(self.root / "demo" / "one" / "include"), self.flags("solver/src/a.cpp"))

    def test_only_a_window_file_sees_the_fetched_headers_as_system_headers_and_the_window_definitions(self):
        sdl, imgui = lint_tidy.window_source_roots(self.root)
        fetched = [["-isystem", str(sdl / "include")], ["-isystem", str(imgui)],
                   ["-isystem", str(imgui / "backends")]]
        for relative, sees in (("demo/viewer/a.cpp", True), ("tests/viewer_check/main.cpp", True),
                               ("demo/drawing/src/a.cpp", False), ("tests/a.cpp", False)):
            with self.subTest(relative=relative):
                flags = self.flags(relative)
                for pair in fetched:
                    self.assertEqual(holds_pair(flags, pair), sees, pair)
                for definition in ("-DIMGUI_DISABLE_OBSOLETE_FUNCTIONS", "-DIMGUI_DISABLE_DEFAULT_FONT_BITMAP"):
                    self.assertEqual(definition in flags, sees, definition)

    def test_a_test_file_and_a_window_file_alone_are_given_the_oracle_directory(self):
        oracle = f'-DSKELETON_SOLVER_ORACLE_DIRECTORY="{(self.root / "tests" / "oracle").as_posix()}"'
        for relative, sees in (("tests/a.cpp", True), ("demo/viewer/main.cpp", True),
                               ("tests/viewer_check/main.cpp", True), ("demo/drawing/src/a.cpp", False),
                               ("solver/src/a.cpp", False)):
            with self.subTest(relative=relative):
                self.assertEqual(oracle in self.flags(relative), sees)

    def test_a_test_file_alone_is_given_the_manifest_the_difference_register_and_the_refusal_inputs(self):
        manifest = (self.root / "tests" / "test_manifest.txt").as_posix()
        register = (self.root / "Notes" / "core" / "difference-register.md").as_posix()
        refusals = (self.root / "tests" / "package_bits" / "refusals").as_posix()
        definitions = (f'-DSKELETON_SOLVER_TEST_MANIFEST="{manifest}"',
                       f'-DSKELETON_SOLVER_DIFFERENCE_REGISTER="{register}"',
                       f'-DSKELETON_SOLVER_PACKAGE_REFUSALS="{refusals}"')
        for relative, sees in (("tests/a.cpp", True), ("tests/parity/main.cpp", True),
                               ("tests/package_bits/refusal_inputs.cpp", True),
                               ("demo/viewer/main.cpp", False), ("demo/drawing/src/a.cpp", False),
                               ("solver/src/a.cpp", False)):
            with self.subTest(relative=relative):
                flags = self.flags(relative)
                for definition in definitions:
                    self.assertEqual(definition in flags, sees, definition)

    def test_a_header_is_read_as_one_and_the_end_guard_after_the_guard(self):
        flags = self.flags(lint_files.GUARD_END)
        self.assertEqual(flags[-4:], ["-x", "c++-header", "-include", str(self.root / lint_files.GUARD)])

    def test_the_flags_come_from_the_tree_that_is_judged(self):
        path = self.root / lint_files.DEVELOPMENT_FLAGS
        path.write_bytes(path.read_bytes().replace(b'"-Wcomma"', b'"-Wextra-tokens"'))
        self.assertIn("-Wextra-tokens", self.flags("solver/src/a.cpp"))
        for broken in (b"{", b"{}", b'{"warnings": [], "exceptions_and_rtti": {}}', None, *WRONG_TYPES):
            if broken is None:
                path.unlink()
            else:
                path.write_bytes(broken)
            with self.subTest(broken=broken), self.assertRaisesRegex(Refusal, "development_flags.json"):
                self.flags("solver/src/a.cpp")


class ExitCodeTest(ScratchRepository):
    def analysed(self, code: int, output: bytes) -> list[str]:
        done = subprocess.CompletedProcess([], code, output, b"")
        toolchain = mock.Mock(spec=Toolchain, clang_tidy="clang-tidy", environment={})
        with mock.patch.object(programs, "run", return_value=done):
            found = lint_tidy.tidy_findings(lint_tidy.Job(toolchain, self.root, "solver/src/a.cpp", TARGETS))
            return [finding.check for finding in found]

    def test_a_run_that_ends_otherwise_than_with_success_or_diagnostics_did_not_finish(self):
        diagnostic = b"a.cpp:1:1: error: refused [google-runtime-int,-warnings-as-errors]\n"
        for code, output in ((0, diagnostic), (1, diagnostic)):
            with self.subTest(code=code):
                self.assertEqual(self.analysed(code, output), ["google-runtime-int"])
        self.assertEqual(self.analysed(0, b""), [])
        for code, output in ((1, b""), (3, diagnostic), (-11, diagnostic), (0xC0000005, diagnostic)):
            with self.subTest(code=code), self.assertRaisesRegex(Refusal, "clang-tidy failed"):
                self.analysed(code, output)

    def test_a_configuration_error_is_refused_wherever_its_name_stands_in_the_bracketed_list(self):
        for brackets in ("clang-tidy-config", "clang-tidy-config,-warnings-as-errors",
                         "-warnings-as-errors,clang-tidy-config", "a-check,clang-tidy-config,-warnings-as-errors"):
            with self.subTest(brackets=brackets), self.assertRaisesRegex(Refusal, "refused its configuration"):
                self.analysed(1, f"error: bad query [{brackets}]\n".encode())

    def test_a_check_that_only_contains_the_error_s_name_is_no_configuration_error(self):
        diagnostic = b"a.cpp:1:1: error: refused [my-clang-tidy-config-extra,-warnings-as-errors]\n"
        self.assertEqual(self.analysed(1, diagnostic), ["my-clang-tidy-config-extra"])


def with_custom_check(config: str, query: str) -> str:
    """The root configuration with one more custom check: its name at the end of the list, and the check at the end of
    the custom checks' section, which is the file's last."""
    assert LIST_END in config and "\nCustomChecks:\n" in config and config.endswith("\n")
    listed = config.replace(LIST_END, ",\n  custom-demo" + LIST_END)
    return listed + CUSTOM_CHECK.format(query=query)


def verification_problems(output: str, config: str) -> list[str]:
    """The lines of `--verify-config` that are not the unknown name of a custom check the configuration declares."""
    section = config.partition("CustomChecks:")[2]
    declared = {f"custom-{name}" for name in re.findall(r"^\s*- Name: (\S+)\s*$", section, re.MULTILINE)}
    tolerated = [f"unknown check '{name}' [-verify-config]" for name in declared]
    lines = [line.strip() for line in output.splitlines() if line.strip() not in ("", "No config errors detected.")]
    return [line for line in lines if not any(line.endswith(each) for each in tolerated)]


class CustomCheckTest(ScratchRepository):
    def configure(self, query: str) -> None:
        path = self.root / lint_files.TIDY_CONFIG
        path.write_text(with_custom_check(path.read_text(encoding="utf-8"), query), encoding="utf-8", newline="\n")

    def verified(self, config: Path) -> list[str]:
        command = [TOOLCHAIN.clang_tidy, "--verify-config", lint_tidy.CUSTOM_CHECKS_FLAG, f"--config-file={config}"]
        done = programs.run(command, TOOLCHAIN.environment)
        return verification_problems(programs.text_of(done.stdout + done.stderr), config.read_text(encoding="utf-8"))

    def test_every_run_passes_the_custom_checks_flag(self):
        done = subprocess.CompletedProcess([], 0, b"", b"")
        with mock.patch.object(programs, "run", return_value=done) as run:
            lint_tidy.tidy_findings(lint_tidy.Job(TOOLCHAIN, self.root, SOURCE, TARGETS))
        self.assertEqual(len(run.call_args_list), len(TARGETS))
        for call in run.call_args_list:
            self.assertIn(lint_tidy.CUSTOM_CHECKS_FLAG, call.args[0])

    def test_a_custom_check_fires_by_its_name_through_lints_own_invocation(self):
        self.configure(FOUND_FUNCTION)
        self.write(SOURCE, "int f();\nint g();\n")
        findings = lint_tidy.tidy_findings(lint_tidy.Job(TOOLCHAIN, self.root, SOURCE, TARGETS))
        found = [(finding.line, finding.check) for finding in findings]
        self.assertEqual(found, [(1, "custom-demo")])

    def test_an_unparsable_query_beside_a_waived_finding_never_gives_pass(self):
        self.configure(UNPARSABLE)
        self.write(SOURCE, "long f();\n")
        waivers = [Waiver(SOURCE, "google-runtime-int", "long f();", "the host's type")]
        report = lint.lint_paths(TOOLCHAIN, self.root, [], waivers, targets=standard_targets())
        self.assertEqual(len(report.refusals), 1)
        self.assertIn(lint_tidy.CONFIGURATION_ERROR, report.refusals[0])
        with contextlib.redirect_stdout(io.StringIO()):
            self.assertNotEqual(lint.report_findings(report), Verdict.PASS)

    def test_the_root_configuration_verifies_with_no_unknown_check(self):
        self.assertEqual(self.verified(REPOSITORY / lint_files.TIDY_CONFIG), [])

    def test_a_declared_custom_check_is_the_one_unknown_name_that_verification_tolerates(self):
        self.configure(FOUND_FUNCTION)
        path = self.root / lint_files.TIDY_CONFIG
        self.assertEqual(self.verified(path), [])
        text = path.read_text(encoding="utf-8")
        plants = (("a misspelt check", text.replace("misc-const-correctness,", "misc-const-correctnes,", 1)),
                  ("an undeclared custom name", text.replace("custom-demo", "custom-other", 1)),
                  ("a misspelt option",
                   text.replace("misc-const-correctness.AnalyzeValues", "misc-const-correctness.AnalyzeValue", 1)))
        for label, planted in plants:
            with self.subTest(planted=label):
                self.assertNotEqual(planted, text)
                path.write_text(planted, encoding="utf-8", newline="\n")
                self.assertTrue(self.verified(path))


class WindowSourcesTest(ScratchDirectory):
    def test_sources_a_build_fetched_stand_in_the_tree_that_is_linted(self):
        with mock.patch.object(hosts, "LINT", hosts.WINDOWS_LINT):
            self.assertEqual(lint_tidy.window_source_roots(self.root),
                             (self.root / "build/windows_viewer/_deps/sdl3-src",
                              self.root / "build/windows_viewer/_deps/imgui-src"))

    def test_provisioned_sources_stand_in_the_toolchain_whatever_tree_is_linted(self):
        toolchain = Path("/home/a/toolchain")
        with mock.patch.object(hosts, "LINT", hosts.provisioned_lint(toolchain)):
            self.assertEqual(lint_tidy.window_source_roots(self.root),
                             (toolchain / "sources/SDL3", toolchain / "sources/IMGUI"))


if __name__ == "__main__":
    unittest.main()
