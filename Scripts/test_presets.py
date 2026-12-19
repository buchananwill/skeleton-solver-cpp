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
import gate_checks
import lint_files
import pin_checks
import programs
import sessions
import toolchains
from test_support import ScratchDirectory, resolved_toolchain
from toolchains import REPOSITORY

TESTS = REPOSITORY / "tests"
# A program that reports a passing test and then never ends, so that only the limit keeps its report from publication.
HANGING_PROGRAM = """import pathlib, time
report = '<testsuites><testsuite><testcase name="one" result="completed"/></testsuite></testsuites>'
pathlib.Path(__file__).with_name("report.xml.pending").write_text(report)
time.sleep(60)
"""


class ArmPresetTest(unittest.TestCase):
    def test_the_arm64_preset_names_the_emulator_that_runs_what_it_builds(self):
        presets = json.loads((REPOSITORY / "CMakePresets.json").read_text(encoding="utf-8"))["configurePresets"]
        (arm64,) = [preset for preset in presets if preset["name"] == "arm64"]
        emulator = arm64["cacheVariables"]["CMAKE_CROSSCOMPILING_EMULATOR"]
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
        document = json.loads((REPOSITORY / "CMakePresets.json").read_text(encoding="utf-8"))
        presets = {preset["name"]: preset for preset in document["configurePresets"]}
        toolchain = resolved_toolchain()
        for name in builds.PRESETS:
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


class ClangPresetTest(unittest.TestCase):
    def test_the_eight_clang_presets_take_the_hosts_pinned_root_and_no_other_llvm_is_named(self):
        document = json.loads((REPOSITORY / "CMakePresets.json").read_text(encoding="utf-8"))
        presets = {preset["name"]: preset for preset in document["configurePresets"]}
        variable = f"$env{{{toolchains.LLVM_VARIABLE}}}"
        self.assertLessEqual({"windows_llvm", "linux_llvm"}, set(presets))
        self.assertFalse({"vs_clang", "clang"} & set(presets))
        for name in builds.PRESETS:
            with self.subTest(preset=name):
                compiler = cache_variables(presets, name)["CMAKE_CXX_COMPILER"]
                self.assertNotRegex(compiler, r"Tools/Llvm|/usr/bin/clang|Program Files/LLVM")
                if sessions.is_clang(sessions.Session(name, None)):
                    self.assertTrue(compiler.startswith(variable), compiler)


def declared_presets() -> dict[str, dict]:
    document = json.loads((REPOSITORY / "CMakePresets.json").read_text(encoding="utf-8"))
    return {preset["name"]: preset for preset in document["configurePresets"]}


class ViewerPresetTest(unittest.TestCase):
    THIRD_PARTY = "demo/third_party/CMakeLists.txt"
    OPTION = "SKELETON_SOLVER_VIEWER"

    def commands(self, relative: str) -> list[gate_checks.Command]:
        return gate_checks.cmake_commands(lint_files.read_source(REPOSITORY / relative))

    def test_the_viewer_preset_adds_the_option_and_a_c_compiler_to_the_msvc_preset_and_nothing_else(self):
        presets = declared_presets()
        self.assertEqual(presets[builds.VIEWER_PRESET]["inherits"], "windows_msvc")
        added = {variable: value for variable, value in cache_variables(presets, builds.VIEWER_PRESET).items()
                 if cache_variables(presets, "windows_msvc").get(variable) != value}
        self.assertEqual(added, {"CMAKE_C_COMPILER": "cl", self.OPTION: "ON"})

    def test_the_fifteen_presets_set_neither_the_option_nor_a_c_compiler_and_the_viewer_is_the_sixteenth(self):
        presets = declared_presets()
        visible = sorted(name for name, preset in presets.items() if not preset.get("hidden"))
        self.assertEqual(visible, sorted([*builds.PRESETS, builds.VIEWER_PRESET]))
        for name in builds.PRESETS:
            with self.subTest(preset=name):
                self.assertTrue({self.OPTION, "CMAKE_C_COMPILER"}.isdisjoint(cache_variables(presets, name)))

    def test_the_root_adds_the_third_party_directory_only_inside_the_option_and_before_the_build_mode(self):
        commands = self.commands("CMakeLists.txt")
        names = [each.name for each in commands]
        option = next(each for each in commands if each.name == "option" and each.arguments[0].text == self.OPTION)
        self.assertEqual(option.arguments[-1].text, "OFF")
        opened = next(index for index, each in enumerate(commands)
                      if each.name == "if" and each.arguments and each.arguments[0].text == self.OPTION)
        self.assertEqual(commands[opened + 1].name, "add_subdirectory")
        self.assertEqual(commands[opened + 1].arguments[0].text, "demo/third_party")
        self.assertEqual(names[opened + 2], "endif")
        applied = [index for index, each in enumerate(commands) if each.name == "skeleton_solver_apply_build_mode"]
        self.assertGreater(applied[-1], opened + 2)
        self.assertEqual([each.arguments[0].text for each in commands if each.name == "add_subdirectory"
                          and each.arguments[0].text.startswith("demo/third")], ["demo/third_party"])

    def test_each_pin_is_a_url_with_a_sha256_held_in_the_downloads_directory(self):
        declared = {each.arguments[0].text: [argument.text for argument in each.arguments[1:]]
                    for each in self.commands(self.THIRD_PARTY) if each.name == "fetchcontent_declare"}
        self.assertEqual(sorted(declared), ["imgui", "sdl3"])
        for name, arguments in declared.items():
            with self.subTest(name=name):
                url = arguments[arguments.index("URL") + 1]
                self.assertRegex(url, r"^https://github\.com/(libsdl-org/SDL|ocornut/imgui)/\S+\.tar\.gz$")
                self.assertRegex(arguments[arguments.index("URL_HASH") + 1], r"^SHA256=[0-9a-f]{64}$")
                self.assertEqual(arguments[arguments.index("DOWNLOAD_DIR") + 1], "${CMAKE_SOURCE_DIR}/build/downloads")

    def test_only_the_two_pins_are_fetched_and_no_system_copy_or_vendored_tree_is_used(self):
        names = [each.name for each in self.commands(self.THIRD_PARTY)]
        self.assertEqual(names.count("fetchcontent_declare"), 2)
        self.assertEqual(names.count("fetchcontent_makeavailable"), 1)
        self.assertTrue({"find_package", "fetchcontent_populate", "add_subdirectory", "install"}.isdisjoint(names))

    def test_sdl_is_static_and_trimmed_and_imgui_has_its_two_definitions(self):
        commands = self.commands(self.THIRD_PARTY)
        trimmed = [argument.text for each in commands if each.name == "foreach" for argument in each.arguments]
        self.assertEqual(trimmed[3:], ["SDL_SHARED", "SDL_TEST_LIBRARY", "SDL_TESTS", "SDL_EXAMPLES", "SDL_INSTALL",
                                       "SDL_AUDIO", "SDL_CAMERA", "SDL_GPU", "SDL_HAPTIC", "SDL_HIDAPI",
                                       "SDL_JOYSTICK", "SDL_POWER", "SDL_SENSOR"])
        sets = [[argument.text for argument in each.arguments] for each in commands if each.name == "set"]
        self.assertIn(["SDL_STATIC", "ON"], sets)
        definitions = [[argument.text for argument in each.arguments] for each in commands
                       if each.name == "target_compile_definitions" and each.arguments[1].text == "PUBLIC"]
        self.assertEqual(definitions, [["skeleton_solver_imgui", "PUBLIC", "IMGUI_DISABLE_OBSOLETE_FUNCTIONS",
                                        "IMGUI_DISABLE_DEFAULT_FONT_BITMAP"]])

    def test_the_two_third_party_targets_inherit_neither_the_warnings_nor_the_mode_header(self):
        """Options of a directory reach the targets made after them, so what the root does first decides."""
        root = self.commands("CMakeLists.txt")
        names = [each.name for each in root]
        added = names.index("add_subdirectory")
        self.assertEqual(root[added].arguments[0].text, "demo/third_party")
        options = ("add_compile_options", "add_link_options")
        last_function_end = len(names) - 1 - names[::-1].index("endfunction")
        after_the_mode_function = [index for index, name in enumerate(names)
                                   if name in options and index > last_function_end]
        self.assertTrue(after_the_mode_function)
        self.assertLess(added, min(after_the_mode_function))
        self.assertTrue(set(options).isdisjoint(each.name for each in self.commands(self.THIRD_PARTY)))


class SanitizerRuntimeTest(ScratchDirectory):
    DEPLOY = "skeleton_solver_deploy_sanitizer_runtime"
    RUNTIME = Path("lib") / "windows" / "clang_rt.asan_dynamic-x86_64.dll"
    PROJECT = """cmake_minimum_required(VERSION 3.24)
project(scratch LANGUAGES NONE)
include("{module}")
{find}
add_custom_target(first)
add_custom_target(second)
skeleton_solver_deploy_sanitizer_runtime(first)
skeleton_solver_deploy_sanitizer_runtime(second)
"""

    def test_every_executable_target_deploys_the_sanitizer_runtime_for_itself(self):
        """A later executable that skips the call would fail to start in the sanitised Windows clang build."""
        listed = lint_files.listed_files(REPOSITORY)
        for relative in gate_checks.cmake_files(listed):
            commands = gate_checks.cmake_commands(lint_files.read_source(REPOSITORY / relative))
            executables = sorted(each.arguments[0].text for each in commands if each.name == "add_executable")
            deployed = sorted(each.arguments[0].text for each in commands if each.name == self.DEPLOY)
            with self.subTest(relative=relative):
                self.assertEqual(deployed, executables)

    def configure_scratch(self, resource_directory: Path | None) -> sessions.Done:
        """A project of two targets in one directory that deploy the runtime found under the resource directory, or
        find none where it is None, configured by CMake alone."""
        find = "" if resource_directory is None else (
            f'skeleton_solver_find_sanitizer_runtime("{resource_directory.as_posix()}")')
        module = (REPOSITORY / "cmake" / "sanitizer_runtime.cmake").as_posix()
        self.write("project/CMakeLists.txt", self.PROJECT.format(module=module, find=find))
        installation = resolved_toolchain().installation
        ninja = installation / builds.NINJA_DIRECTORY / "ninja.exe"
        command = [installation / builds.CMAKE_BIN / "cmake.exe", "-S", self.root / "project", "-B",
                   self.root / "build", "-G", "Ninja", f"-DCMAKE_MAKE_PROGRAM={ninja.as_posix()}"]
        return programs.run(command, programs.bare_environment(), seconds=120)

    def test_two_targets_of_one_directory_leave_one_correct_copy(self):
        runtime = self.root / "compiler" / self.RUNTIME
        self.write(f"compiler/{self.RUNTIME.as_posix()}", "the runtime")
        done = self.configure_scratch(self.root / "compiler")
        self.assertEqual(done.returncode, 0, programs.text_of(done.stderr))
        (copy,) = (self.root / "build").glob("*.dll")
        self.assertEqual((copy.name, copy.read_bytes()), (runtime.name, runtime.read_bytes()))

    def test_a_build_that_found_no_runtime_deploys_none(self):
        done = self.configure_scratch(None)
        self.assertEqual(done.returncode, 0, programs.text_of(done.stderr))
        self.assertEqual(list((self.root / "build").glob("*.dll")), [])

    def test_configure_fails_where_the_compiler_has_no_runtime(self):
        done = self.configure_scratch(self.root / "compiler")
        self.assertNotEqual(done.returncode, 0)
        missing = (self.root / "compiler" / self.RUNTIME).as_posix()
        self.assertIn(f"the compiler has no {missing}", " ".join(programs.text_of(done.stderr).split()))


class SuiteRunnerTest(ScratchDirectory):
    def test_a_program_that_runs_past_the_limit_is_stopped_and_publishes_no_report(self):
        cmake = resolved_toolchain().installation / builds.CMAKE_BIN / "cmake.exe"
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
        self.assertIn('"-DSUITE_SECONDS=${suite_program_seconds}"', lists)
        self.assertIn("PROPERTIES TIMEOUT ${suite_ctest_seconds})", lists)


if __name__ == "__main__":
    unittest.main()
