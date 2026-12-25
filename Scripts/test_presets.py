"""Tests of what the tree's own preset and test files say, with CMake run on the suite runner: no C++ is built here.
`python Scripts/dev.py tooling` runs them.
"""

from __future__ import annotations

import json
import re
import sys
import time
import unittest
from pathlib import Path

import builds
import cmake_cache
import hosts
import gate_check_cmake
import gate_hosts
import lint_files
import lint_tidy
import pin_checks
import programs
import sessions
import toolchains
from test_support import ScratchDirectory, resolved_toolchain, windows_only
from toolchain_layout import IMGUI_SOURCE, SDL_SOURCE, TOOLCHAIN_VARIABLE
from toolchains import REPOSITORY

TESTS = REPOSITORY / "tests"
# A program that reports a passing test and then never ends, so that only the limit keeps its report from publication.
HANGING_PROGRAM = """import pathlib, time
report = '<testsuites><testsuite><testcase name="one" result="completed"/></testsuite></testsuites>'
pathlib.Path(__file__).with_name("report.xml.pending").write_text(report)
time.sleep(60)
"""


def declared_presets() -> dict[str, dict]:
    document = json.loads((REPOSITORY / "CMakePresets.json").read_text(encoding="utf-8"))
    return {preset["name"]: preset for preset in document["configurePresets"]}


class ArmPresetTest(unittest.TestCase):
    def test_the_arm64_preset_names_the_emulator_that_runs_what_it_builds(self):
        emulator = declared_presets()["arm64"]["cacheVariables"]["CMAKE_CROSSCOMPILING_EMULATOR"]
        self.assertEqual(emulator.split(";"), list(builds.ARM_EMULATOR))


def cache_variables(presets: dict[str, dict], name: str) -> dict[str, str]:
    """A preset's cache variables as CMake merges them: its own over what it inherits, an earlier parent over a later."""
    preset = presets[name]
    merged: dict[str, str] = {}
    inherits = preset.get("inherits", [])
    for parent in reversed([inherits] if isinstance(inherits, str) else inherits):
        merged |= cache_variables(presets, parent)
    for variable, value in preset.get("cacheVariables", {}).items():
        merged[variable] = value["value"] if isinstance(value, dict) else value
    return merged


class ReconfigureTest(ScratchDirectory):
    def test_what_a_reconfigure_writes_over_the_cache_passes_the_reach_check(self):
        """CMake writes each of a preset's cache variables into an existing cache as it is written, as `-D` does."""
        presets = declared_presets()
        toolchain = resolved_toolchain()
        for name in (*hosts.ROSTER.presets, hosts.ROSTER.viewer):
            with self.subTest(preset=name):
                session = sessions.Session(name, toolchain)
                given = toolchain.environment | builds.cmake_variables(session)
                variables = cache_variables(presets, name)
                lines = "".join(f"{variable}:UNINITIALIZED={value}\n" for variable, value in variables.items())
                written = re.sub(r"\$env\{(\w+)\}", lambda found: given[found[1]], lines)
                tools = cmake_cache.cached_tools(self.write("CMakeCache.txt", written))
                self.assertIn("CMAKE_CXX_COMPILER", [tool.name for tool in tools])
                compiler = {tool.name: tool.value for tool in tools}["CMAKE_CXX_COMPILER"]
                if sessions.is_clang(session):
                    self.assertEqual(compiler, pin_checks.expected_compiler(session))
                for tool in tools:
                    pin_checks.require_cached_path(session, tool.name, tool.value)
                    if not sessions.is_linux(session):
                        self.assertTrue(Path(tool.value).is_file(), tool.value)


class PresetFileTest(unittest.TestCase):
    def presets(self) -> dict[str, dict]:
        return declared_presets()

    def test_the_gcc_presets_read_the_compiler_s_root_from_the_variable(self):
        self.assertEqual(self.presets()["gcc"]["cacheVariables"]["CMAKE_CXX_COMPILER"],
                         f"$env{{{toolchains.GCC_VARIABLE}}}/g++")

    def test_the_linux_viewer_inherits_linux_gcc_and_builds_the_provisioned_sources_over_x11_alone(self):
        viewer = self.presets()["linux_viewer"]
        self.assertEqual(viewer["inherits"], "linux_gcc")
        variables = viewer["cacheVariables"]
        for option in ("SDL_WAYLAND", "SDL_KMSDRM", "SDL_LIBTHAI", "SDL_LIBURING"):
            self.assertEqual(variables[option]["value"], "OFF", option)
        self.assertEqual(variables["SKELETON_SOLVER_VIEWER"]["value"], "ON")
        root = f"$env{{{TOOLCHAIN_VARIABLE}}}"
        self.assertEqual(variables["CMAKE_PREFIX_PATH"], root)
        self.assertEqual(variables["FETCHCONTENT_SOURCE_DIR_SDL3"], f"{root}/{SDL_SOURCE.as_posix()}")
        self.assertEqual(variables["FETCHCONTENT_SOURCE_DIR_IMGUI"], f"{root}/{IMGUI_SOURCE.as_posix()}")


class ClangPresetTest(unittest.TestCase):
    def test_the_eight_clang_presets_take_the_hosts_pinned_root_and_no_other_llvm_is_named(self):
        presets = declared_presets()
        variable = f"$env{{{toolchains.LLVM_VARIABLE}}}"
        self.assertLessEqual({"windows_llvm", "linux_llvm"}, set(presets))
        self.assertFalse({"vs_clang", "clang"} & set(presets))
        for name in hosts.PRESETS:
            with self.subTest(preset=name):
                compiler = cache_variables(presets, name)["CMAKE_CXX_COMPILER"]
                self.assertNotRegex(compiler, r"Tools/Llvm|/usr/bin/clang|Program Files/LLVM")
                if sessions.is_clang(sessions.Session(name, None)):
                    self.assertTrue(compiler.startswith(variable), compiler)


class ViewerPresetTest(unittest.TestCase):
    THIRD_PARTY = "demo/third_party/CMakeLists.txt"
    OPTION = "SKELETON_SOLVER_VIEWER"

    def commands(self, relative: str) -> list[gate_check_cmake.Command]:
        return gate_check_cmake.cmake_commands(lint_files.read_source(REPOSITORY / relative))

    def test_the_viewer_preset_adds_the_option_and_a_c_compiler_to_the_msvc_preset_and_nothing_else(self):
        presets = declared_presets()
        self.assertEqual(presets["windows_viewer"]["inherits"], "windows_msvc")
        added = {variable: value for variable, value in cache_variables(presets, "windows_viewer").items()
                 if cache_variables(presets, "windows_msvc").get(variable) != value}
        self.assertEqual(added, {"CMAKE_C_COMPILER": "$env{VCToolsInstallDir}bin/Hostx64/x64/cl.exe",
                                 self.OPTION: "ON"})

    def test_the_fifteen_presets_set_neither_the_option_nor_a_c_compiler_and_each_host_has_a_viewer_beside_them(self):
        presets = declared_presets()
        visible = sorted(name for name, preset in presets.items() if not preset.get("hidden"))
        self.assertEqual(visible, sorted([*hosts.PRESETS, "windows_viewer", "linux_viewer"]))
        for name in hosts.PRESETS:
            with self.subTest(preset=name):
                self.assertTrue({self.OPTION, "CMAKE_C_COMPILER"}.isdisjoint(cache_variables(presets, name)))

    def test_the_root_adds_the_third_party_directory_inside_the_option_before_the_mode_and_the_warnings(self):
        """Options of a directory reach the targets made after them, so what the root does first decides."""
        commands = self.commands("CMakeLists.txt")
        names = [each.name for each in commands]
        option = next(each for each in commands if each.name == "option" and each.arguments[0].text == self.OPTION)
        self.assertEqual(option.arguments[-1].text, "OFF")
        opened = next(index for index, each in enumerate(commands)
                      if each.name == "if" and each.arguments and each.arguments[0].text == self.OPTION)
        added = opened + 1
        self.assertEqual((names[added], names[added + 1]), ("add_subdirectory", "endif"))
        self.assertEqual(commands[added].arguments[0].text, "demo/third_party")
        self.assertEqual([each.arguments[0].text for each in commands if each.name == "add_subdirectory"
                          and each.arguments[0].text.startswith("demo/third")], ["demo/third_party"])
        applied = [index for index, name in enumerate(names) if name == "skeleton_solver_apply_build_mode"]
        self.assertGreater(applied[-1], added)
        options = ("add_compile_options", "add_link_options")
        last_function_end = len(names) - 1 - names[::-1].index("endfunction")
        outside_functions = [index for index, name in enumerate(names)
                             if name in options and index > last_function_end]
        self.assertTrue(outside_functions)
        self.assertLess(added, min(outside_functions))
        self.assertTrue(set(options).isdisjoint(each.name for each in self.commands(self.THIRD_PARTY)))

    def test_each_pin_is_the_specs_url_and_hash_held_in_the_downloads_directory(self):
        declared = {each.arguments[0].text: [argument.text for argument in each.arguments[1:]]
                    for each in self.commands(self.THIRD_PARTY) if each.name == "fetchcontent_declare"}
        self.assertEqual(declared, {
            "sdl3": ["URL", "https://github.com/libsdl-org/SDL/releases/download/release-3.4.22/SDL3-3.4.22.tar.gz",
                     "URL_HASH", "SHA256=60311d7eb782ba4db8dcf29c01c25e04071973a464a31dd96016dcdbe3ec9427",
                     "DOWNLOAD_DIR", "${downloads}"],
            "imgui": ["URL", "https://github.com/ocornut/imgui/archive/refs/tags/v1.93.1.tar.gz",
                      "URL_HASH", "SHA256=ab054563b427b32d3096a1bd975813d355aaabecfeb537f13cfda9d1dedfe2af",
                      "DOWNLOAD_NAME", "imgui-1.93.1.tar.gz", "DOWNLOAD_DIR", "${downloads}"],
        })
        sets = [[argument.text for argument in each.arguments] for each in self.commands(self.THIRD_PARTY)
                if each.name == "set"]
        self.assertIn(["downloads", "${CMAKE_SOURCE_DIR}/build/downloads"], sets)

    def test_sdls_include_directories_are_marked_system_on_the_target_that_carries_them(self):
        commands = self.commands(self.THIRD_PARTY)
        words = [(each.name, [argument.text for argument in each.arguments]) for each in commands]
        self.assertIn(("get_target_property", ["sdl_include_directories", "SDL3_Headers",
                                               "INTERFACE_INCLUDE_DIRECTORIES"]), words)
        self.assertIn(("set_property", ["TARGET", "SDL3_Headers", "APPEND", "PROPERTY",
                                        "INTERFACE_SYSTEM_INCLUDE_DIRECTORIES", "${sdl_include_directories}"]), words)

    def test_only_the_two_pins_are_fetched_and_no_system_copy_or_vendored_tree_is_used(self):
        names = [each.name for each in self.commands(self.THIRD_PARTY)]
        self.assertEqual(names.count("fetchcontent_declare"), 2)
        self.assertEqual(names.count("fetchcontent_makeavailable"), 1)
        self.assertTrue({"find_package", "fetchcontent_populate", "add_subdirectory", "install"}.isdisjoint(names))

    def test_sdl_is_static_and_trimmed_and_imgui_has_its_two_definitions(self):
        commands = self.commands(self.THIRD_PARTY)
        trimmed = [argument.text for each in commands if each.name == "foreach" for argument in each.arguments]
        options_at = trimmed.index("ITEMS") + 1  # past the loop's variable and `IN ITEMS`
        self.assertEqual(trimmed[options_at:], [
            "SDL_SHARED", "SDL_TEST_LIBRARY", "SDL_TESTS", "SDL_EXAMPLES", "SDL_INSTALL", "SDL_AUDIO", "SDL_CAMERA",
            "SDL_GPU", "SDL_HAPTIC", "SDL_HIDAPI", "SDL_JOYSTICK", "SDL_POWER", "SDL_SENSOR",
            "SDL_SYSTEM_ICONV"])
        sets = [[argument.text for argument in each.arguments] for each in commands if each.name == "set"]
        self.assertIn(["SDL_STATIC", "ON"], sets)
        definitions = [[argument.text for argument in each.arguments] for each in commands
                       if each.name == "target_compile_definitions" and each.arguments[1].text == "PUBLIC"]
        self.assertEqual(definitions, [["skeleton_solver_imgui", "PUBLIC", *lint_tidy.WINDOW_DEFINITIONS]])


@windows_only("the runtime it deploys is Windows's, and it runs Visual Studio's CMake")
class SanitizerRuntimeTest(ScratchDirectory):
    DEPLOY = "skeleton_solver_deploy_sanitizer_runtime"
    RUNTIME = Path("lib") / "windows" / "clang_rt.asan_dynamic-x86_64.dll"
    PROJECT = """cmake_minimum_required(VERSION 3.24)
project(scratch LANGUAGES NONE)
include("{module}")
{find}
{targets}
"""
    TARGET = "add_custom_target({name})\n" + DEPLOY + "({name})\n"
    CONTENT = "the runtime"
    MARK_COPY = """import os, pathlib, sys
copy = pathlib.Path(sys.argv[1])
stamp = copy.stat()
copy.write_bytes(copy.read_bytes().upper())
os.utime(copy, ns=(stamp.st_atime_ns, stamp.st_mtime_ns))
"""

    def test_every_executable_target_deploys_the_sanitizer_runtime_for_itself(self):
        """A later executable that skips the call would fail to start in the sanitised Windows clang build."""
        listed = lint_files.listed_files(REPOSITORY)
        # The vendor host is a host of solver/ alone, which the gate never builds sanitised.
        for relative in set(gate_check_cmake.cmake_files(listed)) - {f"{gate_hosts.HOST_SOURCES}/CMakeLists.txt"}:
            commands = gate_check_cmake.cmake_commands(lint_files.read_source(REPOSITORY / relative))
            executables = sorted(each.arguments[0].text for each in commands if each.name == "add_executable")
            deployed = sorted(each.arguments[0].text for each in commands if each.name == self.DEPLOY)
            with self.subTest(relative=relative):
                self.assertEqual(deployed, executables)

    def configure_scratch(self, resource_directory: str | None, between_targets: str = "") -> sessions.Done:
        """A project whose targets, in one directory, deploy the runtime found under the scratch directory of that
        name, or find none where it is None, configured by CMake alone."""
        find = "" if resource_directory is None else (
            f'skeleton_solver_find_sanitizer_runtime("{(self.root / resource_directory).as_posix()}")')
        module = (REPOSITORY / "cmake" / "sanitizer_runtime.cmake").as_posix()
        declared = self.TARGET.format(name="first") + between_targets + self.TARGET.format(name="second")
        self.write("project/CMakeLists.txt", self.PROJECT.format(module=module, find=find, targets=declared))
        installation = resolved_toolchain().installation
        ninja = installation / builds.NINJA_DIRECTORY / "ninja.exe"
        command = [installation / builds.CMAKE_BIN / "cmake.exe", "-S", self.root / "project", "-B",
                   self.root / "build", "-G", "Ninja", f"-DCMAKE_MAKE_PROGRAM={ninja.as_posix()}"]
        return programs.run(command, programs.bare_environment(), seconds=120)

    def configured(self, resource_directory: str | None, between_targets: str = "") -> list[Path]:
        if resource_directory is not None:
            self.write(f"{resource_directory}/{self.RUNTIME.as_posix()}", self.CONTENT)
        done = self.configure_scratch(resource_directory, between_targets)
        self.assertEqual(done.returncode, 0, programs.text_of(done.stderr))
        return list((self.root / "build").glob("*.dll"))

    def test_two_targets_of_one_directory_leave_one_correct_copy(self):
        (copy,) = self.configured("compiler")
        self.assertEqual((copy.name, copy.read_bytes()), (self.RUNTIME.name, self.CONTENT.encode()))

    def test_a_second_target_of_one_directory_does_not_copy_again(self):
        # Keep the first copy's size and timestamp so a rewrite alone would erase the marker.
        marker = self.write("mark.py", self.MARK_COPY)
        destination = self.root / "build" / self.RUNTIME.name
        between = (f'execute_process(COMMAND "{Path(sys.executable).as_posix()}" "{marker.as_posix()}" '
                   f'"{destination.as_posix()}" COMMAND_ERROR_IS_FATAL ANY)\n')
        (copy,) = self.configured("compiler", between)
        self.assertEqual(copy.read_bytes(), self.CONTENT.encode().upper())

    def test_a_build_that_found_no_runtime_deploys_none(self):
        self.assertEqual(self.configured(None), [])

    def test_configure_fails_where_the_compiler_has_no_runtime(self):
        done = self.configure_scratch("compiler")
        self.assertNotEqual(done.returncode, 0)
        missing = (self.root / "compiler" / self.RUNTIME).as_posix()
        self.assertIn(f"the compiler has no {missing}", " ".join(programs.text_of(done.stderr).split()))


class SuiteRunnerTest(ScratchDirectory):
    def test_a_program_that_runs_past_the_limit_is_stopped_and_publishes_no_report(self):
        cmake = (resolved_toolchain().installation / builds.CMAKE_BIN / "cmake.exe" if hosts.IS_WINDOWS
                 else sessions.host_tool("cmake"))
        self.write("hang.py", HANGING_PROGRAM)
        report = self.root / "report.xml"
        command = [cmake, "-DEXECUTABLE=unused", "-DSUITE=skeleton.suite", f"-DREPORT={report.as_posix()}",
                   f"-DEMULATOR={sys.executable}|{(self.root / 'hang.py').as_posix()}", "-DSUITE_SECONDS=5",
                   "-P", TESTS / "run_suite.cmake"]
        started = time.perf_counter()
        done = programs.run(command, programs.bare_environment(), seconds=120)
        self.assertLess(time.perf_counter() - started, 50)
        self.assertNotEqual(done.returncode, 0)
        self.assertIn("report published: FALSE", " ".join(programs.text_of(done.stderr).split()))
        self.assertEqual(sorted(path.name for path in self.root.iterdir()), ["hang.py"])

    def test_the_runner_s_limit_is_under_the_one_ctest_holds_it_to(self):
        lists = (TESTS / "CMakeLists.txt").read_text(encoding="utf-8")
        limits = {name: int(seconds) for name, seconds in re.findall(r"set\((suite_\w+_seconds) (\d+)\)", lists)}
        self.assertLess(limits["suite_program_seconds"], limits["suite_ctest_seconds"])
        self.assertIn("${suite_program_seconds} ${suite_ctest_seconds})", lists)
        register = (TESTS / "register_suites.cmake").read_text(encoding="utf-8")
        self.assertIn('"-DSUITE_SECONDS=${program_seconds}"', register)
        self.assertIn("PROPERTIES TIMEOUT ${ctest_seconds})", register)


if __name__ == "__main__":
    unittest.main()
