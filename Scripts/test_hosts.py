"""Tests for which host this is, and for the records that answer what differs by it. `python Scripts/dev.py tooling` runs
them."""

from __future__ import annotations

import ast
import re
import subprocess
import sys
import unittest
from pathlib import Path

import host_roster
import hosts
import lint_host
import linux_side
from test_support import posix_only, windows_only
from toolchains import REPOSITORY

SCRIPTS = REPOSITORY / "Scripts"
ASKS_THE_PLATFORM = re.compile(r"\bsys\.platform\b|\bos\.name\b|\bplatform\.(system|platform|uname)\b")
WORKSPACE_SIX = {"linux_gcc", "linux_gcc_fma", "linux_gcc_exceptions_rtti", "linux_clang", "linux_clang_fma",
                 "linux_clang_sanitised"}
# What each twin has alone, which is read only where that host is known: the other host's code never reaches it.
WINDOWS_ALONE = {"KERNEL32", "NTDLL", "PROGRAM_FILES", "PROGRAM_FILES_X86", "SYSTEM32", "WINDOWS", "WINDOWS_LLVM", "WSL"}
POSIX_ALONE = {"share_lock"}


def top_level_names(path: Path) -> set[str]:
    """What a module defines, read from its text: neither host can import the other's twin."""
    names: set[str] = set()
    for node in ast.parse(path.read_text(encoding="utf-8")).body:
        if isinstance(node, (ast.FunctionDef, ast.ClassDef)):
            names.add(node.name)
        elif isinstance(node, ast.Assign):
            names.update(target.id for target in node.targets if isinstance(target, ast.Name))
    return names


def names_read_of_the_twin() -> set[str]:
    return {name for path in SCRIPTS.glob("*.py")
            for name in re.findall(r"\bhost_api\.(\w+)", path.read_text(encoding="utf-8"))}


class OneAskerTest(unittest.TestCase):
    def test_the_host_is_what_the_system_says(self):
        self.assertEqual(hosts.IS_WINDOWS, sys.platform == "win32")

    def test_no_other_module_asks_which_host_this_is(self):
        askers = [path.name for path in sorted(SCRIPTS.glob("*.py"))
                  if path.name not in ("hosts.py", Path(__file__).name)
                  and ASKS_THE_PLATFORM.search(path.read_text(encoding="utf-8"))]
        self.assertEqual(askers, [])

    @posix_only("only this host can show that Windows's modules stay unloaded")
    def test_importing_the_command_here_loads_nothing_of_windows(self):
        code = ("import sys; sys.path.insert(0, sys.argv[1]); import dev, ctypes; "
                "print('windows_api' in sys.modules, 'toolchain_windows' in sys.modules, 'msvcrt' in sys.modules, "
                "hasattr(ctypes, 'WinDLL'))")
        done = subprocess.run([sys.executable, "-B", "-c", code, str(SCRIPTS)], capture_output=True, text=True,
                              check=True)
        self.assertEqual(done.stdout.split(), ["False", "False", "False", "False"])


class TwinNamesTest(unittest.TestCase):
    """Neither host can import the other's twin, so a name added to one would otherwise fail only when the other runs."""

    def test_every_name_read_of_the_twin_is_in_both_unless_it_is_declared_to_be_one_host_s_alone(self):
        windows = top_level_names(SCRIPTS / "windows_api.py")
        posix = top_level_names(SCRIPTS / "posix_api.py")
        read = names_read_of_the_twin()
        self.assertEqual(read - WINDOWS_ALONE - POSIX_ALONE - windows, set())
        self.assertEqual(read - WINDOWS_ALONE - POSIX_ALONE - posix, set())
        self.assertLessEqual(WINDOWS_ALONE, windows)
        self.assertLessEqual(POSIX_ALONE, posix)

    def test_the_names_the_two_are_asked_for_are_the_ones_a_reader_expects(self):
        self.assertLessEqual({"bare_environment", "creation_time", "job_object", "linux_path", "profile_directory",
                              "short_name", "start_in_job", "stop_job", "stop_on_interrupt", "take_lock", "free_lock",
                              "GIT", "NODE"}, names_read_of_the_twin() | {"GIT", "NODE"})


class RosterTest(unittest.TestCase):
    def test_windows_runs_every_preset_and_keeps_its_closing_and_reference_presets(self):
        roster = host_roster.WINDOWS
        self.assertEqual(roster.presets, host_roster.PRESETS)
        self.assertEqual(roster.closing, ("windows_clang_sanitised", "windows_msvc", "linux_gcc_fma"))
        self.assertEqual(roster.reference, "windows_msvc")
        self.assertEqual(roster.viewer, "windows_viewer")
        self.assertEqual(set(roster.refused_operations), {"provision"})

    def test_the_workspace_runs_six_and_closes_on_three_of_them(self):
        roster = host_roster.WORKSPACE
        self.assertEqual(set(roster.presets), WORKSPACE_SIX)
        self.assertEqual(set(roster.closing), {"linux_clang_sanitised", "linux_gcc", "linux_gcc_fma"})
        self.assertEqual(roster.reference, "linux_gcc")
        self.assertEqual(roster.viewer, "linux_viewer")
        self.assertEqual(set(roster.refused_operations), {"gate"})

    def test_each_host_s_presets_are_among_the_fifteen_and_its_viewer_is_not(self):
        self.assertEqual(len(host_roster.PRESETS), 15)
        for roster in (host_roster.WINDOWS, host_roster.WORKSPACE):
            self.assertLessEqual({*roster.presets, *roster.closing, roster.reference}, set(host_roster.PRESETS))
            self.assertNotIn(roster.viewer, host_roster.PRESETS)

    @windows_only("the record this host chooses")
    def test_windows_chooses_its_own_records(self):
        self.assertIs(hosts.ROSTER, host_roster.WINDOWS)
        self.assertIs(hosts.LINUX_SIDE, linux_side.THROUGH_WSL)
        self.assertIs(hosts.LINT, lint_host.WINDOWS)

    @posix_only("the record this host chooses")
    def test_this_host_chooses_its_own_records(self):
        self.assertIs(hosts.ROSTER, host_roster.WORKSPACE)
        self.assertEqual(hosts.LINUX_SIDE, linux_side.provisioned(hosts.PROVISIONED_ROOT))
        self.assertEqual(hosts.LINT, lint_host.provisioned(hosts.PROVISIONED_ROOT))


class LinuxSideTest(unittest.TestCase):
    ROOT = Path("/home/a/.local/share/skeleton-solver/toolchain")

    def test_wsl_keeps_its_pinned_root_its_three_variables_and_no_gcc_pin(self):
        side = linux_side.THROUGH_WSL
        self.assertEqual(side.root, "/usr/local/lib/llvm-22.1.8")
        self.assertEqual(side.gcc_bin, "/usr/bin")
        self.assertEqual(side.clang_version, "22.1.8")
        self.assertIsNone(side.gcc_version)
        self.assertEqual(side.clang_targets, ("x86_64-linux-gnu", "aarch64-linux-gnu"))
        self.assertEqual(list(side.environment), ["PATH", "LANG", "TMPDIR"])
        self.assertEqual((side.tool_roots, side.compiler_roots), (("/usr",), ("/usr",)))
        self.assertEqual((side.configuration_roots, side.window_variables), ((), ()))

    def test_the_provisioned_side_holds_each_tool_to_its_own_root_and_pin(self):
        side = linux_side.provisioned(self.ROOT)
        root = self.ROOT.as_posix()
        self.assertEqual((side.root, side.gcc_bin), (root, f"{root}/bin"))
        self.assertEqual((side.clang_version, side.gcc_version), ("22.1.5", "15.2.0"))
        self.assertEqual(side.clang_targets, ("x86_64-conda-linux-gnu",))
        self.assertEqual(side.tool("clang++"), f"{root}/bin/clang++")
        self.assertEqual(side.environment["PATH"], f"{root}/bin:{linux_side.SEARCH_PATH}")
        self.assertEqual(side.configuration_roots, (self.ROOT,))

    def test_a_cached_host_tool_may_lie_under_usr_and_the_compiler_s_reports_may_not(self):
        side = linux_side.provisioned(self.ROOT)
        self.assertIn("/usr", side.tool_roots)
        self.assertEqual(side.compiler_roots, (self.ROOT.as_posix(),))


class LintHostTest(unittest.TestCase):
    ROOT = Path("/home/a/toolchain")

    def test_windows_reads_its_two_targets_with_no_flag_of_their_own_and_what_a_build_fetched(self):
        lint = lint_host.WINDOWS
        self.assertEqual(lint.targets, ("x86_64-pc-windows-msvc", "aarch64-pc-windows-msvc"))
        self.assertEqual(set(lint.target_flags.values()), {()})
        self.assertEqual(lint.window_sources.sdl, Path("build/windows_viewer/_deps/sdl3-src"))
        self.assertEqual(lint.window_sources.imgui, Path("build/windows_viewer/_deps/imgui-src"))
        self.assertIsNone(lint.window_sources.provisioned_at)
        self.assertFalse(lint.applies_linux_only_waivers)

    def test_a_linux_host_reads_each_target_against_its_provisioned_sysroot_and_gcc(self):
        lint = lint_host.provisioned(self.ROOT)
        self.assertEqual(lint.targets, ("x86_64-linux-gnu", "aarch64-linux-gnu"))
        self.assertEqual(lint.target_flags["aarch64-linux-gnu"],
                         ("--sysroot=/home/a/toolchain/aarch64-conda-linux-gnu/sysroot",
                          "--gcc-install-dir=/home/a/toolchain/lib/gcc/aarch64-conda-linux-gnu/15.2.0"))
        self.assertEqual(lint.window_sources.provisioned_at, self.ROOT)
        self.assertTrue(lint.applies_linux_only_waivers)


if __name__ == "__main__":
    unittest.main()
