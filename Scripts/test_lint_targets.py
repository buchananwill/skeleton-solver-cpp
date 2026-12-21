"""Tests for which lint targets read a file (lint decisions 98 to 100). `python Scripts/dev.py tooling` runs them."""

from __future__ import annotations

import unittest
from unittest import mock

import dev
import lint
import lint_files
import lint_source
import lint_targets
import lint_tidy
from lint_targets import Scope
from test_support import ScratchRepository, resolved_toolchain
from toolchains import REPOSITORY, TARGETS, Verdict

ARCHITECTURE = frozenset({"__x86_64__", "__aarch64__", "_M_ARM64"})
PLAIN = "solver/src/plain.cpp"
BRANCHING = "solver/src/branching.cpp"
PLAIN_TEXT = "#if defined(_WIN32)\nint windows();\n#endif\n"
BRANCHING_TEXT = "#if defined(__aarch64__)\nint arm();\n#else\nint other();\n#endif\n"


def setUpModule() -> None:
    global TOOLCHAIN
    TOOLCHAIN = resolved_toolchain()


def branches(text: str) -> bool:
    return lint_targets.branches_on_architecture(lint_source.scan(text), ARCHITECTURE)


class RuleTest(unittest.TestCase):
    def test_a_directive_that_names_an_architecture_macro_or_a_has_operator_branches_on_the_architecture(self):
        for text in ("#if defined(__x86_64__)\n#endif\n", "#ifdef _M_ARM64\n#endif\n",
                     "# if  __aarch64__ == 1\n#endif\n", "#define ARCH __x86_64__\n",
                     "#if defined(_WIN32) \\\n    || defined(__aarch64__)\n#endif\n",
                     "#if __has_builtin(__builtin_ia32_pause)\n#endif\n",
                     "#if 0\n#elif defined(__x86_64__)\n#endif\n", "%:if defined(__aarch64__)\n%:endif\n"):
            with self.subTest(text=text):
                self.assertTrue(branches(text))

    def test_any_other_text_does_not(self):
        for text in (PLAIN_TEXT, "// #if defined(__x86_64__)\nint f();\n", "/* #if __aarch64__ */\nint f();\n",
                     'const char* const name = "__x86_64__";\n', "int __x86_64__value = 0;\n",
                     "#include <x86_64.h>\n", "#define SKELETON_SOLVER_ARM 1\n", "#pragma once\n", ""):
            with self.subTest(text=text):
                self.assertFalse(branches(text))

    def test_an_architecture_macro_is_one_that_only_one_of_the_two_targets_defines(self):
        first = {"same": "1", "value": "1", "only_first": "1"}
        second = {"same": "1", "value": "2", "only_second": ""}
        with mock.patch.object(lint_targets, "predefined_macros", side_effect=[first, second]) as predefined:
            found = lint_targets.architecture_macros(TOOLCHAIN)
        self.assertEqual(found, {"only_first", "only_second"})
        self.assertEqual([call.args[1] for call in predefined.call_args_list], list(TARGETS))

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
    def test_every_file_is_read_on_both_targets_with_no_reading_of_the_compiler(self):
        with mock.patch.object(lint_targets, "predefined_macros") as predefined:
            targets_of = lint_targets.targets_of(TOOLCHAIN, Scope.EVERY_FILE)
            self.assertEqual(targets_of(lint_source.scan(PLAIN_TEXT)), TARGETS)
        predefined.assert_not_called()

    def test_a_file_that_branches_is_read_on_both_targets_and_any_other_on_the_first_alone(self):
        targets_of = lint_targets.targets_of(TOOLCHAIN, Scope.ARCHITECTURE_BRANCHES)
        self.assertEqual(targets_of(lint_source.scan(BRANCHING_TEXT)), TARGETS)
        self.assertEqual(targets_of(lint_source.scan(PLAIN_TEXT)), TARGETS[:1])

    def test_the_compiler_is_read_once_for_all_the_files_and_not_before_the_first(self):
        with mock.patch.object(lint_targets, "predefined_macros", return_value={}) as predefined:
            targets_of = lint_targets.targets_of(TOOLCHAIN, Scope.ARCHITECTURE_BRANCHES)
            predefined.assert_not_called()
            for _ in range(3):
                targets_of(lint_source.scan(PLAIN_TEXT))
        self.assertEqual(predefined.call_count, len(TARGETS))


class LintPathsTest(ScratchRepository):
    def read_targets(self, scope: Scope) -> dict[str, set[tuple[str, ...]]]:
        """The targets each clang pass was given, by file."""
        self.write(PLAIN, PLAIN_TEXT)
        self.write(BRANCHING, BRANCHING_TEXT)
        given: dict[str, set[tuple[str, ...]]] = {}

        def noted(*arguments):
            given.setdefault(arguments[2], set()).add(tuple(arguments[-1]))
            return []

        with (mock.patch.object(lint_tidy, "tidy_findings", noted),
              mock.patch.object(lint_tidy, "unreached_findings", noted)):
            lint.lint_paths(TOOLCHAIN, self.root, [], [], scope=scope)
        return given

    def test_lint_gives_the_arm_target_to_the_files_that_branch_on_the_architecture_alone(self):
        self.assertEqual(self.read_targets(Scope.ARCHITECTURE_BRANCHES),
                         {PLAIN: {TARGETS[:1]}, BRANCHING: {TARGETS}})

    def test_the_full_scope_gives_both_targets_to_every_file(self):
        self.assertEqual(self.read_targets(Scope.EVERY_FILE), {PLAIN: {TARGETS}, BRANCHING: {TARGETS}})


class OperationsTest(unittest.TestCase):
    def scope_of(self, operation) -> Scope:
        with mock.patch.object(dev, "lint_and_report", return_value=Verdict.PASS) as reported:
            self.assertEqual(operation(TOOLCHAIN, []), Verdict.PASS)
        return reported.call_args.args[-1]

    def test_check_keeps_the_standard_scope_and_check_full_has_both_targets_read_every_file(self):
        self.assertEqual(self.scope_of(dev.check_operation), Scope.ARCHITECTURE_BRANCHES)
        self.assertEqual(self.scope_of(dev.check_full_operation), Scope.EVERY_FILE)

    def test_check_full_is_a_listed_operation_that_takes_no_argument(self):
        operation = dev.OPERATIONS["check-full"]
        self.assertEqual((operation.fewest, operation.most), (0, 0))
