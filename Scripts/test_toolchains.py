"""Tests for the environment, the pins and the roots. `python Scripts/dev.py tooling` runs them."""

from __future__ import annotations

import itertools
import os
import tempfile
import unittest
from pathlib import Path
from types import ModuleType
from unittest import mock

import lint_proof
import programs
import toolchains
from test_support import resolved_toolchain
from programs import GIT, GIT_ROOT, SYSTEM32, Refusal
from toolchains import Verdict

HOSTILE = ("PATH", "INCLUDE", "LIB", "LIBPATH", "CL", "CC", "CXX", "VCINSTALLDIR", "VCToolsInstallDir",
           "UE_SDKS_ROOT", "UE_ROOT", "LLVM_PATH", "CCC_OVERRIDE_OPTIONS")
FOREIGN = r"C:\Program Files\LLVM\include"


def setUpModule() -> None:
    global TOOLCHAIN
    TOOLCHAIN = resolved_toolchain()


class VerdictTest(unittest.TestCase):
    def test_the_worst_verdict_is_fail_then_incomplete_then_pass(self):
        P, F, I = Verdict.PASS, Verdict.FAIL, Verdict.INCOMPLETE
        for verdicts, expected in (([P, P], P), ([P, I], I), ([I, F, P], F), ([F, I], F), ([], P)):
            with self.subTest(verdicts=verdicts):
                self.assertEqual(toolchains.worst(verdicts), expected)

    def test_an_exit_code_is_its_verdict_and_any_other_code_fails(self):
        for code, expected in ((0, Verdict.PASS), (1, Verdict.FAIL), (2, Verdict.INCOMPLETE), (3, Verdict.FAIL),
                               (-1, Verdict.FAIL), (124, Verdict.FAIL)):
            with self.subTest(code=code):
                self.assertEqual(toolchains.verdict_of(code), expected)


def vswhere_saying(stdout: bytes) -> mock.Mock:
    """Stands for `programs.run` where `vswhere` succeeds and says this."""
    return mock.Mock(return_value=mock.Mock(returncode=0, stdout=stdout, stderr=b""))


class ResolveTest(unittest.TestCase):
    def test_hostile_caller_variables_change_nothing(self):
        with tempfile.TemporaryDirectory() as fake, mock.patch.dict(os.environ, {name: fake for name in HOSTILE}):
            again = toolchains.resolve()
        self.assertEqual(again, TOOLCHAIN)
        self.assertFalse([value for value in again.environment.values() if fake in value])

    def test_nothing_planted_in_the_temporary_directory_runs(self):
        with tempfile.TemporaryDirectory() as folder:
            planted = Path(folder)
            for name in ("reg", "where", "findstr"):
                lint_proof.write(planted, f"{name}.cmd", f'@echo ran> "%~dp0{name}.ran"\r\n')
            with mock.patch.object(tempfile, "tempdir", folder):
                toolchains.resolve()
            self.assertEqual(list(planted.glob("*.ran")), [])

    def test_tools_are_visual_studio_s_by_absolute_path(self):
        llvm = TOOLCHAIN.installation / "VC" / "Tools" / "Llvm" / "x64" / "bin"
        for tool in (TOOLCHAIN.clang, TOOLCHAIN.clang_format, TOOLCHAIN.clang_tidy):
            self.assertTrue(tool.is_absolute())
            self.assertEqual(tool.parent, llvm)

    def test_visual_studio_2022_alone_is_asked_for(self):
        found = vswhere_saying(b"C:\\vs\r\n")
        with mock.patch.object(programs, "run", found):
            toolchains.find_visual_studio(programs.bare_environment())
        command = found.call_args.args[0]
        self.assertEqual(command[command.index("-version") + 1], "[17.0,18.0)")

    def test_another_version_is_refused(self):
        with self.assertRaisesRegex(Refusal, "and the pin is 19.1.5"):
            toolchains.require_version(GIT, TOOLCHAIN.environment)


class ResolveRefusalTest(unittest.TestCase):
    """Each check `resolve` makes, made to fail alone."""

    def refused(self, name: str, replacement: object, module: ModuleType = toolchains) -> str:
        with mock.patch.object(module, name, replacement), self.assertRaises(Refusal) as refusal:
            toolchains.resolve()
        return str(refusal.exception)

    def test_a_foreign_path_that_vcvars_adds(self):
        built = TOOLCHAIN.environment | {"INCLUDE": FOREIGN}
        # clang would report the same path, so its check is taken away for this one to fail alone.
        with mock.patch.object(toolchains, "check_clang_reports"):
            self.assertIn(FOREIGN, self.refused("developer_environment", mock.Mock(return_value=built)))

    def test_another_llvm_version(self):
        self.assertIn("and the pin is 0.0.0", self.refused("LLVM_VERSION", "0.0.0"))

    def test_a_foreign_path_that_clang_reports(self):
        self.assertIn(FOREIGN, self.refused("reported_paths", mock.Mock(return_value=[FOREIGN])))

    def test_no_visual_studio(self):
        self.assertEqual(self.refused("run", vswhere_saying(b""), programs), "vswhere found no Visual Studio 2022")

    def test_a_tool_outside_the_roots(self):
        with mock.patch.object(toolchains, "developer_environment", return_value=programs.bare_environment()):
            self.assertRegex(self.refused("allowed_roots", mock.Mock(return_value=())),
                             r"outside the allowed roots.*clang\+\+\.exe")

    def test_a_git_outside_its_root(self):
        elsewhere = Path(r"C:\tools\git.exe")
        self.assertIn(f"not opened: {elsewhere}", self.refused("GIT", elsewhere, programs))

class DeveloperEnvironmentTest(unittest.TestCase):
    def refusal_of(self, batch: str) -> str:
        with tempfile.TemporaryDirectory() as folder:
            lint_proof.write(Path(folder), "VC/Auxiliary/Build/vcvars64.bat", batch)
            with self.assertRaises(Refusal) as refusal:
                toolchains.developer_environment(Path(folder), programs.bare_environment())
        return str(refusal.exception)

    def test_a_batch_file_that_fails_is_refused(self):
        self.assertIn("vcvars64.bat failed", self.refusal_of("@exit /b 1\r\n"))

    def test_a_variable_that_is_read_and_was_not_set_is_refused(self):
        self.assertIn("vcvars64.bat set no WindowsSDKVersion", self.refusal_of("@set VCToolsVersion=1\r\n"))


class RootsTest(unittest.TestCase):
    def test_clang_s_resource_directory_is_held_to_the_roots(self):
        with tempfile.TemporaryDirectory() as folder, mock.patch.object(toolchains, "reported_paths",
                                                                        return_value=[]):
            with self.assertRaisesRegex(Refusal, "outside the allowed roots.*clang"):
                toolchains.check_clang_reports(TOOLCHAIN.clang, TOOLCHAIN.environment, [Path(folder)])

    def test_each_foreign_path_is_refused_in_each_search_path(self):
        foreign = (r"C:\Program Files\Epic Games\UE_5.6\Engine", r"C:\AutoSDK\Win64",
                   r"C:\Program Files\LLVM\bin", r"\mnt\c\tools", ".")
        bare = programs.bare_environment()
        for name, path in itertools.product(toolchains.SEARCH_PATHS, foreign):
            with self.subTest(name=name, path=path), self.assertRaises(Refusal) as refused:
                toolchains.check_search_paths(bare, {name: f"{SYSTEM32};{path}"}, TOOLCHAIN.roots)
            self.assertIn(path, str(refused.exception))

    def test_git_is_allowed_for_git_alone(self):
        self.assertFalse(programs.is_inside(GIT, TOOLCHAIN.roots))
        self.assertTrue(programs.is_inside(GIT, [GIT_ROOT]))


class ReportTest(unittest.TestCase):
    REPORT = "\n".join([
        "clang version 19.1.5",
        r"InstalledDir: C:\vs\bin",
        r"Configuration file: C:\Program Files\LLVM\bin\clang.cfg",
        '#include "..." search starts here:',
        "#include <...> search starts here:",
        r" C:\vs\include",
        r" C:\kits\ucrt",
        "End of search list.",
        "",
    ])

    def test_names_include_directories_configuration_files_and_installation(self):
        self.assertEqual(toolchains.reported_paths(self.REPORT),
                         [r"C:\vs\include", r"C:\kits\ucrt", r"C:\vs\bin", r"C:\Program Files\LLVM\bin\clang.cfg"])

    def test_a_report_without_a_search_list_is_refused(self):
        with self.assertRaises(Refusal):
            toolchains.reported_paths("clang version 19.1.5\n")


if __name__ == "__main__":
    unittest.main()
