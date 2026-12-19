"""The presets' operations: configure, build, test, verify and render (foundation decisions 28 to 30, 40 to 44;
verification decisions 7 to 11; headless demo decisions 16 and 33; LLVM 22 toolchain decisions 12 to 22).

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
from collections.abc import Callable, Mapping, Sequence
from pathlib import Path
from typing import NamedTuple

import cmake_cache
import judging
import pictures
import programs
import toolchains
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
LINUX_TARGETS = ("x86_64-linux-gnu", "aarch64-linux-gnu")
ARM_EMULATOR = ("/usr/bin/qemu-aarch64", "-L", "/usr/aarch64-linux-gnu")
STAGE_SECONDS = 1800  # in WSL, the inner `timeout`'s limit
BACKSTOP_SECONDS = 60  # what the outer timer allows beyond it, so that the inner one fires first
TIMEOUT_EXIT = 124  # `timeout` stopped what it ran
UNRUN_EXITS = (125, 126, 127)  # `timeout` or `env` could not run what they were given
LAST_LINUX_EXIT = 255  # a code beyond it is `wsl.exe`'s own failure
SHOWN_LINES = 200  # of a failed stage's output, from its end

TESTS_TARGET = "skeleton_solver_tests"
SMOKE_TARGET = "skeleton_solver_smoke"
SVG_TARGET = "skeleton_svg"
REFERENCE_PRESET = "windows_msvc"  # whose pictures the others must equal, and which `render` builds
RENDER_DIRECTORY = "build/render"
FILTER_VARIABLE = "SKELETON_SOLVER_TEST_FILTER"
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
    require_ran_in_wsl(" ".join(words), done)
    return done


def wsl_message(done: Done) -> str:
    # wsl.exe writes its own messages in UTF-16.
    return " ".join(tail_of(done)).replace("\0", "")


def require_ran_in_wsl(what: str, done: Done) -> None:
    """A stage the inner `timeout` stopped fails; what `timeout`, `env` or `wsl.exe` could not run is refused."""
    if done.returncode == TIMEOUT_EXIT:
        raise BuildFailure([programs.stopped_line(STAGE_SECONDS, what), *tail_of(done)])
    if done.returncode in UNRUN_EXITS or done.returncode > LAST_LINUX_EXIT:
        raise Refusal(f"WSL could not run {what}, exit code {done.returncode}: {wsl_message(done)}")


def cmake_tool(session: Session, name: str) -> Path:
    """Visual Studio's CMake or CTest by its absolute path."""
    path = session.toolchain.installation / CMAKE_BIN / f"{name}.exe"
    return programs.require_tool(path, session.toolchain.roots)


def is_clang(session: Session) -> bool:
    return "clang" in session.preset.split("_")


def llvm_root(session: Session) -> str:
    """The pinned LLVM's root on the preset's host."""
    return toolchains.LINUX_LLVM if is_linux(session) else toolchains.WINDOWS_LLVM.as_posix()


def cmake_variables(session: Session) -> dict[str, str]:
    """What CMake alone is given beyond its environment: the host's pinned root, whatever the caller's value."""
    return {toolchains.LLVM_VARIABLE: llvm_root(session)}


def expected_compiler(session: Session) -> str | None:
    """The pinned clang++ of a clang preset, and None where the preset is not clang."""
    if not is_clang(session):
        return None
    return f"{llvm_root(session)}/bin/clang++" + ("" if is_linux(session) else ".exe")


def run_cmake(session: Session, *arguments: str) -> Done:
    """CMake in the environment the toolchain built, with CMake's Ninja beside it."""
    if is_linux(session):
        return run_wsl(["cmake", *arguments], cmake_variables(session))
    installation = session.toolchain.installation
    path = ";".join([str(installation / CMAKE_BIN), str(installation / NINJA_DIRECTORY),
                     session.toolchain.environment["PATH"]])
    environment = session.toolchain.environment | {"PATH": path} | cmake_variables(session)
    return run_stage([cmake_tool(session, "cmake"), *arguments], environment, STAGE_SECONDS)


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


def is_inside_linux(value: str, roots: Sequence[str]) -> bool:
    normal = posixpath.normpath(value)
    return posixpath.isabs(value) and any(normal == root or normal.startswith(f"{root}/") for root in roots)


def is_inside_linux_roots(value: str) -> bool:
    return is_inside_linux(value, [LINUX_ROOT, wsl_path(REPOSITORY)])


def require_cached_path(session: Session, name: str, value: str) -> None:
    if is_linux(session):
        if not is_inside_linux_roots(value):
            raise Refusal(f"outside /usr and the snapshot, not opened: {name} is {value}")
    elif not os.path.isabs(value):
        raise Refusal(f"relative path in the cache: {name} is {value}")
    else:
        programs.require_inside(value, session.toolchain.roots)


def expected_build_type(session: Session) -> str:
    return "Debug" if session.preset in DEBUG_PRESETS else "Release"


def require_build_type(session: Session, cache: Path) -> None:
    """The configured preset has the build type the spec names for it."""
    found = {entry.name: entry.value for entry in cmake_cache.cache_entries(cache)}.get("CMAKE_BUILD_TYPE", "none")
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


def named_tools(cache: Path) -> list[cmake_cache.CacheEntry]:
    """The tools the cache names and the compilers recorded beside it, which CMake builds with."""
    recorded = [cmake_cache.CacheEntry(cmake_cache.COMPILER_RECORD, "FILEPATH", value)
                for value in cmake_cache.recorded_compilers(cache.parent)]
    return [*cmake_cache.cached_tools(cache), *recorded]


def resolved_paths(session: Session, values: Sequence[str]) -> list[str]:
    """The values with their links followed, to be compared: by `realpath` in WSL, and by Windows' own elsewhere."""
    if not values:
        return []
    if is_linux(session):
        return resolved_in_wsl(values)
    return [os.path.normcase(os.path.realpath(value)) for value in values]


def check_cache(session: Session, cache: Path) -> None:
    """Refuse a compiler, linker or tool that the cache holds outside the allowed roots, links followed (decision 44)."""
    tools = named_tools(cache)
    for tool in tools:
        require_cached_path(session, tool.name, tool.value)
    if is_linux(session):
        for tool, resolved in zip(tools, resolved_paths(session, [tool.value for tool in tools])):
            require_cached_path(session, tool.name, resolved)


def other_llvms(session: Session) -> list[str]:
    if is_linux(session):
        return [toolchains.OTHER_LINUX_LLVM]
    return toolchains.windows_other_llvms(session.toolchain.installation)


def check_other_llvm(session: Session, cache: Path) -> None:
    """No cached tool resolves inside another LLVM: this is checked on what CMake writes, not on an old cache."""
    tools = named_tools(cache)
    others = other_llvms(session)
    for resolved in resolved_paths(session, [tool.value for tool in tools]):
        toolchains.refuse_other_llvm(resolved, others)


def pinned_compiler_problems(session: Session, cache: Path) -> list[str]:
    """Each way the cached compiler and the recorded ones fall short of the pinned compiler, links followed."""
    expected = expected_compiler(session)
    if expected is None:
        return []
    cached = {entry.name: entry.value for entry in cmake_cache.cache_entries(cache)}.get("CMAKE_CXX_COMPILER", "")
    recorded = cmake_cache.recorded_compilers(cache.parent)
    problems = ["the cache names no compiler"] if cmake_cache.is_placeholder(cached) else []
    if not recorded:
        problems.append(f"no {cmake_cache.COMPILER_RECORD} under {cache.parent}")
    named = [value for value in (cached, *recorded) if not cmake_cache.is_placeholder(value)]
    pinned, *resolved = resolved_paths(session, [expected, *named])
    return problems + [f"{value} is not the pinned compiler {expected}" for value, each in zip(named, resolved)
                       if each != pinned]


def needs_fresh_configure(session: Session, cache: Path) -> bool:
    """A clang preset's cache whose recorded or cached compiler is missing or is not the pinned one is configured
    afresh: changing the compiler of an existing cache could lose its variables."""
    return bool(pinned_compiler_problems(session, cache))


def require_pinned_compiler(session: Session, cache: Path) -> None:
    problems = pinned_compiler_problems(session, cache)
    if problems:
        raise Refusal(f"{session.preset} is not configured with the pinned compiler: {'; '.join(problems)}")


def require_ran(what: str, done: Done) -> None:
    if done.returncode != 0:
        raise Refusal(f"{what} failed: {' '.join(tail_of(done))}")


def require_linux_clang(session: Session) -> None:
    """The pinned install's clang passes in WSL the checks that Windows clang passes: its version, and its resource and
    search paths inside /usr, links followed, none inside another LLVM and no configuration file among them."""
    clang = f"{llvm_root(session)}/bin/clang++"
    version = run_wsl([clang, "--version"], {})
    toolchains.require_pinned_version(clang, version)
    resource = run_wsl([clang, "-print-resource-dir"], {})
    require_ran("clang -print-resource-dir", resource)
    paths = [programs.text_of(resource.stdout).strip()]
    for target in LINUX_TARGETS:
        report = run_wsl([clang, f"--target={target}", "-v", "-E", "-x", "c++", "/dev/null"], {})
        require_ran(f"clang -v for {target}", report)
        paths += toolchains.reported_paths(programs.text_of(report.stderr))
    for path in paths:
        require_inside_usr(path)
    for resolved in resolved_in_wsl(paths):
        require_inside_usr(resolved)
        toolchains.refuse_other_llvm(resolved, [toolchains.OTHER_LINUX_LLVM])


def require_inside_usr(path: str) -> None:
    if not is_inside_linux(path, [LINUX_ROOT]):
        raise Refusal(f"outside /usr, not opened: {path}")


# -- the stages --------------------------------------------------------------------------------------------------------


def configure_arguments(session: Session, cache: Path) -> list[str]:
    """An existing cache is checked before CMake reads it, and a clang preset's stale one is configured afresh."""
    if not cache.is_file():
        return ["--preset", session.preset]
    check_cache(session, cache)
    return ["--preset", session.preset, *(["--fresh"] if needs_fresh_configure(session, cache) else [])]


def configure(session: Session) -> str:
    """The cache CMake writes is checked before anything is built."""
    cache = build_directory(session) / cmake_cache.CACHE_NAME
    if is_linux(session) and is_clang(session):
        require_linux_clang(session)
    require_success("configure", run_cmake(session, *configure_arguments(session, cache)))
    if not cache.is_file():
        raise BuildFailure([f"configure left no {cache}"])
    check_cache(session, cache)
    check_other_llvm(session, cache)
    require_pinned_compiler(session, cache)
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


def picture_directory(preset: str) -> str:
    return f"build/{preset}/pictures"


def svg_tool(session: Session) -> pictures.Run:
    tool = find_target(session, SVG_TARGET)
    return lambda *arguments: run_built(session, tool, *arguments).returncode


def picture_problems(session: Session) -> list[str]:
    cases = pictures.read_cases(REPOSITORY)
    run = svg_tool(session)
    pictures.empty_directory(REPOSITORY / picture_directory(session.preset))
    return pictures.check_problems(run, REPOSITORY, picture_directory(session.preset), cases)


def unfiltered_problems(session: Session) -> list[str]:
    """What an unfiltered run proves beyond the suites: the smoke, then the picture check."""
    return [*smoke_problems(session), *picture_problems(session)]


def test(session: Session) -> str:
    """The preset's tests, judged as foundation decisions 29, 30 and 41 say, and unfiltered its smoke and pictures; the
    figure is the count and the reds."""
    filter_ = session.test_filter
    if filter_ is not None:
        judging.require_filter(filter_)
    reports = judging.report_directory(build_directory(session))
    judging.clear_reports(reports)
    # Gone until the picture check draws, so that a run that stops before it leaves nothing to compare.
    pictures.remove_directory(REPOSITORY / picture_directory(session.preset))
    build(session)
    manifest = judging.read_manifest(REPOSITORY)
    selected = judging.select(filter_, manifest)
    if not selected:
        raise BuildFailure([f"the filter selects no test of the manifest: {filter_}"])
    ran = run_suites(session, sorted({judging.suite_of(name) for name in selected}))
    listed = judging.select(filter_, list_tests(session))
    reported, unread = judging.read_reports(reports)
    judgement = judging.judge(REPOSITORY, manifest, selected, listed, reported)
    beyond = unfiltered_problems(session) if filter_ is None else []
    problems = [*unread, *judgement.problems, *beyond]
    if problems:
        raise BuildFailure([f"{judgement.passed} passed", *problems, *tail_of(ran)])
    return f"{judgement.passed} passed, red: {' '.join(judgement.red) or 'none'}"


def render_of(cases: Sequence[pictures.Case]) -> Goal:
    """The goal of `render`: build, then draw these cases into an emptied directory beside a page of them."""

    def render(session: Session) -> str:
        build(session)
        directory = REPOSITORY / RENDER_DIRECTORY
        pictures.empty_directory(directory)
        problems = pictures.draw_cases(svg_tool(session), REPOSITORY, RENDER_DIRECTORY, cases)
        (directory / pictures.PAGE).write_text(pictures.index_page(cases), encoding="utf-8", newline="\n")
        if problems:
            raise BuildFailure(problems)
        return f"{len(cases)} drawn, shown in {RENDER_DIRECTORY}/{pictures.PAGE}"

    return render


# -- the operations ----------------------------------------------------------------------------------------------------


def perform(goal: Goal, session: Session) -> PresetReport:
    """One preset's goal, to its report: a failed stage fails it, and what could not run leaves it incomplete."""
    try:
        figure = goal(session)
    except BuildFailure as failure:
        return PresetReport(preset=session.preset, verdict=Verdict.FAIL, figure="", notes=failure.lines)
    except (Refusal, OSError, UnicodeDecodeError) as stopped:
        notes = (programs.refusal_line(stopped),)
    except Exception:  # whatever stopped one preset, the rest still run and the earlier verdicts stand
        notes = tuple(programs.unforeseen_lines("preset"))
    else:
        return PresetReport(preset=session.preset, verdict=Verdict.PASS, figure=figure, notes=())
    return PresetReport(preset=session.preset, verdict=Verdict.INCOMPLETE, figure="", notes=notes)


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


def compare_pictures(presets: Sequence[str]) -> Verdict:
    """Every preset's pictures byte for byte the reference preset's. A preset that did not reach its picture check has
    no directory and is passed over, as it has already said why."""
    cases = pictures.roster_cases(pictures.read_cases(REPOSITORY))
    reference = REPOSITORY / picture_directory(REFERENCE_PRESET)
    drawn = [REPOSITORY / picture_directory(preset) for preset in presets if preset != REFERENCE_PRESET]
    problems = [problem for directory in drawn if reference.is_dir() and directory.is_dir()
                for problem in pictures.compare_problems(reference, directory, cases)]
    for problem in problems:
        print(f"  {problem}")
    verdict = Verdict.FAIL if problems else Verdict.PASS
    print(f"pictures: {verdict.name}")
    return verdict
