"""Tests for which lint targets read a file (lint decisions 98 to 100). `python Scripts/dev.py tooling` runs them."""

from __future__ import annotations

import unittest
from unittest import mock

import hosts
import lint
import lint_files
import lint_source
import lint_targets
import lint_tidy
from lint_targets import X86_64_ONLY, Scope, Targets
from programs import Refusal
from test_support import ScratchRepository, posix_only, resolved_toolchain, windows_only
from toolchains import REPOSITORY

TARGETS = hosts.LINT.targets
ARCHITECTURE = frozenset({"__x86_64__", "__aarch64__", "_M_ARM64"})
PLAIN = "solver/src/plain.cpp"
BRANCHING = "solver/src/branching.cpp"
PLAIN_TEXT = "#if defined(_WIN32)\nint windows();\n#endif\n"
BRANCHING_TEXT = "#if defined(__aarch64__)\nint arm();\n#else\nint other();\n#endif\n"


def setUpModule() -> None:
    global TOOLCHAIN
    TOOLCHAIN = resolved_toolchain()


def branches(text: str, macros: frozenset[str] = ARCHITECTURE) -> bool:
    return lint_targets.branches_on_architecture(lint_source.scan(text), macros)


class RuleTest(unittest.TestCase):
    def test_a_directive_that_names_an_architecture_macro_or_a_per_target_operator_branches_on_the_architecture(self):
        for text in ("#if defined(__x86_64__)\n#endif\n", "#ifdef _M_ARM64\n#endif\n",
                     "# if  __aarch64__ == 1\n#endif\n", "#define ARCH __x86_64__\n",
                     "#if defined(_WIN32) \\\n    || defined(__aarch64__)\n#endif\n", "#if __aarch\\\n64__\n#endif\n",
                     "#if __has_builtin(__builtin_ia32_pause)\n#endif\n", "#if __has_include(<intrin.h>)\n#endif\n",
                     "#if __is_target_arch(arm64)\n#endif\n", "#if __is_target_os(windows)\n#endif\n",
                     "#if __is_target_vendor(pc)\n#endif\n", "#if 0\n#elif defined(__x86_64__)\n#endif\n",
                     "%:if defined(__aarch64__)\n%:endif\n"):
            with self.subTest(text=text):
                self.assertTrue(branches(text))

    def test_any_other_text_does_not(self):
        for text in (PLAIN_TEXT, "// #if defined(__x86_64__)\nint f();\n", "/* #if __aarch64__ */\nint f();\n",
                     'const char* const name = "__x86_64__";\n', "int __x86_64__value = 0;\n",
                     "#include <x86_64.h>\n", "#define SKELETON_SOLVER_ARM 1\n", "#pragma once\n", ""):
            with self.subTest(text=text):
                self.assertFalse(branches(text))

    @windows_only("_MSC_VER is what both Windows targets define")
    def test_what_decision_99_names_as_not_seen_is_not_seen(self):
        found = lint_targets.architecture_macros(TOOLCHAIN)
        self.assertIn("_MSC_VER", lint_targets.predefined_names(TOOLCHAIN, TARGETS[0]))
        for name, text in (("a macro that a directive spells through another", "#if ARCHITECTURE_IS_ARM\n#endif\n"),
                           ("a macro that a header derives from the architecture", "#if SKELETON_ARM\n#endif\n"),
                           ("a use outside every directive", "const int arm = __aarch64__;\n"),
                           ("the value of a macro both targets define", "#if _MSC_VER >= 1900\n#endif\n")):
            with self.subTest(name):
                self.assertFalse(branches(text, found))

    def test_an_architecture_macro_is_one_that_only_one_of_the_two_targets_defines(self):
        first = frozenset({"same", "only_first"})
        second = frozenset({"same", "only_second"})
        with mock.patch.object(lint_targets, "predefined_names", side_effect=[first, second]) as predefined:
            found = lint_targets.architecture_macros(TOOLCHAIN)
        self.assertEqual(found, {"only_first", "only_second"})
        self.assertEqual([call.args[1] for call in predefined.call_args_list], list(TARGETS))

    @posix_only("these are what this host's two targets define")
    def test_this_host_s_targets_name_their_own_architectures_and_not_what_they_share(self):
        found = lint_targets.architecture_macros(TOOLCHAIN)
        self.assertLessEqual({"__x86_64__", "__aarch64__"}, found)
        self.assertFalse({"__linux__", "__cplusplus", "__GNUC__", "__clang__"} & found)

    @windows_only("these are what Windows's two targets define")
    def test_the_compiler_names_each_target_s_own_architecture_and_not_what_they_share(self):
        found = lint_targets.architecture_macros(TOOLCHAIN)
        self.assertLessEqual({"__x86_64__", "__aarch64__", "_M_X64", "_M_ARM64"}, found)
        self.assertFalse({"_WIN32", "__cplusplus", "_MSC_VER", "__clang__"} & found)

    def test_the_two_files_of_the_floating_point_control_register_branch_on_the_architecture(self):
        found = lint_targets.architecture_macros(TOOLCHAIN)
        for name in ("tests/fp_control_register.h", "tests/fp_control_register.cpp"):
            with self.subTest(name=name):
                source = lint_source.scan(lint_files.read_source(REPOSITORY / name))
                self.assertTrue(lint_targets.branches_on_architecture(source, found))


class TargetsTest(unittest.TestCase):
    def test_the_always_read_target_is_the_x86_64_one_whatever_the_order_of_the_targets(self):
        self.assertEqual(len(X86_64_ONLY), 1)
        self.assertTrue(X86_64_ONLY[0].startswith("x86_64-"))
        self.assertLessEqual(set(X86_64_ONLY), set(TARGETS))

    def test_every_file_is_read_on_both_targets_with_no_reading_of_the_compiler(self):
        with mock.patch.object(lint_targets, "predefined_names") as predefined:
            targets = Targets(TOOLCHAIN, Scope.EVERY_FILE)
            self.assertEqual(targets.of(lint_source.scan(PLAIN_TEXT)), TARGETS)
        predefined.assert_not_called()

    def test_a_file_that_branches_is_read_on_both_targets_and_any_other_on_the_x86_64_one_alone(self):
        targets = Targets(TOOLCHAIN, Scope.ARCHITECTURE_BRANCHES)
        self.assertEqual(targets.of(lint_source.scan(BRANCHING_TEXT)), TARGETS)
        self.assertEqual(targets.of(lint_source.scan(PLAIN_TEXT)), X86_64_ONLY)

    def test_the_compiler_is_read_once_for_all_the_files_and_not_before_the_first(self):
        with mock.patch.object(lint_targets, "predefined_names", return_value=frozenset()) as predefined:
            targets = Targets(TOOLCHAIN, Scope.ARCHITECTURE_BRANCHES)
            predefined.assert_not_called()
            for _ in range(3):
                targets.of(lint_source.scan(PLAIN_TEXT))
        self.assertEqual(predefined.call_count, len(TARGETS))

    def test_the_summary_counts_the_files_the_arm_target_read_of_those_chosen_for(self):
        targets = Targets(TOOLCHAIN, Scope.ARCHITECTURE_BRANCHES)
        for text in (BRANCHING_TEXT, PLAIN_TEXT, PLAIN_TEXT):
            targets.of(lint_source.scan(text))
        self.assertEqual(targets.summary(), "ARM64 target: read 1 of 3 files")

    def test_a_compiler_that_cannot_be_read_gives_every_file_both_targets_and_one_refusal(self):
        refusal = Refusal("clang -dM for x failed: no")
        with mock.patch.object(lint_targets, "predefined_names", side_effect=refusal) as predefined:
            targets = Targets(TOOLCHAIN, Scope.ARCHITECTURE_BRANCHES)
            chosen = [targets.of(lint_source.scan(PLAIN_TEXT)) for _ in range(2)]
        self.assertEqual(chosen, [TARGETS, TARGETS])
        self.assertEqual(targets.refusals, [str(refusal)])
        predefined.assert_called_once()


class LintPathsTest(ScratchRepository):
    def lint_with(self, scope: Scope) -> tuple[lint.Report, dict[str, set[tuple[str, ...]]], Targets]:
        """The report, the targets each clang pass was given by file, and the chooser."""
        self.write(PLAIN, PLAIN_TEXT)
        self.write(BRANCHING, BRANCHING_TEXT)
        given: dict[str, set[tuple[str, ...]]] = {}

        def noted(job, *_source):
            given.setdefault(job.relative, set()).add(tuple(job.targets))
            return []

        targets = Targets(TOOLCHAIN, scope)
        with (mock.patch.object(lint_tidy, "tidy_findings", noted),
              mock.patch.object(lint_tidy, "unreached_findings", noted)):
            report = lint.lint_paths(TOOLCHAIN, self.root, [], [], targets=targets)
        return report, given, targets

    def test_lint_gives_the_arm_target_to_the_files_that_branch_on_the_architecture_alone(self):
        _, given, targets = self.lint_with(Scope.ARCHITECTURE_BRANCHES)
        self.assertEqual(given, {PLAIN: {X86_64_ONLY}, BRANCHING: {TARGETS}})
        self.assertEqual(targets.summary(), "ARM64 target: read 1 of 2 files")

    def test_the_full_scope_gives_both_targets_to_every_file(self):
        _, given, targets = self.lint_with(Scope.EVERY_FILE)
        self.assertEqual(given, {PLAIN: {TARGETS}, BRANCHING: {TARGETS}})
        self.assertEqual(targets.summary(), "ARM64 target: read 2 of 2 files")

    def test_a_failed_macro_read_is_a_refusal_of_the_run_and_loses_no_finding(self):
        refusal = Refusal("clang -dM for aarch64-pc-windows-msvc failed: no")
        with mock.patch.object(lint_targets, "predefined_names", side_effect=refusal):
            report, given, _ = self.lint_with(Scope.ARCHITECTURE_BRANCHES)
        self.assertEqual(report.refusals, [str(refusal)])
        self.assertEqual(given, {PLAIN: {TARGETS}, BRANCHING: {TARGETS}})


class HostTargetFlagsTest(unittest.TestCase):
    @posix_only("this host's lint targets")
    def test_this_host_s_lint_targets_read_against_their_provisioned_sysroots(self):
        self.assertEqual(TARGETS, ("x86_64-linux-gnu", "aarch64-linux-gnu"))
        root = hosts.LINUX_SIDE.root
        flags = lint_tidy.compile_flags(REPOSITORY, "solver/src/a.cpp", "x86_64-linux-gnu", [])
        self.assertIn(f"--sysroot={root}/x86_64-conda-linux-gnu/sysroot", flags)
        self.assertIn("--no-default-config", flags)

    @windows_only("Windows's lint targets")
    def test_windows_lint_targets_take_no_flag_of_their_own(self):
        flags = lint_tidy.compile_flags(REPOSITORY, "solver/src/a.cpp", TARGETS[0], [])
        self.assertFalse([flag for flag in flags if flag.startswith(("--sysroot", "--gcc-install-dir"))])
