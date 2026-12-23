"""The presets' operations: configure, build, test, verify and render (foundation decisions 28 to 30, 40 to 44;
verification decisions 7 to 11; headless demo decisions 16 and 33; LLVM 22 toolchain decisions 12 to 22; Linux workspace
decisions 13, 15, 18 and 19).

Windows presets run in the environment `toolchains.resolve` built, and CTest and what a preset built run in the bare
one. Nothing here reads the caller's PATH, and no tool is reached but by an absolute path inside the allowed roots, or
in WSL by a name its own `PATH` resolves under `/usr`.
"""

from __future__ import annotations

import re
from collections.abc import Callable, Mapping, Sequence
from pathlib import Path
from typing import NamedTuple

import cmake_cache
import hosts
import judging
import lint
import lint_tidy
import pictures
import pin_checks
import programs
import toolchains
from hosts import IS_WINDOWS
from lint_files import VIEWER_PRESET
from lint_waivers import WAIVERS
from programs import Refusal
from sessions import (STAGE_SECONDS, BuildFailure, Done, Session, is_arm64, is_clang, is_linux, last_lines, linux_path,
                      pinned_llvm_root, run_linux, run_stage, tail_of, window_variables)
from toolchains import Toolchain, Verdict, worst

PRESETS = (
    "windows_msvc", "windows_clang", "linux_gcc", "linux_clang", "windows_msvc_fma", "windows_clang_fma",
    "windows_clang_sanitised", "linux_gcc_fma", "linux_clang_fma", "linux_clang_sanitised", "linux_arm64_gcc",
    "linux_arm64_clang", "windows_msvc_exceptions_rtti", "linux_gcc_exceptions_rtti", "windows_clang_exceptions_rtti",
)
HOST_PRESETS = PRESETS if IS_WINDOWS else hosts.WORKSPACE_PRESETS  # those of `PRESETS` this host runs
CLOSING_PRESETS = hosts.CLOSING_PRESETS
DEBUG_PRESETS = ("windows_clang_sanitised", "linux_clang_sanitised")  # every other preset is Release

CMAKE_DIRECTORY = Path("Common7") / "IDE" / "CommonExtensions" / "Microsoft" / "CMake"
CMAKE_BIN = CMAKE_DIRECTORY / "CMake" / "bin"
NINJA_DIRECTORY = CMAKE_DIRECTORY / "Ninja"
ARM_EMULATOR = ("/usr/bin/qemu-aarch64", "-L", "/usr/aarch64-linux-gnu")

TESTS_TARGET = "skeleton_solver_tests"
SMOKE_TARGET = "skeleton_solver_smoke"
PARITY_TARGET = "skeleton_solver_parity"
SVG_TARGET = "skeleton_svg"
VIEWER_TARGET = "skeleton_viewer"
FRAME_TARGET = "skeleton_solver_viewer_check"
FRAME_SUITE = "holed"
FRAME_DIRECTORY = f"build/{VIEWER_PRESET}/check"
VIEWER_UNREAD_EXIT = 1  # the viewer's exit codes of a bad argument (viewer 19)
VIEWER_USAGE_EXIT = 2
REFERENCE_PRESET = hosts.REFERENCE_PRESET  # whose pictures the others must equal, and which `render` builds
RENDER_DIRECTORY = "build/render"
FILTER_VARIABLE = "SKELETON_SOLVER_TEST_FILTER"
SUITE_BOUND = 8  # suites CTest runs at once, few enough that load does not time one out (SSC.D499)
DOWNLOAD_FAILURE = "error: downloading '"  # CMake's, for a transfer that failed; a wrong hash prints no such line
COMMAND_LINE_WARNING = re.compile(r"warning D9\d{3}")
SHOWN_WARNINGS = 20


class PresetReport(NamedTuple):
    preset: str
    verdict: Verdict
    figure: str
    notes: tuple[str, ...]


Goal = Callable[[Session], str]


def require_preset(preset: str) -> None:
    if preset not in PRESETS:
        raise Refusal(f"no preset named {preset}; the presets are {' '.join(PRESETS)}")
    if preset not in HOST_PRESETS:
        raise Refusal(f"{preset} does not run on this host; this host runs {' '.join(HOST_PRESETS)}")


def build_directory(session: Session) -> Path:
    return toolchains.REPOSITORY / "build" / session.preset


def require_success(what: str, done: Done) -> None:
    if done.returncode != 0:
        raise BuildFailure([f"{what} failed with exit code {done.returncode}", *tail_of(done)])


def cmake_tool(session: Session, name: str) -> Path:
    """Visual Studio's CMake or CTest by its absolute path."""
    path = session.toolchain.installation / CMAKE_BIN / f"{name}.exe"
    return programs.require_tool(path, session.toolchain.roots)


def cmake_variables(session: Session) -> dict[str, str]:
    """What CMake alone is given beyond its environment: the host's pinned root, whatever the caller's value."""
    given = {toolchains.LLVM_VARIABLE: pinned_llvm_root(session)}
    if is_linux(session):
        given[toolchains.GCC_VARIABLE] = toolchains.LINUX_GCC
    if not IS_WINDOWS:
        given[toolchains.TOOLCHAIN_VARIABLE] = toolchains.LINUX_LLVM
    return given


def run_cmake(session: Session, *arguments: str) -> Done:
    """CMake in the environment the toolchain built, with CMake's Ninja beside it."""
    if is_linux(session):
        return run_linux(["cmake", *arguments], cmake_variables(session))
    installation = session.toolchain.installation
    path = ";".join([str(installation / CMAKE_BIN), str(installation / NINJA_DIRECTORY),
                     session.toolchain.environment["PATH"]])
    environment = session.toolchain.environment | {"PATH": path} | cmake_variables(session)
    return run_stage([cmake_tool(session, "cmake"), *arguments], environment, STAGE_SECONDS)


def run_ctest(session: Session, arguments: Sequence[str], variables: Mapping[str, str]) -> Done:
    """CTest in the bare environment, as every program a preset built runs (foundation decision 43)."""
    if is_linux(session):
        return run_linux(["ctest", *arguments], variables)
    return run_stage([cmake_tool(session, "ctest"), *arguments], programs.bare_environment() | dict(variables),
                     STAGE_SECONDS)


def run_built(session: Session, executable: Path, *arguments: str,
              variables: Mapping[str, str] | None = None) -> Done:
    """A program this preset built, at run time: the bare environment with `variables`, and the emulator of an ARM64
    preset."""
    given = variables or {}
    if is_linux(session):
        emulator = ARM_EMULATOR if is_arm64(session) else ()
        return run_linux([*emulator, linux_path(executable), *arguments], given)
    return run_stage([executable, *arguments], programs.bare_environment() | dict(given), STAGE_SECONDS)


def executable_name(session: Session, target: str) -> str:
    return target if is_linux(session) else f"{target}.exe"


def find_target(session: Session, directory: Path, target: str) -> Path:
    name = executable_name(session, target)
    found = [path for path in directory.rglob(name) if path.is_file()]
    if len(found) != 1:
        raise BuildFailure([f"expected one {name} under {directory}, found {len(found)}"])
    return found[0]


def expected_build_type(session: Session) -> str:
    return "Debug" if session.preset in DEBUG_PRESETS else "Release"


def require_build_type(session: Session, cache: Path) -> None:
    """The configured preset has the build type the spec names for it."""
    found = cmake_cache.entry_value(cache, "CMAKE_BUILD_TYPE", "none")
    if found != expected_build_type(session):
        raise BuildFailure([f"{session.preset} is configured as {found}, and its build type is "
                            f"{expected_build_type(session)}"])


# -- the stages --------------------------------------------------------------------------------------------------------


def require_fetched(done: Done) -> None:
    """An archive neither held nor downloadable leaves a preset incomplete, not failed."""
    if done.returncode != 0 and DOWNLOAD_FAILURE in programs.output_of(done):
        raise Refusal("an archive is neither held in build/downloads nor downloadable")


def configure_arguments(session: Session, cache: Path) -> list[str]:
    """An existing cache is refused unless its tools are inside the roots, and then asked whether it is stale."""
    if not cache.is_file():
        return ["--preset", session.preset]
    held = pin_checks.held_tools(session, cache)
    fresh = ["--fresh"] if pin_checks.needs_fresh_configure(session, cache, held) else []
    return ["--preset", session.preset, *fresh]


def configure(session: Session) -> str:
    """The cache CMake writes is checked before anything is built."""
    cache = build_directory(session) / cmake_cache.CACHE_NAME
    if is_linux(session) and is_clang(session):
        pin_checks.require_linux_clang(session)
    done = run_cmake(session, *configure_arguments(session, cache))
    require_fetched(done)
    require_success("configure", done)
    if not cache.is_file():
        raise BuildFailure([f"configure left no {cache}"])
    pin_checks.check_configured(session, cache)
    require_build_type(session, cache)
    return ""


def require_no_command_line_warning(done: Done) -> None:
    """MSVC's command-line warnings are not errors under /WX (warning decision 17)."""
    warned = [line for line in programs.output_of(done).splitlines() if COMMAND_LINE_WARNING.search(line)]
    if warned:
        raise BuildFailure(["the compiler warned of its command line", *warned[:SHOWN_WARNINGS]])


def build(session: Session) -> str:
    configure(session)
    done = run_cmake(session, "--build", f"build/{session.preset}")
    require_success("build", done)
    # The viewer's preset builds fetched sources under switches of their own.
    if session.preset in PRESETS:
        require_no_command_line_warning(done)
    return ""


def smoke_problems(session: Session) -> list[str]:
    done = run_built(session, find_target(session, build_directory(session), SMOKE_TARGET))
    return [f"the smoke exited with {done.returncode}", *tail_of(done)] if done.returncode != 0 else []


def list_tests(session: Session) -> list[str]:
    done = run_built(session, find_target(session, build_directory(session), TESTS_TARGET), "--gtest_list_tests")
    require_success("the test list", done)
    return judging.listed_names(programs.text_of(done.stdout))


def run_suites(session: Session, suites: Sequence[str]) -> Done:
    pattern = "^(" + "|".join(re.escape(suite) for suite in suites) + ")$"
    variables = {} if session.test_filter is None else {FILTER_VARIABLE: session.test_filter}
    arguments = ["--test-dir", f"build/{session.preset}", "--no-tests=error", "--output-on-failure",
                 "--test-output-truncation", "head", "--parallel", str(SUITE_BOUND), "-R", pattern]
    return run_ctest(session, arguments, variables)


def picture_directory(preset: str) -> str:
    return f"build/{preset}/pictures"


def svg_tool(session: Session) -> pictures.Run:
    tool = find_target(session, build_directory(session), SVG_TARGET)
    return lambda *arguments: run_built(session, tool, *arguments).returncode


def picture_problems(session: Session) -> list[str]:
    cases = pictures.read_cases(toolchains.REPOSITORY)
    run = svg_tool(session)
    pictures.empty_directory(toolchains.REPOSITORY / picture_directory(session.preset))
    return pictures.check_problems(run, toolchains.REPOSITORY, picture_directory(session.preset), cases)


def parity_problems(session: Session) -> list[str]:
    """The parity check of one preset: what the program says, shown whole whatever it exits with, and a problem unless
    it exits 0. Its counts are no part of a suite's figure."""
    done = run_built(session, find_target(session, build_directory(session), PARITY_TARGET))
    print(programs.text_of(done.stdout), end="")
    if done.returncode == 0:
        return []
    return [f"the parity check exited with {done.returncode}", *last_lines(done.stderr)]


def unfiltered_problems(session: Session) -> list[str]:
    """What an unfiltered run proves beyond the suites: the smoke, the picture check, then parity with upstream."""
    return [*smoke_problems(session), *picture_problems(session), *parity_problems(session)]


def test(session: Session) -> str:
    """The preset's tests, judged as foundation decisions 29, 30 and 41 say, and unfiltered its smoke, pictures and
    parity check; the figure is the count and the reds."""
    filter_ = session.test_filter
    if filter_ is not None:
        judging.require_filter(filter_)
    reports = judging.report_directory(build_directory(session))
    judging.clear_reports(reports)
    # Gone until the picture check draws, so that a run that stops before it leaves nothing to compare.
    pictures.remove_directory(toolchains.REPOSITORY / picture_directory(session.preset))
    build(session)
    manifest = judging.read_manifest(toolchains.REPOSITORY)
    selected = judging.select(filter_, manifest)
    if not selected:
        raise BuildFailure([f"the filter selects no test of the manifest: {filter_}"])
    ran = run_suites(session, sorted({judging.suite_of(name) for name in selected}))
    listed = judging.select(filter_, list_tests(session))
    reported, unread = judging.read_reports(reports)
    judgement = judging.judge(toolchains.REPOSITORY, manifest, selected, listed, reported)
    beyond = unfiltered_problems(session) if filter_ is None else []
    problems = [*unread, *judgement.problems, *beyond]
    if problems:
        raise BuildFailure([f"{judgement.passed} passed", *problems, *tail_of(ran)])
    return f"{judgement.passed} passed, red: {' '.join(judgement.red) or 'none'}"


def render_of(cases: Sequence[pictures.Case]) -> Goal:
    """The goal of `render`: build, then draw these cases into an emptied directory beside a page of them."""

    def render(session: Session) -> str:
        build(session)
        directory = toolchains.REPOSITORY / RENDER_DIRECTORY
        pictures.empty_directory(directory)
        problems = pictures.draw_cases(svg_tool(session), toolchains.REPOSITORY, RENDER_DIRECTORY, cases)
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


def print_report(report: PresetReport) -> Verdict:
    for note in report.notes:
        print(f"  {note}")
    print(f"{report.preset}: {report.verdict.name} {report.figure}".rstrip())
    return report.verdict


def run_goal(goal: Goal, presets: Sequence[str], toolchain: Toolchain, test_filter: str | None = None) -> Verdict:
    """The goal on each preset in turn, each printed as it ends, and the worst of their verdicts: a concurrency bound
    waits for a measurement (verification decision 11)."""
    for preset in presets:
        require_preset(preset)
    verdicts: list[Verdict] = []
    for preset in presets:
        verdicts.append(print_report(perform(goal, Session(preset, toolchain, test_filter))))
    return worst(verdicts)


# -- the window --------------------------------------------------------------------------------------------------------


def tidy_window(session: Session) -> None:
    """The compiled analysis of the window's sources, against the headers the build fetched."""
    report = lint.window_report(session.toolchain, toolchains.REPOSITORY, WAIVERS)
    if report.findings:
        raise BuildFailure(lint.report_lines(report))
    if report.refusals:
        raise Refusal("; ".join(report.refusals))


def frame_case() -> pictures.Case:
    """The holed roster case the frame check opens (exit 6): the first the committed index names."""
    holed = [case for case in pictures.roster_cases(pictures.read_cases(toolchains.REPOSITORY))
             if case.suite == FRAME_SUITE]
    if not holed:
        raise Refusal(f"the committed index names no {FRAME_SUITE} roster case")
    return holed[0]


def run_frame_check(session: Session, case: pictures.Case, image: Path) -> None:
    """One run of the frame check's program, which must write the image."""
    program = find_target(session, build_directory(session), FRAME_TARGET)
    done = run_built(session, program, str(toolchains.REPOSITORY / case.path), str(image),
                     variables=window_variables())
    require_success("the frame check", done)
    if not image.is_file():
        raise BuildFailure([f"the frame check wrote no {image.relative_to(toolchains.REPOSITORY).as_posix()}"])


def check_frames(session: Session) -> str:
    """The frame check's program, run twice on a holed roster case: the two PNGs must hold the same bytes (exit 6 and
    7)."""
    case = frame_case()
    directory = toolchains.REPOSITORY / FRAME_DIRECTORY
    pictures.empty_directory(directory)
    first = directory / f"{case.case_id}.png"
    second = directory / f"{case.case_id}.second.png"
    run_frame_check(session, case, first)
    run_frame_check(session, case, second)
    if first.read_bytes() != second.read_bytes():
        raise BuildFailure([f"two runs of the frame check wrote different bytes: {first.name} and {second.name}"])
    return f"frame check held, {first.relative_to(toolchains.REPOSITORY).as_posix()} written"


def check_refusals(session: Session) -> None:
    """A bad argument opens no window: too many exits 2, and a case file that cannot be read exits 1 (viewer 19)."""
    viewer = find_target(session, build_directory(session), VIEWER_TARGET)
    unread = toolchains.REPOSITORY / FRAME_DIRECTORY / "no_such.case"
    for arguments, code in (((str(unread),), VIEWER_UNREAD_EXIT), (("a", "b"), VIEWER_USAGE_EXIT)):
        done = run_built(session, viewer, *arguments)
        if done.returncode != code:
            raise BuildFailure([f"the viewer given {' '.join(arguments)} exited with {done.returncode}, not {code}",
                                *tail_of(done)])


def sdl_version() -> str:
    header = (toolchains.REPOSITORY / lint_tidy.SDL_SOURCE / "include" / "SDL3" / "SDL_version.h").read_text(
        encoding="utf-8")
    return ".".join(re.search(rf"^#define SDL_{part}_VERSION\s+(\d+)", header, re.MULTILINE)[1]
                    for part in ("MAJOR", "MINOR", "MICRO"))


def imgui_version() -> str:
    header = (toolchains.REPOSITORY / lint_tidy.IMGUI_SOURCE / "imgui.h").read_text(encoding="utf-8")
    return re.search(r'^#define IMGUI_VERSION\s+"([^"]+)"', header, re.MULTILINE)[1]


def prove_window(session: Session) -> str:
    build(session)
    if not IS_WINDOWS:  # what it built stands in for the pins that a Windows build fetches (Linux workspace decision 13)
        print(f"built: SDL {sdl_version()}, Dear ImGui {imgui_version()}")
    tidy_window(session)
    figure = check_frames(session)
    check_refusals(session)
    return figure


def show_viewer_of(case_file: Path | None) -> Goal:
    """The goal of `viewer run`: build, then run the window on the case file given, or the starting input, until it is
    closed, with no limit on the time (viewer 16)."""

    def show(session: Session) -> str:
        build(session)
        arguments = [] if case_file is None else [str(case_file)]
        viewer = find_target(session, build_directory(session), VIEWER_TARGET)
        code = programs.stream([viewer, *arguments], programs.bare_environment() | window_variables(),
                               toolchains.REPOSITORY)
        if code != 0:
            raise BuildFailure([f"the viewer exited with {code}"])
        return "closed"

    return show


def run_viewer(toolchain: Toolchain, case_file: Path | None) -> Verdict:
    """`viewer run`: the window, for a person."""
    return print_report(perform(show_viewer_of(case_file), Session(VIEWER_PRESET, toolchain)))


def check_viewer(toolchain: Toolchain) -> Verdict:
    """`viewer check`: the viewer preset built, the window's sources tidied, and then the frame check."""
    return print_report(perform(prove_window, Session(VIEWER_PRESET, toolchain)))


def compare_pictures(presets: Sequence[str]) -> Verdict:
    """Every preset's pictures byte for byte the reference preset's. A preset with no directory drew nothing to compare,
    which leaves the comparison incomplete."""
    cases = pictures.roster_cases(pictures.read_cases(toolchains.REPOSITORY))
    directories = {preset: toolchains.REPOSITORY / picture_directory(preset) for preset in presets}
    undrawn = [preset for preset, directory in directories.items() if not directory.is_dir()]
    reference = toolchains.REPOSITORY / picture_directory(REFERENCE_PRESET)
    drawn = [directory for preset, directory in directories.items()
             if preset != REFERENCE_PRESET and preset not in undrawn]
    problems = [problem for directory in drawn if reference.is_dir()
                for problem in pictures.compare_problems(reference, directory, cases)]
    for line in [*(f"{preset}: no pictures to compare" for preset in undrawn), *problems]:
        print(f"  {line}")
    verdict = worst([Verdict.FAIL if problems else Verdict.PASS, Verdict.INCOMPLETE if undrawn else Verdict.PASS])
    print(f"pictures: {verdict.name}")
    return verdict
