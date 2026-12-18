"""The presets' operations: configure, build, test and verify (foundation decisions 28 to 30, 40 to 44;
verification decisions 7 to 11).

Windows presets run in the environment `toolchains.resolve` built, and CTest and what a preset built run in the bare
one. Linux presets run in WSL, by `wsl.exe` at its fixed path, in an environment of three variables and what a stage
adds. Nothing here reads the caller's PATH, and no tool is reached but by an absolute path inside the allowed roots, or
in WSL by a name its own `PATH` resolves under `/usr`.
"""

from __future__ import annotations

import os
import posixpath
import re
import subprocess
import traceback
from collections.abc import Callable, Mapping, Sequence
from pathlib import Path
from typing import NamedTuple

import judging
import programs
from programs import SYSTEM32, WINDOWS, Refusal
from toolchains import REPOSITORY, Toolchain, Verdict, worst

PRESETS = (
    "windows_msvc", "windows_clang", "linux_gcc", "linux_clang", "windows_msvc_fma", "windows_clang_fma",
    "windows_clang_sanitised", "linux_gcc_fma", "linux_clang_fma", "linux_clang_sanitised", "linux_arm64_gcc",
    "linux_arm64_clang", "windows_msvc_exceptions_rtti", "linux_gcc_exceptions_rtti", "windows_clang_exceptions_rtti",
)
CLOSING_PRESETS = ("windows_clang_sanitised", "windows_msvc", "linux_gcc_fma")
DEBUG_PRESETS = ("windows_clang_sanitised", "linux_clang_sanitised")  # every other preset is Release

CMAKE_DIRECTORY = Path("Common7") / "IDE" / "CommonExtensions" / "Microsoft" / "CMake"
CMAKE_BIN = CMAKE_DIRECTORY / "CMake" / "bin"
NINJA_DIRECTORY = CMAKE_DIRECTORY / "Ninja"
WSL = SYSTEM32 / "wsl.exe"
DISTRIBUTION = "Ubuntu"
LINUX_VARIABLES = ("PATH=/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin", "LANG=C.UTF-8", "TMPDIR=/tmp")
LINUX_ROOT = "/usr"
ARM_EMULATOR = ("/usr/bin/qemu-aarch64", "-L", "/usr/aarch64-linux-gnu")
STAGE_SECONDS = 1800  # in WSL, the inner `timeout`'s limit
BACKSTOP_SECONDS = 60  # what the outer timer allows beyond it, so that the inner one fires first
TIMEOUT_EXIT = 124  # `timeout` stopped what it ran
UNRUN_EXITS = (125, 126, 127)  # `timeout` or `env` could not run what they were given
LAST_LINUX_EXIT = 255  # a code beyond it is `wsl.exe`'s own failure
SHOWN_LINES = 200  # of a failed stage's output, from its end

TESTS_TARGET = "skeleton_solver_tests"
SMOKE_TARGET = "skeleton_solver_smoke"
FILTER_VARIABLE = "SKELETON_SOLVER_TEST_FILTER"
CACHE_NAME = "CMakeCache.txt"
CACHED_TOOLS = re.compile(r"CMAKE_((C|CXX|ASM|RC)_COMPILER(_AR|_RANLIB|_LAUNCHER)?"
                          r"|(C|CXX)_(CLANG_TIDY|CPPCHECK|CPPLINT|INCLUDE_WHAT_YOU_USE|LINKER_LAUNCHER)"
                          r"|LINKER|AR|RANLIB|NM|OBJCOPY|OBJDUMP|STRIP|READELF|ADDR2LINE|DLLTOOL|GCOV|MT"
                          r"|MAKE_PROGRAM|COMMAND|CTEST_COMMAND|CPACK_COMMAND|CROSSCOMPILING_EMULATOR)")
CACHE_ENTRY = re.compile(r"(?P<name>[A-Za-z0-9_]+):(?P<kind>[A-Z]+)=(?P<value>.*)")
NO_TOOL = ":"  # what CMake caches for a tool the platform has no use for, as CMAKE_RANLIB under MSVC

Done = subprocess.CompletedProcess[bytes]


class BuildFailure(Exception):
    """A stage that ran and failed: the operation that meets it is FAIL, and the lines say how."""

    def __init__(self, lines: Sequence[str]):
        super().__init__("\n".join(lines))
        self.lines = tuple(lines)


class PresetReport(NamedTuple):
    preset: str
    verdict: Verdict
    figure: str
    notes: tuple[str, ...]


class CacheEntry(NamedTuple):
    name: str
    kind: str
    value: str


class Session(NamedTuple):
    """A preset, the toolchain it runs in and, for a test, the filter."""

    preset: str
    toolchain: Toolchain
    test_filter: str | None = None


Goal = Callable[[Session], str]


def require_preset(preset: str) -> None:
    if preset not in PRESETS:
        raise Refusal(f"no preset named {preset}; the presets are {' '.join(PRESETS)}")


def is_linux(session: Session) -> bool:
    return session.preset.startswith("linux_")


def build_directory(session: Session) -> Path:
    return REPOSITORY / "build" / session.preset


def wsl_path(path: Path) -> str:
    return f"/mnt/{path.drive[0].lower()}/" + "/".join(path.parts[1:])


def tail_of(done: Done) -> list[str]:
    lines = (programs.text_of(done.stdout) + programs.text_of(done.stderr)).splitlines()
    return lines[-SHOWN_LINES:]


def require_success(what: str, done: Done) -> None:
    if done.returncode != 0:
        raise BuildFailure([f"{what} failed with exit code {done.returncode}", *tail_of(done)])


# -- where a stage runs ------------------------------------------------------------------------------------------------


def run_stage(command: Sequence[str | Path], environment: Mapping[str, str], seconds: float) -> Done:
    """A timeout fails the stage as verification decision 11 says."""
    try:
        return programs.run(command, environment, cwd=REPOSITORY, seconds=seconds)
    except programs.Timeout as timeout:
        raise BuildFailure([str(timeout)]) from timeout


def run_wsl(words: Sequence[str], variables: Mapping[str, str]) -> Done:
    programs.require_tool(WSL, [WINDOWS])
    inside = ["env", "-i", *LINUX_VARIABLES, *(f"{name}={value}" for name, value in variables.items()), *words]
    command = [WSL, "-d", DISTRIBUTION, "--cd", wsl_path(REPOSITORY), "--exec", "timeout", str(STAGE_SECONDS), *inside]
    done = run_stage(command, programs.bare_environment(), STAGE_SECONDS + BACKSTOP_SECONDS)
    if done.returncode == TIMEOUT_EXIT:
        raise BuildFailure([f"ran past {STAGE_SECONDS} s and was stopped: {' '.join(words)}", *tail_of(done)])
    if done.returncode in UNRUN_EXITS or done.returncode > LAST_LINUX_EXIT:
        said = " ".join(tail_of(done)).replace("\0", "")  # wsl.exe writes its own messages in UTF-16
        raise Refusal(f"WSL could not run {' '.join(words)}, exit code {done.returncode}: {said}")
    return done


def cmake_tool(session: Session, name: str) -> Path:
    """Visual Studio's CMake or CTest by its absolute path."""
    path = session.toolchain.installation / CMAKE_BIN / f"{name}.exe"
    return programs.require_tool(path, session.toolchain.roots)


def run_cmake(session: Session, *arguments: str) -> Done:
    """CMake in the environment the toolchain built, with CMake's Ninja beside it."""
    if is_linux(session):
        return run_wsl(["cmake", *arguments], {})
    installation = session.toolchain.installation
    path = ";".join([str(installation / CMAKE_BIN), str(installation / NINJA_DIRECTORY),
                     session.toolchain.environment["PATH"]])
    return run_stage([cmake_tool(session, "cmake"), *arguments], session.toolchain.environment | {"PATH": path},
                     STAGE_SECONDS)


def run_ctest(session: Session, arguments: Sequence[str], variables: Mapping[str, str]) -> Done:
    """CTest in the bare environment, as every program a preset built runs (foundation decision 43)."""
    if is_linux(session):
        return run_wsl(["ctest", *arguments], variables)
    return run_stage([cmake_tool(session, "ctest"), *arguments], programs.bare_environment() | dict(variables),
                     STAGE_SECONDS)


def run_built(session: Session, executable: Path, *arguments: str) -> Done:
    """A program this preset built, at run time: the bare environment, and the emulator of an ARM64 preset."""
    if is_linux(session):
        emulator = ARM_EMULATOR if "_arm64_" in session.preset else ()
        return run_wsl([*emulator, wsl_path(executable), *arguments], {})
    return run_stage([executable, *arguments], programs.bare_environment(), STAGE_SECONDS)


def find_target(session: Session, target: str) -> Path:
    name = target if is_linux(session) else f"{target}.exe"
    found = [path for path in build_directory(session).rglob(name) if path.is_file()]
    if len(found) != 1:
        raise BuildFailure([f"expected one {name} under {build_directory(session)}, found {len(found)}"])
    return found[0]


# -- the cache ---------------------------------------------------------------------------------------------------------


def is_inside_linux_roots(value: str) -> bool:
    normal = posixpath.normpath(value)
    roots = [LINUX_ROOT, wsl_path(REPOSITORY)]
    return posixpath.isabs(value) and any(normal == root or normal.startswith(f"{root}/") for root in roots)


def require_cached_path(session: Session, name: str, value: str) -> None:
    if is_linux(session):
        if not is_inside_linux_roots(value):
            raise Refusal(f"outside /usr and the snapshot, not opened: {name} is {value}")
    elif not os.path.isabs(value):
        raise Refusal(f"relative path in the cache: {name} is {value}")
    else:
        programs.require_inside(value, session.toolchain.roots)


def cache_entries(cache: Path) -> list[CacheEntry]:
    lines = cache.read_text(encoding="utf-8", errors="replace").splitlines()
    return [CacheEntry(**found.groupdict()) for found in map(CACHE_ENTRY.fullmatch, lines) if found]


def names_a_tool(entry: CacheEntry) -> bool:
    """A listed name, or any path to a file that CMake names for itself."""
    is_tool_name = CACHED_TOOLS.fullmatch(entry.name) or (entry.kind == "FILEPATH" and entry.name.startswith("CMAKE_"))
    return bool(is_tool_name) and entry.value not in ("", NO_TOOL) and not entry.value.endswith("NOTFOUND")


def cached_tools(cache: Path) -> list[tuple[str, str]]:
    """Each tool the cache names, with the program of its value: a launcher's or an emulator's value is a list."""
    return [(entry.name, entry.value.split(";")[0]) for entry in cache_entries(cache) if names_a_tool(entry)]


def expected_build_type(session: Session) -> str:
    return "Debug" if session.preset in DEBUG_PRESETS else "Release"


def require_build_type(session: Session, cache: Path) -> None:
    """The configured preset has the build type the spec names for it."""
    found = {entry.name: entry.value for entry in cache_entries(cache)}.get("CMAKE_BUILD_TYPE", "none")
    if found != expected_build_type(session):
        raise BuildFailure([f"{session.preset} is configured as {found}, and its build type is "
                            f"{expected_build_type(session)}"])


def resolved_in_wsl(values: Sequence[str]) -> list[str]:
    """The values with their links followed, by `realpath` (which opens nothing); run on values already inside."""
    done = run_wsl(["realpath", "-m", "--", *values], {})
    resolved = programs.text_of(done.stdout).splitlines()
    if done.returncode != 0 or len(resolved) != len(values):
        raise Refusal("WSL could not resolve the cached tool paths")
    return resolved


def check_cache(session: Session, cache: Path) -> None:
    """Refuse a compiler, linker or tool that the cache holds outside the allowed roots, links followed (decision 44)."""
    tools = cached_tools(cache)
    for name, value in tools:
        require_cached_path(session, name, value)
    if is_linux(session) and tools:
        for (name, _), value in zip(tools, resolved_in_wsl([value for _, value in tools])):
            require_cached_path(session, name, value)


# -- the stages --------------------------------------------------------------------------------------------------------


def configure(session: Session) -> str:
    """An existing cache is checked before CMake reads it, and the cache CMake writes before anything is built."""
    cache = build_directory(session) / CACHE_NAME
    if cache.is_file():
        check_cache(session, cache)
    require_success("configure", run_cmake(session, "--preset", session.preset))
    if not cache.is_file():
        raise BuildFailure([f"configure left no {cache}"])
    check_cache(session, cache)
    require_build_type(session, cache)
    return ""


def build(session: Session) -> str:
    configure(session)
    require_success("build", run_cmake(session, "--build", f"build/{session.preset}"))
    return ""


def smoke_problems(session: Session) -> list[str]:
    done = run_built(session, find_target(session, SMOKE_TARGET))
    return [f"the smoke exited with {done.returncode}", *tail_of(done)] if done.returncode != 0 else []


def list_tests(session: Session) -> list[str]:
    done = run_built(session, find_target(session, TESTS_TARGET), "--gtest_list_tests")
    require_success("the test list", done)
    return judging.listed_names(programs.text_of(done.stdout))


def run_suites(session: Session, suites: Sequence[str]) -> Done:
    pattern = "^(" + "|".join(re.escape(suite) for suite in suites) + ")$"
    variables = {} if session.test_filter is None else {FILTER_VARIABLE: session.test_filter}
    arguments = ["--test-dir", f"build/{session.preset}", "--no-tests=error", "--output-on-failure",
                 "--test-output-truncation", "head", "-R", pattern]
    return run_ctest(session, arguments, variables)


def test(session: Session) -> str:
    """The preset's tests, judged as foundation decisions 29, 30 and 41 say; the figure is the count and the reds."""
    filter_ = session.test_filter
    if filter_ is not None:
        judging.require_filter(filter_)
    reports = judging.report_directory(build_directory(session))
    judging.clear_reports(reports)
    build(session)
    manifest = judging.read_manifest(REPOSITORY)
    selected = judging.select(filter_, manifest)
    if not selected:
        raise BuildFailure([f"the filter selects no test of the manifest: {filter_}"])
    ran = run_suites(session, sorted({judging.suite_of(name) for name in selected}))
    listed = judging.select(filter_, list_tests(session))
    reported, unread = judging.read_reports(reports)
    judgement = judging.judge(REPOSITORY, manifest, selected, listed, reported)
    smoke = smoke_problems(session) if filter_ is None else []
    problems = [*unread, *judgement.problems, *smoke]
    if problems:
        raise BuildFailure([f"{judgement.passed} passed", *problems, *tail_of(ran)])
    return f"{judgement.passed} passed, red: {' '.join(judgement.red) or 'none'}"


# -- the operations ----------------------------------------------------------------------------------------------------


def perform(goal: Goal, session: Session) -> PresetReport:
    """One preset's goal, to its report: a failed stage fails it, and what could not run leaves it incomplete."""
    try:
        figure = goal(session)
    except BuildFailure as failure:
        return PresetReport(preset=session.preset, verdict=Verdict.FAIL, figure="", notes=failure.lines)
    except (Refusal, OSError, UnicodeDecodeError) as stopped:
        notes = (programs.refusal_line(stopped),)
        return PresetReport(preset=session.preset, verdict=Verdict.INCOMPLETE, figure="", notes=notes)
    except Exception:  # whatever stopped one preset, the rest still run and the earlier verdicts stand
        notes = (*traceback.format_exc().splitlines(), programs.refusal_line("the preset could not run to its end"))
        return PresetReport(preset=session.preset, verdict=Verdict.INCOMPLETE, figure="", notes=notes)
    return PresetReport(preset=session.preset, verdict=Verdict.PASS, figure=figure, notes=())


def run_goal(goal: Goal, presets: Sequence[str], toolchain: Toolchain, test_filter: str | None = None) -> Verdict:
    """The goal on each preset in turn, each printed as it ends, and the worst of their verdicts: a concurrency bound
    waits for a measurement (verification decision 11)."""
    for preset in presets:
        require_preset(preset)
    verdicts: list[Verdict] = []
    for preset in presets:
        report = perform(goal, Session(preset, toolchain, test_filter))
        for note in report.notes:
            print(f"  {note}")
        print(f"{report.preset}: {report.verdict.name} {report.figure}".rstrip())
        verdicts.append(report.verdict)
    return worst(verdicts)
