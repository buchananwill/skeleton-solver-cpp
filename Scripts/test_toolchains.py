"""Tests for the environment, the pins and the roots. `python Scripts/dev.py tooling` runs them."""

from __future__ import annotations

import itertools
import os
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

import lint_proof
import toolchains
from test_support import resolved_toolchain
from toolchains import GIT, PROGRAM_FILES, SYSTEM32, Refusal

HOSTILE = ("PATH", "INCLUDE", "LIB", "LIBPATH", "CL", "CC", "CXX", "VCINSTALLDIR", "VCToolsInstallDir",
           "UE_SDKS_ROOT", "UE_ROOT", "LLVM_PATH", "CCC_OVERRIDE_OPTIONS")
FOREIGN = r"C:\Program Files\LLVM\include"


def setUpModule() -> None:
    global TOOLCHAIN
    TOOLCHAIN = resolved_toolchain()


class BareEnvironmentTest(unittest.TestCase):
    def test_holds_only_the_named_variables(self):
        bare = toolchains.bare_environment()
        self.assertEqual(set(bare), {"SystemRoot", "windir", "SystemDrive", "ComSpec", "PATH", "ProgramFiles",
                                     "ProgramFiles(x86)", "ProgramW6432", "TEMP", "TMP", "PROCESSOR_ARCHITECTURE",
                                     "NUMBER_OF_PROCESSORS"})
        self.assertEqual(bare["PATH"], str(SYSTEM32))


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

    def test_another_version_is_refused(self):
        with self.assertRaisesRegex(Refusal, "and the pin is 19.1.5"):
            toolchains.require_version(GIT, TOOLCHAIN.environment)


class ResolveRefusalTest(unittest.TestCase):
    """Each check `resolve` makes, made to fail alone."""

    def refused(self, name: str, replacement: object) -> str:
        with mock.patch.object(toolchains, name, replacement), self.assertRaises(Refusal) as refusal:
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
        silent = mock.Mock(return_value=mock.Mock(returncode=0, stdout=b"", stderr=b""))
        self.assertEqual(self.refused("run", silent), "vswhere found no Visual Studio")

    def test_a_tool_outside_the_roots(self):
        with mock.patch.object(toolchains, "developer_environment", return_value=toolchains.bare_environment()):
            self.assertRegex(self.refused("allowed_roots", mock.Mock(return_value=())),
                             r"outside the allowed roots.*clang\+\+\.exe")

    def test_a_git_outside_its_root(self):
        elsewhere = Path(r"C:\tools\git.exe")
        self.assertIn(f"not opened: {elsewhere}", self.refused("GIT", elsewhere))

    def test_clang_s_resource_directory_is_held_to_the_roots(self):
        with tempfile.TemporaryDirectory() as folder, mock.patch.object(toolchains, "reported_paths",
                                                                        return_value=[]):
            with self.assertRaisesRegex(Refusal, "outside the allowed roots.*clang"):
                toolchains.check_clang_reports(TOOLCHAIN.clang, TOOLCHAIN.environment, [Path(folder)])

    def test_a_tool_that_is_absent_or_outside_the_roots(self):
        with tempfile.TemporaryDirectory() as folder:
            with self.assertRaisesRegex(Refusal, "no such tool"):
                toolchains.require_tool(Path(folder) / "clang.exe", [Path(folder)])
            with self.assertRaisesRegex(Refusal, "outside the allowed roots"):
                toolchains.require_tool(GIT, [Path(folder)])


class DeveloperEnvironmentTest(unittest.TestCase):
    def refusal_of(self, batch: str) -> str:
        with tempfile.TemporaryDirectory() as folder:
            lint_proof.write(Path(folder), "VC/Auxiliary/Build/vcvars64.bat", batch)
            with self.assertRaises(Refusal) as refusal:
                toolchains.developer_environment(Path(folder), toolchains.bare_environment())
        return str(refusal.exception)

    def test_a_batch_file_that_fails_is_refused(self):
        self.assertIn("vcvars64.bat failed", self.refusal_of("@exit /b 1\r\n"))

    def test_a_variable_that_is_read_and_was_not_set_is_refused(self):
        self.assertIn("vcvars64.bat set no VCToolsVersion, WindowsSDKVersion",
                      self.refusal_of("@set VCToolsInstallDir=x\r\n"))


class RunningTest(unittest.TestCase):
    def test_a_program_that_fails_is_refused_with_what_it_said(self):
        command = [SYSTEM32 / "cmd.exe", "/d", "/c", "echo broken>&2 & exit /b 3"]
        with self.assertRaisesRegex(Refusal, "the probe failed: broken"):
            toolchains.run_or_refuse("the probe", command, toolchains.bare_environment())

    def test_a_streamed_program_gives_its_exit_code(self):
        command = [sys.executable, "-B", "-c", "raise SystemExit(3)"]
        self.assertEqual(toolchains.stream(command, os.environ, toolchains.REPOSITORY), 3)

    def test_results_come_back_in_the_items_order(self):
        self.assertEqual(toolchains.parallel_map(str, range(64)), [str(number) for number in range(64)])

    def test_git_joins_a_path_only_where_it_is_asked_for(self):
        environment = toolchains.with_git({"PATH": str(SYSTEM32)})
        self.assertEqual(environment["PATH"], f"{SYSTEM32};{GIT.parent}")


class RootsTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.base = Path(self.tmp.name)
        (self.base / "root").mkdir()
        (self.base / "rootless").mkdir()

    def tearDown(self):
        self.tmp.cleanup()

    def test_a_root_holds_itself_and_what_is_under_it(self):
        root = self.base / "root"
        self.assertTrue(toolchains.is_inside(root, [root]))
        self.assertTrue(toolchains.is_inside(str(root).upper() + "\\deeper\\file", [root]))
        self.assertFalse(toolchains.is_inside(self.base / "rootless", [root]))
        self.assertFalse(toolchains.is_inside(root / ".." / "rootless", [root]))

    def test_a_junction_is_followed(self):
        root = self.base / "root"
        link = root / "link"
        command = [SYSTEM32 / "cmd.exe", "/d", "/c", "mklink", "/J", link, self.base / "rootless"]
        done = toolchains.run(command, toolchains.bare_environment())
        self.assertEqual(done.returncode, 0, done.stderr)
        try:
            self.assertFalse(toolchains.is_inside(link / "tool.exe", [root]))
        finally:
            os.rmdir(link)

    def test_each_foreign_path_is_refused_in_each_search_path(self):
        foreign = (r"C:\Program Files\Epic Games\UE_5.6\Engine", r"C:\AutoSDK\Win64",
                   r"C:\Program Files\LLVM\bin", r"\mnt\c\tools", ".")
        bare = toolchains.bare_environment()
        for name, path in itertools.product(toolchains.SEARCH_PATHS, foreign):
            with self.subTest(name=name, path=path), self.assertRaises(Refusal) as refused:
                toolchains.check_search_paths(bare, {name: f"{SYSTEM32};{path}"}, TOOLCHAIN.roots)
            self.assertIn(path, str(refused.exception))

    def test_git_is_allowed_for_git_alone(self):
        self.assertFalse(toolchains.is_inside(GIT, TOOLCHAIN.roots))
        self.assertTrue(toolchains.is_inside(GIT, [PROGRAM_FILES / "Git"]))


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
