"""Tests for the environment, the pins and the roots: python -m unittest test_toolchains (from this directory)."""

from __future__ import annotations

import os
import tempfile
import unittest
from pathlib import Path
from unittest import mock

import toolchains
from toolchains import GIT, PROGRAM_FILES, SYSTEM32, Refusal

HOSTILE = ("PATH", "INCLUDE", "LIB", "LIBPATH", "CL", "CC", "CXX", "VCINSTALLDIR", "VCToolsInstallDir",
           "UE_SDKS_ROOT", "UE_ROOT", "LLVM_PATH", "CCC_OVERRIDE_OPTIONS")


def setUpModule() -> None:
    global TOOLCHAIN
    TOOLCHAIN = toolchains.resolve()


class BareEnvironmentTest(unittest.TestCase):
    def test_holds_only_the_named_variables(self):
        bare = toolchains.bare_environment()
        self.assertEqual(set(bare), {"SystemRoot", "windir", "SystemDrive", "ComSpec", "PATH", "ProgramFiles",
                                     "ProgramFiles(x86)", "ProgramW6432", "TEMP", "TMP", "PROCESSOR_ARCHITECTURE",
                                     "NUMBER_OF_PROCESSORS"})
        self.assertEqual(bare["PATH"], str(SYSTEM32))


class ResolveTest(unittest.TestCase):
    def test_hostile_caller_variables_change_nothing(self):
        with tempfile.TemporaryDirectory() as fake:
            with mock.patch.dict(os.environ, {name: fake for name in HOSTILE}):
                again = toolchains.resolve()
        self.assertEqual(again, TOOLCHAIN)
        self.assertFalse([value for value in again.environment.values() if fake in value])

    def test_tools_are_visual_studio_s_by_absolute_path(self):
        for tool in (TOOLCHAIN.clang, TOOLCHAIN.clang_format, TOOLCHAIN.clang_tidy):
            self.assertTrue(tool.is_absolute())
            self.assertEqual(tool.parts[-5:-1], ("Tools", "Llvm", "x64", "bin"))

    def test_another_version_is_refused(self):
        with self.assertRaisesRegex(Refusal, "and the pin is 19.1.5"):
            toolchains.require_version(GIT, TOOLCHAIN.environment)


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
        roots = toolchains.allowed_roots(TOOLCHAIN.clang.parents[5])
        bare = toolchains.bare_environment()
        for name in toolchains.SEARCH_PATHS:
            for path in foreign:
                with self.subTest(name=name, path=path), self.assertRaises(Refusal) as refused:
                    toolchains.check_search_paths(bare, {name: f"{SYSTEM32};{path}"}, roots)
                self.assertIn(path, str(refused.exception))

    def test_git_is_allowed_for_git_alone(self):
        roots = toolchains.allowed_roots(TOOLCHAIN.clang.parents[5])
        self.assertFalse(toolchains.is_inside(GIT, roots))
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
