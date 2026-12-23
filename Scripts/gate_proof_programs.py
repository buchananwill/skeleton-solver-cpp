"""The planted programs (foundation decision 35; warning decisions 15 and 16): every way a run can fail to hold, the
faults that must publish no report and the linker plants, built in a copy of the snapshot and run through CTest.
"""

from __future__ import annotations

import shutil
from collections.abc import Sequence
from pathlib import Path

import builds
import judging
import programs
import sessions
from gate_sites import (SNAPSHOT, WORK, build_directory, on, raise_problems, remove_tree, require, require_built,
                        require_fails, spelt)
from sessions import Session

ISSUE_NOTE = Path("Notes") / "core" / "ISSUE-planted.md"  # names every planted test
SILENT_NOTE = Path("Notes") / "core" / "ISSUE-silent.md"  # names none
RESULTS_MANIFEST = Path("tests") / "probes" / "planted_results_manifest.txt"
STALE_REPORT = ('<testsuites><testsuite name="skeleton.planted_exit"><testcase name="leaves" status="run" '
                'result="completed"/></testsuite></testsuites>')
# The suites whose report the runner keeps.
PUBLISHED = ("green", "red", "skip", "marked", "leak", "disabled", "note")
HOLDING = ("skeleton.planted_green.passes", "skeleton.planted_green.known", "skeleton.planted_skip.passes",
           "skeleton.planted_disabled.passes", "skeleton.planted_leak.b_after", "skeleton.planted_leak.d_after")
# What the judgement must say of the planted results, each by the problem it was planted to be.
PLANTED_PROBLEMS = (
    "in the manifest, not in the executable: skeleton.planted_green.absent",
    "in the executable, not in the manifest: skeleton.planted_green.unlisted",
    "skeleton.planted_red.unmarked: failed",
    "skeleton.planted_skip.skipped: skipped",
    "skeleton.planted_marked.passes_anyway: a known red that passes",
    "no report: skeleton.planted_exit.leaves",
    "no report: skeleton.planted_quick_exit.leaves",
    "no report: skeleton.planted_fatal.survives",
    "no report: skeleton.planted_fatal.aborts",
    "no report: skeleton.planted_empty.nothing",
    "no report: skeleton.planted_timeout.hangs",
    "disabled: skeleton.planted_disabled.DISABLED_off",
    "skeleton.planted_note.missing: no issue note at Notes/core/ISSUE-nowhere.md",
    f"skeleton.planted_note.unnamed: {SILENT_NOTE.as_posix()} does not name it",
    "skeleton.planted_leak.a_rounding: leaked the floating-point environment",
    "skeleton.planted_leak.c_flushing: leaked the floating-point environment",
)
TIMEOUT_TEXT = "Process terminated due to timeout"  # CMake's result for a program execute_process stopped
FAULTS = {
    "windows_msvc": ("access",),
    "windows_msvc_exceptions_rtti": ("access", "throw"),
    "linux_gcc_exceptions_rtti": ("throw",),
    "windows_clang_sanitised": ("heap", "signed", "at_exit"),
    "linux_clang_sanitised": ("heap", "signed", "at_exit"),
}
OVERFLOW_TEXT = "AddressSanitizer: heap-buffer-overflow"
# A sanitizer's fault must be named by its sanitizer; the others have no words of their own.
FAULT_DIAGNOSTICS = {"heap": OVERFLOW_TEXT, "signed": "runtime error: signed integer overflow",
                     "at_exit": OVERFLOW_TEXT}
CONTROL = "control"  # the faults' suite that must publish, so that the program is seen to run
RESULT_PRESETS = ("windows_msvc", "linux_gcc", "linux_arm64_gcc")
WINDOWS_LINKER_PRESETS = ("windows_msvc", "windows_clang")
LINUX_LINKER_PRESETS = ("linux_gcc", "linux_clang")


def suite(name: str) -> str:
    return f"skeleton.planted_{name}"


def planted_copy() -> Path:
    """The snapshot without its build, its tests' build file replaced by the planted programs'."""
    copy = WORK / "planted"
    remove_tree(copy)
    shutil.copytree(SNAPSHOT, copy, ignore=shutil.ignore_patterns("build", ".git"))
    shutil.copy(copy / "tests" / "probes" / "planted_tests.cmake", copy / "tests" / "CMakeLists.txt")
    (copy / ISSUE_NOTE).parent.mkdir(parents=True, exist_ok=True)
    manifest = judging.read_manifest_file(copy / RESULTS_MANIFEST)
    (copy / ISSUE_NOTE).write_text("".join(f"{name}\n" for name in manifest), encoding="utf-8")
    (copy / SILENT_NOTE).write_text("This note names no test.\n", encoding="utf-8")
    return copy


def configured(session: Session, copy: Path) -> Path:
    directory = build_directory(copy, session.preset)
    if not directory.is_dir():
        done = builds.run_cmake(session, "-S", spelt(session, copy), "--preset", session.preset)
        require(done.returncode == 0, f"{session.preset}: the planted copy did not configure", *sessions.tail_of(done))
    return directory


def built_planted(session: Session, copy: Path, program: str) -> Path:
    """The preset's build directory with the program built and no report in it."""
    directory = configured(session, copy)
    require_built(program, builds.run_cmake(session, "--build", spelt(session, directory), "--target", program))
    reports = judging.report_directory(directory)
    reports.mkdir(exist_ok=True)
    judging.clear_reports(reports)
    return directory


def run_planted(session: Session, directory: Path, suites: Sequence[str]) -> sessions.Done:
    """The suites through CTest, as the suites run."""
    pattern = "^(" + "|".join(suites) + ")$"
    return builds.run_ctest(session, ["--test-dir", spelt(session, directory), "--no-tests=error",
                                      "--output-on-failure", "-R", pattern], {})


def published(directory: Path) -> set[str]:
    return {path.stem for path in judging.report_directory(directory).glob("*.xml")}


def judged_problems(holding: Sequence[str], wanted: Sequence[str], problems: Sequence[str]) -> list[str]:
    """Each planted test judged otherwise than it was planted to be."""
    def is_said(text: str) -> bool:
        return any(text in problem for problem in problems)

    return ([f"undetected: {line}" for line in wanted if not is_said(line)]
            + [f"a holding test is a problem: {name}" for name in holding if is_said(name)])


def prove_results(session: Session, copy: Path) -> None:
    manifest = judging.read_manifest_file(copy / RESULTS_MANIFEST)
    directory = built_planted(session, copy, "planted_results")
    (judging.report_directory(directory) / f"{suite('exit')}.xml").write_text(STALE_REPORT, encoding="utf-8")
    ran = run_planted(session, directory, sorted({judging.suite_of(name) for name in manifest}))
    require_fails(f"{session.preset}: plain CTest over the planted results", ran)
    require(TIMEOUT_TEXT in " ".join(programs.output_of(ran).split()),
            f"undetected: {session.preset}: a suite's timeout", *sessions.tail_of(ran))
    wanted = set(map(suite, PUBLISHED))
    require(published(directory) == wanted,
            f"{session.preset}: published {sorted(published(directory))}, wanted {sorted(wanted)}")
    program = builds.find_target(session, directory, "planted_results")
    listed = judging.listed_names(programs.text_of(builds.run_built(session, program, "--gtest_list_tests").stdout))
    reported, unread = judging.read_reports(judging.report_directory(directory))
    judgement = judging.judge(copy, manifest, list(manifest), listed, reported)
    raise_problems([*unread, *judged_problems(HOLDING, PLANTED_PROBLEMS, judgement.problems)])


def prove_fault(session: Session, directory: Path, fault: str) -> None:
    """The fault's test is reached, its suite publishes nothing and the control beside it publishes."""
    ran = run_planted(session, directory, (suite(CONTROL), suite(fault)))
    require_fails(f"{session.preset}: plain CTest over the fault {fault}", ran, f"[ RUN      ] {suite(fault)}.")
    require(FAULT_DIAGNOSTICS.get(fault, "") in programs.output_of(ran),
            f"undetected: {session.preset}: the fault {fault} is not named", *sessions.tail_of(ran))
    require(published(directory) == {suite(CONTROL)},
            f"{session.preset}: with the fault {fault}, published {sorted(published(directory))}")


def prove_faults(session: Session, copy: Path, faults: Sequence[str]) -> None:
    for fault in faults:
        prove_fault(session, built_planted(session, copy, "planted_faults"), fault)


def prove_linux_linker(session: Session, copy: Path) -> None:
    directory = configured(session, copy)
    done = builds.run_cmake(session, "--build", spelt(session, directory), "--target", "planted_entry")
    require_fails(f"{session.preset}: the linker plant", done, "entry symbol")


def prove_windows_linker(session: Session, copy: Path) -> None:
    directory = configured(session, copy)
    done = builds.run_cmake(session, "--build", spelt(session, directory), "--target", "planted_import")
    require_fails(f"{session.preset}: the linker plant", done)
    said = programs.output_of(done)
    require("4217" in said or "locally defined symbol imported" in said,
            f"{session.preset}: the linker plant failed for another reason", *sessions.tail_of(done))


def prove_planted_programs(session: Session) -> str:
    copy = planted_copy()
    for preset in RESULT_PRESETS:
        prove_results(on(session, preset), copy)
    for preset, faults in FAULTS.items():
        prove_faults(on(session, preset), copy, faults)
    for preset in WINDOWS_LINKER_PRESETS:
        prove_windows_linker(on(session, preset), copy)
    for preset in LINUX_LINKER_PRESETS:
        prove_linux_linker(on(session, preset), copy)
    return "results, faults and linker plants each seen"
