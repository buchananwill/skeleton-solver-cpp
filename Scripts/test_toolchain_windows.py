"""Tests for the toolchain on Windows: Visual Studio's environment, its pins and its roots. `python Scripts/dev.py tooling`
runs them."""

from __future__ import annotations

import itertools
import os
import tempfile
import unittest
from pathlib import Path
from types import ModuleType
from unittest import mock

import host_toolchain
import hosts
import lint_proof
import programs
import toolchains
from programs import Refusal
from test_support import junction, resolved_toolchain, windows_only
from toolchain_layout import LLVM_VERSION

if hosts.IS_WINDOWS:
    import toolchain_windows

HOSTILE = ("PATH", "INCLUDE", "LIB", "LIBPATH", "CL", "CC", "CXX", "VCINSTALLDIR", "VCToolsInstallDir",
           "UE_SDKS_ROOT", "UE_ROOT", "LLVM_PATH", "CCC_OVERRIDE_OPTIONS", toolchains.LLVM_VARIABLE)
FOREIGN = r"C:\Program Files\LLVM\include"


def setUpModule() -> None:
    global TOOLCHAIN
    TOOLCHAIN = resolved_toolchain()


def vswhere_saying(stdout: bytes) -> mock.Mock:
    """Stands for `programs.run` where `vswhere` succeeds and says this."""
    return mock.Mock(return_value=mock.Mock(returncode=0, stdout=stdout, stderr=b""))


@windows_only("resolves Visual Studio's environment and the pinned install at its Windows path")
class ResolveTest(unittest.TestCase):
    def test_hostile_caller_variables_change_nothing(self):
        with tempfile.TemporaryDirectory() as fake, mock.patch.dict(os.environ, {name: fake for name in HOSTILE}):
            again = host_toolchain.resolve()
        self.assertEqual(again, TOOLCHAIN)
        self.assertFalse([value for value in again.environment.values() if fake in value])

    def test_nothing_planted_in_the_temporary_directory_runs(self):
        with tempfile.TemporaryDirectory() as folder:
            planted = Path(folder)
            for name in ("reg", "where", "findstr"):
                lint_proof.write(planted, f"{name}.cmd", f'@echo ran> "%~dp0{name}.ran"\r\n')
            with mock.patch.object(tempfile, "tempdir", folder):
                host_toolchain.resolve()
            self.assertEqual(list(planted.glob("*.ran")), [])

    def test_tools_are_the_pinned_install_s_by_absolute_path(self):
        for tool in (TOOLCHAIN.clang, TOOLCHAIN.clang_format, TOOLCHAIN.clang_tidy):
            self.assertTrue(tool.is_absolute())
            self.assertEqual(tool.parent, hosts.host_api.WINDOWS_LLVM / "bin")
        self.assertEqual(hosts.host_api.WINDOWS_LLVM, Path(r"C:\Toolchains\llvm-22.1.8"))

    def test_the_built_environment_holds_no_search_path_entry_inside_visual_studio_s_llvm(self):
        others = [TOOLCHAIN.installation / hosts.host_api.VISUAL_STUDIO_LLVM]
        for name, part in ((name, part) for name, value in TOOLCHAIN.environment.items()
                           if name.upper() in toolchain_windows.SEARCH_PATHS for part in value.split(";") if part):
            with self.subTest(name=name, part=part):
                self.assertFalse(programs.is_inside(part, others))

    def test_visual_studio_2022_alone_is_asked_for(self):
        found = vswhere_saying(b"C:\\vs\r\n")
        with mock.patch.object(programs, "run", found):
            toolchain_windows.find_visual_studio(programs.bare_environment())
        command = found.call_args.args[0]
        self.assertEqual(command[command.index("-version") + 1], "[17.0,18.0)")

    def test_another_version_is_refused(self):
        with self.assertRaisesRegex(Refusal, "and the pin is 22.1.8"):
            toolchains.require_version(hosts.host_api.GIT, toolchains.run_in(TOOLCHAIN.environment), LLVM_VERSION)


@windows_only("each check it breaks is one that Windows's resolve makes")
class ResolveRefusalTest(unittest.TestCase):
    """Each check `resolve` makes, made to fail alone."""

    def refused(self, name: str, replacement: object, module: ModuleType | None = None) -> str:
        with mock.patch.object(module or toolchain_windows, name, replacement), self.assertRaises(Refusal) as refusal:
            host_toolchain.resolve()
        return str(refusal.exception)

    def assert_refused_include(self, path: str):
        built = TOOLCHAIN.environment | {"INCLUDE": path}
        # clang would report the same path, so its check is taken away for this one to fail alone.
        with mock.patch.object(toolchain_windows, "check_clang_reports"):
            self.assertIn(path, self.refused("developer_environment", mock.Mock(return_value=built)))

    def test_a_foreign_path_that_vcvars_adds(self):
        self.assert_refused_include(FOREIGN)

    def test_an_outside_entry_that_leads_into_visual_studio_s_llvm_is_refused_and_not_dropped(self):
        with tempfile.TemporaryDirectory() as folder:
            llvm = Path(folder) / "llvm"
            llvm.mkdir()
            others = mock.Mock(return_value=[os.path.realpath(llvm)])
            with (junction(Path(folder) / "link", llvm) as link,
                  mock.patch.object(toolchain_windows, "windows_other_llvms", others)):
                self.assert_refused_include(str(link))

    def test_another_llvm_version(self):
        self.assertIn("and the pin is 0.0.0", self.refused("LLVM_VERSION", "0.0.0"))

    def test_a_foreign_path_that_clang_reports(self):
        self.assertIn(FOREIGN, self.refused("reported_paths", mock.Mock(return_value=[FOREIGN]), toolchains))

    def test_a_path_inside_visual_studio_s_llvm_that_clang_reports_although_the_roots_allow_it(self):
        other = str(TOOLCHAIN.installation / hosts.host_api.VISUAL_STUDIO_LLVM / "x64" / "lib" / "clang" / "19")
        self.assertIn("inside another LLVM, not opened: ",
                      self.refused("reported_paths", mock.Mock(return_value=[other]), toolchains))

    def test_a_toolset_that_is_not_the_one_in_use_that_clang_reports(self):
        other = str(TOOLCHAIN.installation / "VC" / "Tools" / "MSVC" / "14.0.0" / "include")
        self.assertIn(f"other than VCToolsInstallDir, not opened: {other}",
                      self.refused("reported_paths", mock.Mock(return_value=[other]), toolchains))

    def test_no_visual_studio(self):
        self.assertEqual(self.refused("run", vswhere_saying(b""), programs), "vswhere found no Visual Studio 2022")

    def test_a_tool_outside_the_roots(self):
        with mock.patch.object(toolchain_windows, "developer_environment", return_value=programs.bare_environment()):
            self.assertRegex(self.refused("allowed_roots", mock.Mock(return_value=())),
                             r"outside the allowed roots.*clang\+\+\.exe")

    def test_a_git_outside_its_root(self):
        elsewhere = Path(r"C:\tools\git.exe")
        self.assertIn(f"not opened: {elsewhere}", self.refused("GIT", elsewhere, hosts.host_api))


@windows_only("vcvars64.bat is Windows's")
class DeveloperEnvironmentTest(unittest.TestCase):
    def refusal_of(self, batch: str) -> str:
        with tempfile.TemporaryDirectory() as folder:
            lint_proof.write(Path(folder), "VC/Auxiliary/Build/vcvars64.bat", batch)
            with self.assertRaises(Refusal) as refusal:
                toolchain_windows.developer_environment(Path(folder), programs.bare_environment())
        return str(refusal.exception)

    def test_a_batch_file_that_fails_is_refused(self):
        self.assertIn("vcvars64.bat failed", self.refusal_of("@exit /b 1\r\n"))

    def test_a_variable_that_is_read_and_was_not_set_is_refused(self):
        batch = "@set VCToolsVersion=1\r\n@set VCToolsInstallDir=C:\\toolset\\\r\n"
        self.assertIn("vcvars64.bat set no WindowsSDKVersion:", self.refusal_of(batch))

    def test_every_variable_that_is_missing_is_named(self):
        self.assertIn("vcvars64.bat set no VCToolsVersion, VCToolsInstallDir, WindowsSDKVersion:",
                      self.refusal_of("@rem sets nothing\r\n"))


@windows_only("Windows's roots, paths and junctions")
class RootsTest(unittest.TestCase):
    def test_clang_s_resource_directory_is_held_to_the_roots(self):
        with tempfile.TemporaryDirectory() as folder, mock.patch.object(toolchains, "reported_paths",
                                                                        return_value=[]):
            with self.assertRaisesRegex(Refusal, "outside the allowed roots.*clang"):
                toolchain_windows.check_clang_reports(TOOLCHAIN.clang, TOOLCHAIN.environment, [Path(folder)],
                                               TOOLCHAIN.installation)

    def test_the_roots_gain_the_pinned_install_alone_and_not_its_parent(self):
        roots = toolchain_windows.allowed_roots(TOOLCHAIN.installation)
        self.assertIn(hosts.host_api.WINDOWS_LLVM, roots)
        self.assertNotIn(hosts.host_api.WINDOWS_LLVM.parent, roots)
        self.assertFalse(programs.is_inside(hosts.host_api.WINDOWS_LLVM.parent / "other", roots))

    def test_a_path_inside_another_llvm_is_refused_as_text_alone_whatever_its_spelling(self):
        windows = [str(TOOLCHAIN.installation / hosts.host_api.VISUAL_STUDIO_LLVM)]
        slashed = windows[0].replace("\\", "/") + "/x64"
        cases = ((windows, str(TOOLCHAIN.installation / "vc" / "tools" / "llvm" / "x64" / "bin")), (windows, slashed),
                 ([toolchains.OTHER_LINUX_LLVM], "/usr/lib/llvm-21/bin/clang"),
                 ([toolchains.OTHER_LINUX_LLVM], "/usr/lib/llvm-22/lib/clang/22"))
        for others, path in cases:
            with self.subTest(path=path), self.assertRaisesRegex(Refusal, "inside another LLVM"):
                toolchains.refuse_other_llvm(path, others)

    def test_a_path_inside_the_pinned_install_or_beside_another_llvm_is_not_refused(self):
        windows = [str(TOOLCHAIN.installation / hosts.host_api.VISUAL_STUDIO_LLVM)]
        cases = ((windows, r"C:\Toolchains\llvm-22.1.8\bin"),
                 ([toolchains.OTHER_LINUX_LLVM], f"{hosts.LINUX_SIDE.root}/bin/clang"),
                 ([toolchains.OTHER_LINUX_LLVM], "/usr/lib/gcc/x86_64-linux-gnu/15"))
        for others, path in cases:
            with self.subTest(path=path):
                toolchains.refuse_other_llvm(path, others)

    def test_an_msvc_toolset_other_than_the_one_in_use_is_refused_and_the_one_in_use_is_not(self):
        toolset = TOOLCHAIN.installation / "VC" / "Tools" / "MSVC"
        environment = {"VCToolsInstallDir": f"{toolset / '14.44.35207'}\\"}
        toolchain_windows.require_toolset_headers(
            [str(toolset / "14.44.35207" / "include"), str(toolset / "14.44.35207" / "atlmfc" / "include"),
             r"C:\Windows Kits\10\include\ucrt", str(TOOLCHAIN.installation / hosts.host_api.VISUAL_STUDIO_LLVM)],
            environment)
        for other in (toolset / "14.43.34808" / "include", toolset / "14.43.34808" / "atlmfc" / "include"):
            with self.subTest(other=other), self.assertRaisesRegex(Refusal, "other than VCToolsInstallDir"):
                toolchain_windows.require_toolset_headers([str(other)], environment)

    def test_a_link_spelt_outside_a_toolset_that_leads_into_another_is_refused(self):
        with tempfile.TemporaryDirectory() as folder:
            toolset = Path(folder) / "VC" / "Tools" / "MSVC"
            (toolset / "14.43.34808" / "include").mkdir(parents=True)
            (toolset / "14.44.35207").mkdir()
            environment = {"VCToolsInstallDir": f"{toolset / '14.44.35207'}\\"}
            with (junction(Path(folder) / "headers", toolset / "14.43.34808" / "include") as link,
                  self.assertRaisesRegex(Refusal, "other than VCToolsInstallDir")):
                toolchain_windows.require_toolset_headers([str(link)], environment)

    def test_visual_studio_s_llvm_is_dropped_from_each_search_path_and_nothing_else_is_touched(self):
        llvm = TOOLCHAIN.installation / hosts.host_api.VISUAL_STUDIO_LLVM / "x64"
        system = hosts.host_api.SYSTEM32
        built = {"Path": f"{llvm / 'bin'};{system};", "INCLUDE": f"{llvm / 'include'};{system}",
                 "VCINSTALLDIR": str(llvm), "LIB": str(llvm / "lib")}
        self.assertEqual(toolchain_windows.checked_without_other_llvm({}, built, TOOLCHAIN.installation, TOOLCHAIN.roots),
                         {"Path": f"{system};", "INCLUDE": str(system), "VCINSTALLDIR": str(llvm), "LIB": ""})

    def test_an_entry_outside_the_roots_is_refused_before_llvm_filtering_can_resolve_it(self):
        built = {"INCLUDE": f"{hosts.host_api.SYSTEM32};{FOREIGN}"}
        with mock.patch.object(os.path, "realpath", side_effect=str) as resolve, self.assertRaises(Refusal) as refused:
            toolchain_windows.checked_without_other_llvm({}, built, TOOLCHAIN.installation, TOOLCHAIN.roots)
        self.assertIn(FOREIGN, str(refused.exception))
        self.assertNotIn(mock.call(FOREIGN), resolve.call_args_list)

    def test_each_foreign_path_is_refused_in_each_search_path(self):
        foreign = (r"C:\Program Files\Epic Games\UE_5.6\Engine", r"C:\AutoSDK\Win64",
                   r"C:\Program Files\LLVM\bin", r"\mnt\c\tools", ".")
        bare = programs.bare_environment()
        for name, path in itertools.product(toolchain_windows.SEARCH_PATHS, foreign):
            with self.subTest(name=name, path=path), self.assertRaises(Refusal) as refused:
                toolchain_windows.check_search_paths(bare, {name: f"{hosts.host_api.SYSTEM32};{path}"}, TOOLCHAIN.roots)
            self.assertIn(path, str(refused.exception))

    def test_git_is_allowed_for_git_alone(self):
        self.assertFalse(programs.is_inside(hosts.host_api.GIT, TOOLCHAIN.roots))
        self.assertTrue(programs.is_inside(hosts.host_api.GIT, [hosts.host_api.GIT_ROOT]))


if __name__ == "__main__":
    unittest.main()
