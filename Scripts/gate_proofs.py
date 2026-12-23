"""The gate's proof of its own detectors on plants (foundation decision 35; warning decisions 14 to 17; single-loop proof
decision 26; interactive demo exit decision 10). The source checks' plants are `gate_plants`', the picture check's are
tooling tests, and the ThreadSanitizer row proves itself.

Every plant is made in the snapshot or a copy of it, which the gate owns, and runs after the stages that read what it
changes.
"""

from __future__ import annotations

import math
import re
import shutil
from collections.abc import Sequence
from pathlib import Path

import builds
import gate_objects
import gate_runs
import judging
import lint
import pictures
import programs
import sessions
from gate_hosts import (REFUSED, ROWS, copy_solver, library_sources, plain_host, refusal_problem)
from gate_sites import (TOOLCHAIN_PRESETS, TREE, WORK, build_directory, build_target, built, compile_entry, on,
                        output_of, planted, raise_problems, remove_tree, replaced, require, run_words, spelt)
from lint_files import VIEWER_PRESET
from sessions import BuildFailure, Session

FMA_PRESETS = ("windows_msvc_fma", "windows_clang_fma", "linux_gcc_fma", "linux_clang_fma")
GUARD_PRESETS = (*FMA_PRESETS, *gate_objects.ARM64_PRESETS)
MODE_PRESETS = (*TOOLCHAIN_PRESETS, *(preset for preset in builds.PRESETS if preset.endswith("_exceptions_rtti")))
GUARD_INCLUDES = re.compile(r'(?m)^#include "fp_guard(_end)?\.h"\n')
END_INCLUDE = re.compile(r'(?m)^#include "fp_guard_end\.h"\n')
NONZERO_COORDINATE = re.compile(r"(?m)^(node \d+ (?:0 )?)((?!0 |0$)\S+)")
REFUSALS = re.compile(r"(?m)^(#error|static_assert).*$")
COMMAND_LINE_WARNING = builds.COMMAND_LINE_WARNING
PROBES = TREE / "tests" / "probes"
MODE_SOURCE = "version_tests.cpp"  # any one test source of the compile database
ISSUE_NOTE = Path("Notes") / "core" / "ISSUE-planted.md"
STALE_REPORT = ('<testsuites><testsuite name="skeleton.planted_exit"><testcase name="leaves" status="run" '
                'result="completed"/></testsuite></testsuites>')
RESULT_SUITES = ("green", "red", "skip", "marked", "exit", "quick_exit", "fatal", "empty", "leak")
PUBLISHED = ("green", "red", "skip", "marked", "leak")  # the suites whose report the runner keeps
HOLDING = ("skeleton.planted_green.passes", "skeleton.planted_green.known", "skeleton.planted_skip.passes",
           "skeleton.planted_leak.b_after", "skeleton.planted_leak.d_after")
FAULTS = {
    "windows_msvc": ("access",),
    "windows_msvc_exceptions_rtti": ("access", "throw"),
    "linux_gcc_exceptions_rtti": ("throw",),
    "windows_clang_sanitised": ("heap", "signed", "at_exit"),
    "linux_clang_sanitised": ("heap", "signed", "at_exit"),
}
RESULT_PRESETS = ("windows_msvc", "linux_gcc", "linux_arm64_gcc")


def suite(name: str) -> str:
    return f"skeleton.planted_{name}"


def require_fails(what: str, done: sessions.Done, saying: str = "") -> None:
    require(done.returncode != 0 and saying in output_of(done), f"undetected: {what}", output_of(done)[-2000:])


def require_built(what: str, done: sessions.Done) -> None:
    require(done.returncode == 0, f"{what} did not build", output_of(done)[-4000:])


# -- the parity check --------------------------------------------------------------------------------------------------


def changed_by_one_bit(text: str) -> str:
    """The first coordinate that is not zero, among the record's nodes, moved one unit in the last place."""
    def moved(found: re.Match[str]) -> str:
        return f"{found[1]}{math.nextafter(float(found[2]), math.inf)!r}"

    return NONZERO_COORDINATE.sub(moved, text, count=1)


def red_case(manifest: dict[str, str | None], cases: Sequence[pictures.Case]) -> pictures.Case:
    """A single-loop case that a known red names."""
    for case in cases:
        if case.suite == "single" and any(issue and name.endswith(f".{case.case_id}")
                                          for name, issue in manifest.items()):
            return case
    raise BuildFailure(["no single-loop case is a known red, so its plant cannot be made"])


def prove_parity(session: Session) -> str:
    host = on(session, builds.REFERENCE_PRESET)
    parity = built(host, build_directory(TREE, host.preset), builds.PARITY_TARGET)
    cases = pictures.read_cases(TREE)
    sound = next(case for case in cases if case.case_id == "single_square")
    known = red_case(judging.read_manifest(TREE), cases)
    for case in (sound, known):
        with planted([TREE / case.path], changed_by_one_bit):
            require_fails(f"one changed bit in {case.case_id}", builds.run_built(host, parity), "differs")
    missing = TREE / sound.path
    kept = missing.read_bytes()
    missing.unlink()
    try:
        require_fails("a missing case", builds.run_built(host, parity))
    finally:
        missing.write_bytes(kept)
    return "a changed bit and a missing case each fail"


# -- the guard, the refusals and the smoke -----------------------------------------------------------------------------


def guarded_sources() -> list[Path]:
    return library_sources(TREE)


def without_guard(session: Session) -> None:
    """Neither include: the default environment test fails, and on ARM64 the archive holds a fused instruction."""
    with planted(guarded_sources(), lambda text: GUARD_INCLUDES.sub("", text)):
        require_built(f"{session.preset} without the guard", build_target(session, TREE, builds.TESTS_TARGET))
        tests = built(session, build_directory(TREE, session.preset), builds.TESTS_TARGET)
        require_fails(f"{session.preset} without the guard: the default environment test",
                      builds.run_built(session, tests, "--gtest_filter=skeleton.fp_environment.default"))
        if session.preset in gate_objects.ARM64_PRESETS:
            found = gate_objects.archive_problems(session, session.preset, gate_objects.ARCHIVES[0])
            require(any("fused instruction" in each for each in found),
                    f"undetected: {session.preset} without the guard has no fused instruction")


def without_guard_end(session: Session) -> None:
    """No end include: the host's mode is not given back, and the smoke says so."""
    with planted(guarded_sources(), lambda text: END_INCLUDE.sub("", text)):
        require_built(f"{session.preset} without the end", build_target(session, TREE, builds.SMOKE_TARGET))
        smoke = built(session, build_directory(TREE, session.preset), builds.SMOKE_TARGET)
        require_fails(f"{session.preset} without the guard's end: the smoke", builds.run_built(session, smoke))


def prove_guard(session: Session) -> str:
    for preset in GUARD_PRESETS:
        without_guard(on(session, preset))
        without_guard_end(on(session, preset))
    return f"seen on {len(GUARD_PRESETS)} presets"


def prove_refusals(session: Session) -> str:
    """With no refusals in the guard, each refused row of the host-flag table reports that it was not refused."""
    copy = WORK / "no_refusals"
    copy_solver(TREE, copy)
    cases = [(on(session, preset), row) for row in ROWS if row.wanted == REFUSED for preset in row.presets]
    with planted([copy / "solver" / "src" / "fp_guard.h"], lambda text: REFUSALS.sub("", text)):
        problems = [f"undetected: {host.preset} with {row.flag} still refused" for host, row in cases
                    if refusal_problem(host, copy, row) is None]
    raise_problems(problems)
    return f"{len(cases)} rows report not refused"


def prove_smoke_macros(session: Session) -> str:
    host = on(session, "windows_msvc")
    source = TREE / "solver" / "src" / "fp_environment.cpp"
    edit = replaced("(std::numeric_limits<double>::min)()", "std::numeric_limits<double>::min()")
    with planted([source], edit):
        require_fails("an unparenthesised min under <windows.h>", build_target(host, TREE, builds.SMOKE_TARGET))
    return "the smoke refuses an unparenthesised min"


def prove_lone_include(session: Session) -> str:
    """A library source that includes from tests/ does not build in a copy of solver/ alone."""
    copy = WORK / "outside_include"
    copy_solver(TREE, copy)
    host = on(session, "windows_msvc")
    source = copy / "solver" / "src" / "fp_environment.cpp"
    edit = replaced('#include "fp_environment.h"\n', '#include "fp_environment.h"\n#include "../../tests/suites.h"\n')
    with planted([source], edit):
        try:
            plain_host(host, copy)
        except BuildFailure:
            return "the copy refuses an include from tests/"
    raise BuildFailure(["undetected: a copy of solver/ built with an include from tests/"])


def prove_unity(session: Session) -> str:
    """A library function returning std::inner_product fuses in the unity probe, whose scan must say so."""
    source = TREE / "solver" / "src" / "vector_math.cpp"
    function = ("namespace skeleton_solver::detail\n{\ndouble planted_inner(std::array<double, 2> const& left, "
                "std::array<double, 2> const& right)\n{\n    return std::inner_product(left.begin(), left.end(), "
                "right.begin(), 0.0);\n}\n}\n\n")
    with planted([source], replaced('#include "fp_guard_end.h"', f'{function}#include "fp_guard_end.h"')):
        require(any("fused instruction" in each for each in gate_objects.unity_problems(session)),
                "undetected: std::inner_product in the unity probe")
    return "the planted std::inner_product is found"


# -- the build modes and the warnings ----------------------------------------------------------------------------------


def mode_entry(preset: str) -> dict[str, str]:
    found = [entry for entry in gate_objects.database(preset)
             if entry["file"].replace("\\", "/").endswith(f"/tests/{MODE_SOURCE}")]
    require(len(found) == 1, f"{preset}: the compile database names {MODE_SOURCE} {len(found)} times")
    return found[0]


def against_mode(preset: str) -> list[tuple[str, ...]]:
    """Each switch set against the preset's mode, which the forced check must refuse."""
    is_on = gate_objects.expects_exceptions_and_rtti(preset)
    if "msvc" in preset:
        return [("/EHs-c-",), ("/GR-",)] if is_on else [("/EHsc",), ("/GR",)]
    return [("-fno-exceptions",), ("-fno-rtti",)] if is_on else [("-fexceptions",), ("-frtti",)]


def prove_build_mode(session: Session, preset: str) -> None:
    host = on(session, preset)
    entry = mode_entry(preset)
    for flags in against_mode(preset):
        require_fails(f"{preset} with {flags[0]}", compile_entry(host, entry, extra=flags))
    is_on = gate_objects.expects_exceptions_and_rtti(preset)
    wanted, other = (f"{gate_objects.EXPECTED_MODE}{int(value)}" for value in (is_on, not is_on))
    require(wanted in entry["command"], f"{preset}: the entry does not define {wanted}")
    swapped = entry | {"command": entry["command"].replace(wanted, other)}
    require_fails(f"{preset} expecting the other mode", compile_entry(host, swapped))
    unforced = entry | {"command": entry["command"].replace(gate_objects.FORCED_CHECK, "absent")}
    require(bool(gate_objects.mode_problems(preset, [unforced])), f"undetected: {preset} without the forced check")
    if not is_on:
        require_fails(f"{preset} with a try", compile_entry(host, entry, source=PROBES / "planted_try.cpp"))


def prove_modes(session: Session) -> str:
    for preset in MODE_PRESETS:
        prove_build_mode(session, preset)
    return f"refused on {len(MODE_PRESETS)} presets"


def prove_warnings(session: Session) -> str:
    """The switch plant on every preset, and MSVC's command-line warning, which /WX lets by."""
    for preset in builds.PRESETS:
        host = on(session, preset)
        done = compile_entry(host, mode_entry(preset), source=PROBES / "planted_switch.cpp")
        is_msvc = "msvc" in preset
        require_fails(f"{preset}: the planted switch", done, "C4061" if is_msvc else "switch-enum")
        if is_msvc:
            warned = compile_entry(host, mode_entry(preset), extra=("/wd999999",))
            require(COMMAND_LINE_WARNING.search(output_of(warned)) is not None,
                    f"undetected: {preset} printed no command-line warning", output_of(warned)[-2000:])
    return f"seen on {len(builds.PRESETS)} presets"


# -- planted programs --------------------------------------------------------------------------------------------------


def planted_copy() -> Path:
    """The snapshot without its build, its tests' build file replaced by the planted programs'."""
    copy = WORK / "planted"
    remove_tree(copy)
    shutil.copytree(TREE, copy, ignore=shutil.ignore_patterns("build", ".git"))
    shutil.copy(copy / "tests" / "probes" / "planted_tests.cmake", copy / "tests" / "CMakeLists.txt")
    note = copy / ISSUE_NOTE
    note.parent.mkdir(parents=True, exist_ok=True)
    manifest = judging.read_manifest_text(copy / "tests" / "probes" / "planted_results_manifest.txt")
    note.write_text("".join(f"{name}\n" for name in manifest), encoding="utf-8")
    return copy


def configured(session: Session, copy: Path) -> Path:
    directory = build_directory(copy, session.preset)
    if not directory.is_dir():
        done = builds.run_cmake(session, "-S", spelt(session, copy), "--preset", session.preset)
        require(done.returncode == 0, f"{session.preset}: the planted copy did not configure", output_of(done)[-4000:])
    return directory


def run_planted(session: Session, copy: Path, program: str, suites: Sequence[str]) -> tuple[Path, sessions.Done]:
    """Build the program and run the suites through CTest, as the suites run."""
    directory = configured(session, copy)
    require_built(program, builds.run_cmake(session, "--build", spelt(session, directory), "--target", program))
    reports = judging.report_directory(directory)
    reports.mkdir(exist_ok=True)
    judging.clear_reports(reports)
    if program == "planted_results":
        (reports / f"{suite('exit')}.xml").write_text(STALE_REPORT, encoding="utf-8")
    pattern = "^(" + "|".join(map(suite, suites)) + ")$"
    ran = builds.run_ctest(session, ["--test-dir", spelt(session, directory), "--no-tests=error", "-R", pattern], {})
    return directory, ran


def published(directory: Path) -> set[str]:
    return {path.stem for path in judging.report_directory(directory).glob("*.xml")}


def judged_problems(holding: Sequence[str], failing: Sequence[str], problems: Sequence[str]) -> list[str]:
    """Each planted test judged otherwise than it was planted to be."""
    def is_named(name: str) -> bool:
        return any(name in problem for problem in problems)

    return ([f"undetected: {name}" for name in failing if not is_named(name)]
            + [f"a holding test is a problem: {name}" for name in holding if is_named(name)])


def prove_results(session: Session, copy: Path) -> None:
    manifest = judging.read_manifest_text(copy / "tests" / "probes" / "planted_results_manifest.txt")
    directory, ran = run_planted(session, copy, "planted_results", RESULT_SUITES)
    require_fails(f"{session.preset}: plain CTest over the planted results", ran)
    wanted = set(map(suite, PUBLISHED))
    require(published(directory) == wanted,
            f"{session.preset}: published {sorted(published(directory))}, wanted {sorted(wanted)}")
    program = built(session, directory, "planted_results")
    listed = judging.listed_names(programs.text_of(builds.run_built(session, program, "--gtest_list_tests").stdout))
    reported, unread = judging.read_reports(judging.report_directory(directory))
    judgement = judging.judge(copy, manifest, list(manifest), listed, reported)
    failing = [name for name in manifest if name not in HOLDING]
    raise_problems([*unread, *judged_problems(HOLDING, failing, judgement.problems)])


def prove_faults(session: Session, copy: Path, suites: Sequence[str]) -> None:
    directory, ran = run_planted(session, copy, "planted_faults", suites)
    require_fails(f"{session.preset}: plain CTest over the faults", ran)
    require(not published(directory), f"{session.preset}: a fault published {sorted(published(directory))}")


def prove_linker(session: Session, copy: Path) -> None:
    configured(session, copy)
    linux = sessions.is_linux(session)
    program, said = ("planted_entry", "entry symbol") if linux else ("planted_import", "")
    directory = build_directory(copy, session.preset)
    done = builds.run_cmake(session, "--build", spelt(session, directory), "--target", program)
    require_fails(f"{session.preset}: the linker plant", done, said)
    if not linux:
        require("4217" in output_of(done) or "locally defined symbol imported" in output_of(done),
                f"{session.preset}: the linker plant failed for another reason", output_of(done)[-2000:])


def prove_planted_programs(session: Session) -> str:
    copy = planted_copy()
    for preset in RESULT_PRESETS:
        prove_results(on(session, preset), copy)
    for preset, suites in FAULTS.items():
        prove_faults(on(session, preset), copy, suites)
    for preset in ("windows_msvc", "windows_clang", "linux_gcc", "linux_clang"):
        prove_linker(on(session, preset), copy)
    return "results, faults and linker plants each seen"


# -- the window --------------------------------------------------------------------------------------------------------


def prove_wrong_hash(session: Session) -> None:
    lists = TREE / "demo" / "third_party" / "CMakeLists.txt"
    directory = TREE / "build" / "wrong_hash"
    edit = lambda text: re.sub(r"SHA256=[0-9a-f]{64}", "SHA256=" + "0" * 64, text, count=1)
    with planted([lists], edit):
        done = builds.run_cmake(session, "-S", str(TREE), "--preset", VIEWER_PRESET, "-B", str(directory))
        require(done.returncode != 0 and "hash" in output_of(done).casefold(), "undetected: a wrong hash",
                output_of(done)[-2000:])


def prove_frame_assertion(session: Session) -> None:
    source = TREE / "tests" / "viewer_check" / "main.cpp"
    edit = replaced("SDL_WINDOW_HIDDEN) != 0;", "SDL_WINDOW_HIDDEN) == 0;")
    with planted([source], edit):
        require_built("the planted frame check", build_target(session, TREE, builds.FRAME_TARGET))
        program = built(session, build_directory(TREE, VIEWER_PRESET), builds.FRAME_TARGET)
        image = WORK / "planted_frame.png"
        image.parent.mkdir(parents=True, exist_ok=True)
        done = builds.run_built(session, program, str(TREE / builds.frame_case().path), str(image))
        require_fails("a failed assertion of the frame check", done, "shown")


def prove_window_tidy(session: Session) -> None:
    source = TREE / "tests" / "viewer_check" / "main.cpp"
    with planted([source], lambda text: f"{text}\nint PlantedName();\n"):
        report = lint.window_report(session.toolchain, TREE, ())
        require(any(finding.check == "readability-identifier-naming" for finding in report.findings),
                "undetected: a tidy violation in the window's sources")


def prove_window(session: Session) -> str:
    host = on(session, VIEWER_PRESET)
    prove_frame_assertion(host)
    prove_window_tidy(host)
    prove_wrong_hash(host)
    return "a wrong hash, a failed assertion and a tidy violation each fail"


# -- preflight and isolation -------------------------------------------------------------------------------------------


def interfaces(device_table: str) -> list[str]:
    """The interfaces /proc/net/dev lists, which is the reading process's own network namespace."""
    return [line.split(":")[0].strip() for line in device_table.splitlines() if ":" in line]


def prove_preflight(session: Session) -> str:
    require(bool(gate_runs.missing_in_wsl("skeleton_solver_no_such_distribution", ())),
            "undetected: a nonexistent distribution")
    require("skeleton_solver_no_such_tool" in gate_runs.missing_in_wsl(sessions.DISTRIBUTION,
                                                                      ("skeleton_solver_no_such_tool",)),
            "undetected: a nonexistent tool")
    host = on(session, "linux_gcc")
    words = ["cat", "/proc/net/dev"]
    inside = interfaces(programs.text_of(run_words(host, words, isolated=True).stdout))
    outside = interfaces(programs.text_of(run_words(host, words).stdout))
    require(inside == ["lo"] and len(outside) > 1, f"isolation is not proved: inside {inside}, outside {outside}")
    return "a missing tool and distribution are named; only lo inside"
