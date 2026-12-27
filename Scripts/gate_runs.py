"""The gate's stages that are no preset's: its preflight (foundation decision 27), the cited stage rows (single-loop proof
decision 5) and the ThreadSanitizer row (interactive demo exit decisions 21 and 23), which runs the parity check too
(SSC.D660).
"""

from __future__ import annotations

import re
from collections.abc import Sequence
from pathlib import Path

import builds
import gate_checks
import gate_objects
import hosts
import judging
import programs
import sessions
from gate_sites import SNAPSHOT, WORK, cmake_build, compiler_of, on, raise_problems, require, run_words, spelt
from programs import Refusal
from sessions import Session

LINUX_TOOLS = ("cmake", "ctest", "ninja", "g++", "aarch64-linux-gnu-g++", "qemu-aarch64",
               hosts.LINUX_SIDE.tool("clang++"), hosts.LINUX_SIDE.tool("llvm-objdump"),
               hosts.LINUX_SIDE.tool("llvm-nm"))
UNREACHED_LIST = "tools/oracle/solve_unreached.mjs"
CITED_ROW = re.compile(r"group\(\s*STAGE_TEST,\s*'([^']+)'")
STAGE_GROUP = re.compile(r"group\(\s*STAGE_TEST\b")
STAGE_ROW_PREFIXES = ("skeleton.solve_stages.", "skeleton.wavefront_invariants.")
RACE_PROBE = "tests/probes/planted_race.cpp"
RACE_REPORT = "WARNING: ThreadSanitizer: data race"
ANY_REPORT = "WARNING: ThreadSanitizer"
SANITIZE_THREAD = "-fsanitize=thread"
THREAD_BUILD = "thread_sanitizer"  # the gate's own build of the snapshot, and no preset
THREAD_TARGETS = (builds.TESTS_TARGET, builds.PARITY_TARGET)
RUNTIME_SYMBOL = "__tsan_init"
PASSED_COUNT = re.compile(r"\[  PASSED  \] (\d+) tests?")


def missing_in_wsl(distribution: str, tools: Sequence[str]) -> list[str]:
    """Each tool the distribution cannot find, and `unshare -rn` where it cannot run."""
    programs.require_tool(hosts.host_api.WSL, [hosts.host_api.WINDOWS])

    def runs(*words: str) -> bool:
        return sessions.run_wsl(words, {}, distribution).returncode == 0

    try:
        is_present = runs("true")
    except Refusal:  # wsl.exe's own failure, which a distribution it does not have is
        is_present = False
    if not is_present:
        return [f"the WSL distribution {distribution}"]
    missing = [tool for tool in tools if not runs("which", tool)]
    return missing + ([] if runs("unshare", "-rn", "true") else ["unshare -rn"])


def preflight(_session: Session) -> str:
    missing = missing_in_wsl(sessions.DISTRIBUTION, LINUX_TOOLS)
    if missing:
        raise Refusal(f"missing: {', '.join(missing)}")
    return "every tool found"


def cited_rows(text: str) -> list[str]:
    """The row each stage-test group of the unreached list cites. A `no_row` group cites an issue note, and no row."""
    rows = CITED_ROW.findall(text)
    require(len(rows) == len(STAGE_GROUP.findall(text)), "a stage-test group whose row the check cannot read")
    return rows


def uncited(rows: Sequence[str], names: Sequence[str]) -> list[str]:
    stage_rows = {name for name in names if name.startswith(STAGE_ROW_PREFIXES)}
    return [f"a cited row is no stage row of the manifest: {row}" for row in rows if row not in stage_rows]


def check_cited_rows(_session: Session) -> str:
    rows = cited_rows((SNAPSHOT / UNREACHED_LIST).read_text(encoding="utf-8"))
    require(bool(rows), f"{UNREACHED_LIST} cites no stage row, so the check reads nothing")
    raise_problems(uncited(rows, list(judging.read_manifest(SNAPSHOT))))
    return f"{len(rows)} cited rows in the manifest"


def prove_race_is_reported(session: Session) -> None:
    """The plant fails the row. A runtime that is absent or cannot start leaves it unrun, never passed."""
    directory = WORK / THREAD_BUILD
    directory.mkdir(parents=True, exist_ok=True)
    executable = directory / "planted_race"
    done = run_words(session, [compiler_of(session).path, "-std=c++20", "-g", "-O1", SANITIZE_THREAD, "-pthread",
                               spelt(session, SNAPSHOT / RACE_PROBE), "-o", spelt(session, executable)])
    if done.returncode != 0:
        said = "\n".join(sessions.tail_of(done))
        raise Refusal(f"the thread sanitizer's runtime is absent from the pinned LLVM: {said}")
    ran = builds.run_built(session, executable)
    if RACE_REPORT in programs.output_of(ran):
        return
    require(ran.returncode != 0, "the planted data race was not reported")
    said = "\n".join(sessions.tail_of(ran))
    raise Refusal(f"the thread sanitizer cannot start, exit {ran.returncode}: {said}")


def thread_filter(names: Sequence[str]) -> str:
    return ":".join(f"{name}.*" for name in names)


def thread_checked(names: Sequence[str], groups: Sequence[str]) -> list[str]:
    """The manifest's tests in the groups, each group required to name one."""
    selected = {group: judging.select(group, names) for group in groups}
    empty = [group for group, tests in selected.items() if not tests]
    require(not empty, f"no test of the manifest under: {', '.join(empty)}")
    return [name for tests in selected.values() for name in tests]


def uninstrumented(entries: Sequence[dict[str, str]]) -> list[str]:
    """Each source of the row's build that the thread sanitizer does not instrument."""
    problems = [f"compiled without {SANITIZE_THREAD}: {entry['file']}" for entry in entries
                if SANITIZE_THREAD not in entry["command"]]
    return problems if entries else ["the thread-sanitised build compiled nothing"]


def build_thread_checked(host: Session) -> dict[str, Path]:
    """The tests and the parity check built with the thread sanitizer, each source seen to be instrumented and the
    runtime linked into each."""
    directory = SNAPSHOT / "build" / THREAD_BUILD
    definitions = ["-DCMAKE_BUILD_TYPE=Release", f"-DCMAKE_CXX_COMPILER={compiler_of(host).path}",
                   f"-DCMAKE_CXX_FLAGS={SANITIZE_THREAD} -g", f"-DCMAKE_EXE_LINKER_FLAGS={SANITIZE_THREAD}"]
    for target in THREAD_TARGETS:
        cmake_build(host, SNAPSHOT, directory, definitions, "the thread-sanitised build", target=target)
    raise_problems(uninstrumented(gate_objects.database(THREAD_BUILD)))
    built = {target: builds.find_target(host, directory, target) for target in THREAD_TARGETS}
    for target, executable in built.items():
        symbols = gate_objects.llvm_output(host, "llvm-nm", "--defined-only", spelt(host, executable))
        require(RUNTIME_SYMBOL in symbols, f"{target} defines no {RUNTIME_SYMBOL}, so no thread sanitizer is linked")
    return built


def require_unreported(ran: sessions.Done, what: str) -> None:
    """The program exited 0 with no report of the thread sanitizer."""
    require(ran.returncode == 0 and ANY_REPORT not in programs.output_of(ran),
            f"{what}: exit {ran.returncode} under the thread sanitizer", *sessions.tail_of(ran))


def require_race_free(ran: sessions.Done, selected: int) -> None:
    require_unreported(ran, builds.TESTS_TARGET)
    output = programs.output_of(ran)
    passed = PASSED_COUNT.search(output)
    require(passed is not None and int(passed[1]) == selected,
            f"{passed[1] if passed else 'no'} tests passed of the {selected} selected")


def check_threads(session: Session) -> str:
    host = on(session, "linux_clang")
    prove_race_is_reported(host)
    built = build_thread_checked(host)
    selected = thread_checked(list(judging.read_manifest(SNAPSHOT)), gate_checks.THREAD_CHECKED_TESTS)
    ran = builds.run_built(host, built[builds.TESTS_TARGET],
                           f"--gtest_filter={thread_filter(gate_checks.THREAD_CHECKED_TESTS)}")
    require_race_free(ran, len(selected))
    require_unreported(builds.run_built(host, built[builds.PARITY_TARGET]), builds.PARITY_TARGET)
    return f"{len(selected)} passed, the parity check race-free, the planted race reported"
