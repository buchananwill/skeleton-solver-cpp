"""The presets' operations: configure, build, test and verify (foundation decisions 28 to 30, 40 to 44 and 41;
verification decisions 7 to 10).

Windows presets run in the environment `toolchains.resolve` built. Linux presets run in WSL, by `wsl.exe` at its fixed
path, in an environment of three variables. Nothing here reads the caller's PATH, and no tool is reached but by an
absolute path inside the allowed roots, or in WSL by a name its own `PATH` resolves under `/usr`.
"""

from __future__ import annotations

import os
import posixpath
import re
import subprocess
from collections.abc import Callable, Mapping, Sequence
from pathlib import Path
from typing import NamedTuple

import judging
import programs
from programs import SYSTEM32, WINDOWS, Refusal
from toolchains import REPOSITORY, Toolchain, Verdict

PRESETS = (
    "windows_msvc", "windows_clang", "linux_gcc", "linux_clang", "windows_msvc_fma", "windows_clang_fma",
    "windows_clang_sanitised", "linux_gcc_fma", "linux_clang_fma", "linux_clang_sanitised", "linux_arm64_gcc",
    "linux_arm64_clang", "windows_msvc_exceptions_rtti", "linux_gcc_exceptions_rtti", "windows_clang_exceptions_rtti",
)
CLOSING_PRESETS = ("windows_clang_sanitised", "windows_msvc", "linux_gcc_fma")
LOOP_PRESET = "windows_clang_sanitised"

CMAKE_DIRECTORY = Path("Common7") / "IDE" / "CommonExtensions" / "Microsoft" / "CMake"
WSL = SYSTEM32 / "wsl.exe"
DISTRIBUTION = "Ubuntu"
LINUX_VARIABLES = ("PATH=/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin", "LANG=C.UTF-8", "TMPDIR=/tmp")
LINUX_ROOT = "/usr"
ARM_EMULATOR = ("qemu-aarch64", "-L", "/usr/aarch64-linux-gnu")
STAGE_SECONDS = 1800
SHOWN_LINES = 200  # of a failed stage's output, from its end

REPORT_DIRECTORY = "reports"  # under a preset's build directory; the one place a suite's report is read from
TESTS_TARGET = "skeleton_solver_tests"
SMOKE_TARGET = "skeleton_solver_smoke"
FILTER_VARIABLE = "SKELETON_SOLVER_TEST_FILTER"
CACHED_TOOLS = re.compile(r"CMAKE_(CXX_COMPILER(_AR|_RANLIB)?|LINKER|AR|RANLIB|NM|OBJCOPY|OBJDUMP|STRIP|RC_COMPILER|MT"
                          r"|MAKE_PROGRAM|COMMAND)")
CACHE_ENTRY = re.compile(r"(?P<name>[A-Za-z0-9_]+):[A-Z]+=(?P<value>.*)")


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


def worst(verdicts: Sequence[Verdict]) -> Verdict:
    """FAIL outranks INCOMPLETE, which outranks PASS (foundation decision 27)."""
    return next((each for each in (Verdict.FAIL, Verdict.INCOMPLETE) if each in verdicts), Verdict.PASS)


def require_preset(preset: str) -> None:
    if preset not in PRESETS:
        raise Refusal(f"no preset named {preset}; the presets are {' '.join(PRESETS)}")


def wsl_path(path: Path) -> str:
    return f"/mnt/{path.drive[0].lower()}/" + "/".join(path.parts[1:])


def tail_of(done: subprocess.CompletedProcess[bytes]) -> list[str]:
    lines = (programs.text_of(done.stdout) + programs.text_of(done.stderr)).splitlines()
    return lines[-SHOWN_LINES:]


def checked(what: str, done: subprocess.CompletedProcess[bytes]) -> None:
    if done.returncode != 0:
        raise BuildFailure([f"{what} failed with exit code {done.returncode}", *tail_of(done)])


# -- one preset's place ------------------------------------------------------------------------------------------------


class Session(NamedTuple):
    """A preset and the toolchain it runs in: where its programs run, and how."""

    preset: str
    toolchain: Toolchain

    @property
    def linux(self) -> bool:
        return self.preset.startswith("linux_")

    @property
    def build_directory(self) -> Path:
        return REPOSITORY / "build" / self.preset

    def tool(self, name: str) -> str:
        """Visual Studio's CMake tool by its absolute path, or in WSL its name."""
        if self.linux:
            return name
        return str(programs.require_tool(self.toolchain.installation / CMAKE_DIRECTORY / "CMake" / "bin" / f"{name}.exe",
                                         self.toolchain.roots))

    def launch(self, words: Sequence[str], windows: Mapping[str, str], variables: Mapping[str, str] | None = None):
        extra = dict(variables or {})
        if not self.linux:
            return programs.run(words, dict(windows) | extra, cwd=REPOSITORY, seconds=STAGE_SECONDS)
        programs.require_tool(WSL, [WINDOWS])
        inside = ["env", "-i", *LINUX_VARIABLES, *(f"{name}={value}" for name, value in extra.items()), *words]
        command = [WSL, "-d", DISTRIBUTION, "--cd", wsl_path(REPOSITORY), "--exec", "timeout", str(STAGE_SECONDS),
                   *inside]
        return programs.run(command, programs.bare_environment(), cwd=REPOSITORY, seconds=STAGE_SECONDS)

    def build_tool(self, name: str, *arguments: str, variables: Mapping[str, str] | None = None):
        """CMake or CTest, in the environment the toolchain built, with CMake's Ninja beside it."""
        directory = self.toolchain.installation / CMAKE_DIRECTORY
        path = ";".join([str(directory / "CMake" / "bin"), str(directory / "Ninja"), self.toolchain.environment["PATH"]])
        environment = self.toolchain.environment | {"PATH": path}
        return self.launch([self.tool(name), *arguments], environment, variables)

    def built(self, executable: Path, *arguments: str):
        """A program this preset built, at run time: the bare environment, and the emulator of an ARM64 preset."""
        emulator = ARM_EMULATOR if "_arm64_" in self.preset else ()
        program = wsl_path(executable) if self.linux else str(executable)
        return self.launch([*emulator, program, *arguments], programs.bare_environment())

    def find(self, target: str) -> Path:
        name = target if self.linux else f"{target}.exe"
        found = [path for path in self.build_directory.rglob(name) if path.is_file()]
        if len(found) != 1:
            raise BuildFailure([f"expected one {name} under {self.build_directory}, found {len(found)}"])
        return found[0]


# -- the stages --------------------------------------------------------------------------------------------------------


def require_cached_path(session: Session, name: str, value: str) -> None:
    if session.linux:
        inside = [LINUX_ROOT, wsl_path(REPOSITORY)]
        normal = posixpath.normpath(value)
        if not posixpath.isabs(value) or not any(normal == root or normal.startswith(f"{root}/") for root in inside):
            raise Refusal(f"outside /usr and the snapshot, not opened: {name} is {value}")
    elif not os.path.isabs(value):
        raise Refusal(f"relative path in the cache: {name} is {value}")
    else:
        programs.require_inside(value, session.toolchain.roots)


def check_cache(session: Session) -> None:
    """Refuse a compiler, linker or tool path that the configured cache holds outside the allowed roots (decision 44)."""
    cache = session.build_directory / "CMakeCache.txt"
    if not cache.is_file():
        raise BuildFailure([f"configure left no {cache}"])
    for line in cache.read_text(encoding="utf-8", errors="replace").splitlines():
        entry = CACHE_ENTRY.fullmatch(line)
        if entry and CACHED_TOOLS.fullmatch(entry["name"]) and entry["value"] and not entry["value"].endswith("NOTFOUND"):
            require_cached_path(session, entry["name"], entry["value"])


def configure(session: Session, _filter: str | None) -> str:
    checked("configure", session.build_tool("cmake", "--preset", session.preset))
    check_cache(session)
    return ""


def build(session: Session, _filter: str | None) -> str:
    configure(session, None)
    checked("build", session.build_tool("cmake", "--build", f"build/{session.preset}"))
    return ""


def smoke_problems(session: Session) -> list[str]:
    done = session.built(session.find(SMOKE_TARGET))
    return [f"the smoke exited with {done.returncode}", *tail_of(done)] if done.returncode != 0 else []


def run_suites(session: Session, filter_: str | None, suites: Sequence[str]) -> subprocess.CompletedProcess[bytes]:
    pattern = "^(" + "|".join(re.escape(suite) for suite in suites) + ")$"
    variables = {} if filter_ is None else {FILTER_VARIABLE: judging.gtest_filter(filter_)}
    arguments = ["--test-dir", f"build/{session.preset}", "--no-tests=error", "--output-on-failure",
                 "--test-output-truncation", "head", "-R", pattern]
    return session.build_tool("ctest", *arguments, variables=variables)


def test(session: Session, filter_: str | None) -> str:
    """The preset's tests, judged as foundation decisions 29, 30 and 41 say; the figure is the count and the reds."""
    if filter_ is not None:
        judging.require_filter(filter_)
    reports = session.build_directory / REPORT_DIRECTORY
    judging.clear_reports(reports)
    build(session, None)
    manifest = judging.read_manifest(REPOSITORY)
    suites = sorted({judging.suite_of(name) for name in manifest if judging.selects(filter_, name)})
    if not suites:
        raise BuildFailure([f"the filter selects no test of the manifest: {filter_}"])
    ran = run_suites(session, filter_, suites)
    listed = judging.listed_names(programs.text_of(session.built(session.find(TESTS_TARGET), "--gtest_list_tests").stdout))
    reported, unread = judging.read_reports(reports)
    judgement = judging.judge(REPOSITORY, manifest, filter_, listed, reported)
    problems = [*unread, *judgement.problems, *(smoke_problems(session) if filter_ is None else [])]
    if problems:
        raise BuildFailure([f"{judgement.passed} passed", *problems, *tail_of(ran)])
    return f"{judgement.passed} passed, red: {' '.join(judgement.red) or 'none'}"


GOALS: dict[str, Callable[[Session, str | None], str]] = {"configure": configure, "build": build, "test": test}


# -- the operations ----------------------------------------------------------------------------------------------------


def perform(goal: str, preset: str, toolchain: Toolchain, filter_: str | None) -> PresetReport:
    """One preset's goal, to its report: a failed stage fails it, and what could not run leaves it incomplete."""
    try:
        return PresetReport(preset, Verdict.PASS, GOALS[goal](Session(preset, toolchain), filter_), ())
    except BuildFailure as failure:
        return PresetReport(preset, Verdict.FAIL, "", failure.lines)
    except Refusal as refusal:
        return PresetReport(preset, Verdict.INCOMPLETE, "", (f"refused: {refusal}",))


def run_goal(goal: str, presets: Sequence[str], toolchain: Toolchain, filter_: str | None = None) -> Verdict:
    """The goal on each preset in parallel, printed in the presets' order, and the worst of their verdicts."""
    for preset in presets:
        require_preset(preset)
    reports = programs.parallel_map(lambda preset: perform(goal, preset, toolchain, filter_), presets)
    for report in reports:
        for note in report.notes:
            print(f"  {note}")
        print(f"{report.preset}: {report.verdict.name} {report.figure}".rstrip())
    return worst([report.verdict for report in reports])
