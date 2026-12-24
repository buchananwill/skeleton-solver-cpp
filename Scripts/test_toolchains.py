"""Tests for the environment, the pins and the roots. `python Scripts/dev.py tooling` runs them."""

from __future__ import annotations

import subprocess
import unittest
from unittest import mock

import hosts
import programs
import toolchains
from test_support import resolved_toolchain
from programs import Refusal
from toolchain_layout import LLVM_VERSION
from verdicts import Verdict, verdict_of, worst


def setUpModule() -> None:
    global TOOLCHAIN
    TOOLCHAIN = resolved_toolchain()


class VerdictTest(unittest.TestCase):
    def test_the_worst_verdict_is_fail_then_incomplete_then_pass(self):
        P, F, I = Verdict.PASS, Verdict.FAIL, Verdict.INCOMPLETE
        for verdicts, expected in (([P, P], P), ([P, I], I), ([I, F, P], F), ([F, I], F), ([], P)):
            with self.subTest(verdicts=verdicts):
                self.assertEqual(worst(verdicts), expected)

    def test_an_exit_code_is_its_verdict_and_any_other_code_fails(self):
        for code, expected in ((0, Verdict.PASS), (1, Verdict.FAIL), (2, Verdict.INCOMPLETE), (3, Verdict.FAIL),
                               (-1, Verdict.FAIL), (124, Verdict.FAIL)):
            with self.subTest(code=code):
                self.assertEqual(verdict_of(code), expected)


class ClangRunTest(unittest.TestCase):
    """A clang that does not answer is refused, at each question that `checked_clang_reports` asks and at the version
    that `require_version` asks."""

    GOOD = subprocess.CompletedProcess([], 0, b"C:\\vs\\lib\\clang\\22\n", b"")
    BAD = subprocess.CompletedProcess([], 1, b"", b"it broke")

    def refusal_when_asked(self, answers: list[subprocess.CompletedProcess[bytes]]) -> str:
        with mock.patch.object(programs, "run", side_effect=answers), self.assertRaises(Refusal) as refusal:
            toolchains.checked_clang_reports(TOOLCHAIN.clang, TOOLCHAIN.environment, TOOLCHAIN.roots, [],
                                             hosts.LINT.targets, "-")
        return str(refusal.exception)

    def test_a_failed_resource_directory_question_is_refused(self):
        self.assertEqual(self.refusal_when_asked([self.BAD]), "clang -print-resource-dir failed: it broke")

    def test_a_failed_report_for_either_target_is_refused(self):
        report = subprocess.CompletedProcess([], 0, b"", ReportTest.REPORT.encode())
        for earlier, target in ((0, hosts.LINT.targets[0]), (1, hosts.LINT.targets[1])):
            with self.subTest(target=target):
                refusal = self.refusal_when_asked([self.GOOD, *([report] * earlier), self.BAD])
                self.assertEqual(refusal, f"clang -v for {target} failed: it broke")

    def test_a_version_answer_that_is_the_pin_but_exits_non_zero_is_refused(self):
        said = subprocess.CompletedProcess([], 1, f"clang version {LLVM_VERSION}".encode(), b"")
        with self.assertRaisesRegex(Refusal, f"and the pin is {LLVM_VERSION}"):
            toolchains.require_version(TOOLCHAIN.clang, lambda _command: said, LLVM_VERSION)


class ReportTest(unittest.TestCase):
    REPORT = "\n".join([
        "clang version 22.1.8",
        r"InstalledDir: C:\vs\bin",
        '#include "..." search starts here:',
        "#include <...> search starts here:",
        r" C:\vs\include",
        r" C:\kits\ucrt",
        "End of search list.",
        "",
    ])

    def test_names_include_directories_and_installation(self):
        self.assertEqual(toolchains.reported_paths(self.REPORT), [r"C:\vs\include", r"C:\kits\ucrt", r"C:\vs\bin"])

    def test_a_configuration_file_is_refused_wherever_it_lies_and_on_either_host(self):
        for line in (r"Configuration file: C:\Toolchains\llvm-22.1.8\bin\clang.cfg",
                     "Configuration file: /usr/bin/clang.cfg", "User configuration file: /home/someone/clang.cfg"):
            with self.subTest(line=line), self.assertRaisesRegex(Refusal, "configuration file"):
                toolchains.reported_paths(self.REPORT.replace("InstalledDir", f"{line}\nInstalledDir"))

    def test_a_report_without_a_search_list_is_refused(self):
        with self.assertRaises(Refusal):
            toolchains.reported_paths("clang version 22.1.8\n")


if __name__ == "__main__":
    unittest.main()
