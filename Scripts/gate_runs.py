"""The gate's stages that are no preset's: its preflight (foundation decision 27), the cited stage rows (single-loop proof
decision 5) and the ThreadSanitizer row (interactive demo exit decisions 21 and 23).
"""

from __future__ import annotations

import re
from collections.abc import Sequence

import builds
import gate_checks
import judging
import programs
import sessions
import toolchains
from gate_sites import TREE, WORK, built, on, output_of, raise_problems, require, run_words, spelt
from programs import Refusal
from sessions import Session

LINUX_TOOLS = ("cmake", "ctest", "ninja", "g++", "aarch64-linux-gnu-g++", "qemu-aarch64",
               toolchains.linux_llvm_tool("clang++"), toolchains.linux_llvm_tool("llvm-objdump"),
               toolchains.linux_llvm_tool("llvm-nm"))
UNREACHED_LIST = toolchains.REPOSITORY / "tools" / "oracle" / "solve_unreached.mjs"
CITED_ROW = re.compile(r"group\(STAGE_TEST,\s*'([^']+)'")
RACE_PROBE = "tests/probes/planted_race.cpp"
RACE_REPORT = "WARNING: ThreadSanitizer: data race"
ANY_REPORT = "WARNING: ThreadSanitizer"
SANITIZE_THREAD = "-fsanitize=thread"
PASSED_COUNT = re.compile(r"\[  PASSED  \] (\d+) tests?")


def missing_in_wsl(distribution: str, tools: Sequence[str]) -> list[str]:
    """Each tool the distribution cannot find, and `unshare -rn` where it cannot run."""
    programs.require_tool(sessions.WSL, [programs.WINDOWS])

    def runs(*words: str) -> bool:
        command = [sessions.WSL, "-d", distribution, "--exec", "env", "-i", *sessions.LINUX_VARIABLES, *words]
        return programs.run(command, programs.bare_environment()).returncode == 0

    if not runs("true"):
        return [f"the WSL distribution {distribution}"]
    missing = [tool for tool in tools if not runs("which", tool)]
    return missing + ([] if runs("unshare", "-rn", "true") else ["unshare -rn"])


def preflight(_session: Session) -> str:
    missing = missing_in_wsl(sessions.DISTRIBUTION, LINUX_TOOLS)
    if missing:
        raise Refusal(f"missing: {', '.join(missing)}")
    return "every tool found"


def cited_rows(text: str) -> list[str]:
    return CITED_ROW.findall(text)


def uncited(rows: Sequence[str], names: Sequence[str]) -> list[str]:
    return [f"a cited stage row is not in the manifest: {row}" for row in rows if row not in names]


def check_cited_rows(_session: Session) -> str:
    rows = cited_rows(UNREACHED_LIST.read_text(encoding="utf-8"))
    require(bool(rows), f"{UNREACHED_LIST.name} cites no stage row, so the check reads nothing")
    raise_problems(uncited(rows, list(judging.read_manifest(TREE))))
    return f"{len(rows)} cited rows in the manifest"


def prove_race_is_reported(session: Session) -> None:
    """The plant fails the row. A runtime that is absent or cannot start leaves it unrun, never passed."""
    directory = WORK / "thread_sanitizer"
    directory.mkdir(parents=True, exist_ok=True)
    executable = directory / "planted_race"
    done = run_words(session, [toolchains.linux_llvm_tool("clang++"), "-std=c++20", "-g", "-O1", SANITIZE_THREAD,
                               "-pthread", spelt(session, TREE / RACE_PROBE), "-o", spelt(session, executable)])
    if done.returncode != 0:
        raise Refusal(f"the thread sanitizer's runtime is absent from the pinned LLVM: {output_of(done).strip()}")
    ran = builds.run_built(session, executable)
    if RACE_REPORT in output_of(ran):
        return
    require(ran.returncode != 0, "the planted data race was not reported")
    raise Refusal(f"the thread sanitizer cannot start, exit {ran.returncode}: {output_of(ran).strip()}")


def thread_filter(names: Sequence[str]) -> str:
    return ":".join(f"{name}.*" for name in names)


def thread_checked(names: Sequence[str], groups: Sequence[str]) -> list[str]:
    """The manifest's tests in the groups, each group required to name one."""
    selected = {group: judging.select(group, names) for group in groups}
    empty = [group for group, tests in selected.items() if not tests]
    require(not empty, f"no test of the manifest under: {', '.join(empty)}")
    return [name for tests in selected.values() for name in tests]


def check_threads(session: Session) -> str:
    host = on(session, "linux_clang")
    prove_race_is_reported(host)
    directory = TREE / "build" / "thread_sanitizer"  # the gate's own, and no preset
    flags = f"{SANITIZE_THREAD} -g"
    steps = (
        ["-S", spelt(host, TREE), "-B", spelt(host, directory), "-G", "Ninja", "-DCMAKE_BUILD_TYPE=Release",
         f"-DCMAKE_CXX_COMPILER={toolchains.linux_llvm_tool('clang++')}", f"-DCMAKE_CXX_FLAGS={flags}",
         f"-DCMAKE_EXE_LINKER_FLAGS={SANITIZE_THREAD}"],
        ["--build", spelt(host, directory), "--target", builds.TESTS_TARGET])
    for step in steps:
        done = builds.run_cmake(host, *step)
        require(done.returncode == 0, "the thread-sanitised build failed", output_of(done))
    selected = thread_checked(list(judging.read_manifest(TREE)), gate_checks.THREAD_CHECKED_TESTS)
    ran = builds.run_built(host, built(host, directory, builds.TESTS_TARGET),
                           f"--gtest_filter={thread_filter(gate_checks.THREAD_CHECKED_TESTS)}")
    output = output_of(ran)
    passed = PASSED_COUNT.search(output)
    require(ran.returncode == 0 and ANY_REPORT not in output, f"exit {ran.returncode} under the thread sanitizer",
            *sessions.tail_of(ran))
    require(passed is not None and int(passed[1]) == len(selected),
            f"{passed[1] if passed else 'no'} tests passed of the {len(selected)} selected")
    return f"{len(selected)} passed, the planted race reported"
