"""The merge gate (foundation decisions 25 to 35 and 38; verification decision 5): a snapshot of the tree, and every
stage run on it in turn.

`check-full`, the fifteen presets and `viewer check` run as the snapshot's own `dev.py`, so the gate judges them exactly
as a person does. The tooling tests run on the repository's scripts. A stage that fails or cannot run does not stop the
rest.
"""

from __future__ import annotations

import shutil
import sys
from collections.abc import Sequence
from pathlib import Path

import builds
import gate_hosts
import gate_objects
import gate_proof_guard
import gate_proof_programs
import gate_proof_window
import gate_proofs
import gate_runs
import judging
import lint_files
import programs
import tree_state
from gate_sites import GATE, SNAPSHOT, remove_tree
from programs import Refusal
from sessions import BuildFailure, Session
from toolchains import REPOSITORY, Toolchain
from verdicts import Verdict, verdict_of, worst

ROOT_FILES = ("CMakeLists.txt", "CMakePresets.json", lint_files.FORMAT_CONFIG, lint_files.TIDY_CONFIG,
              ".gitattributes", ".gitignore", "LICENSE")
# Scripts is what the snapshot's operations run, and the difference register is what the parity check reads.
DIRECTORIES = ("cmake/", "solver/", "tests/", "demo/", "tools/oracle_reader/", "Scripts/")
REGISTER = "Notes/core/difference-register.md"
# What the tooling stage reads on the repository beyond the snapshot, whose PASS is so of the commit the gate reports.
TOOLING_READS = (".claude/", "AGENTS.md", "CLAUDE.md", "Notes/")
DOWNLOADS = Path("build") / "downloads"
IDENTITY = ("-c", "user.name=gate", "-c", "user.email=gate@localhost")


def is_snapshotted(name: str) -> bool:
    return (name in ROOT_FILES or name.startswith(DIRECTORIES) or name in (REGISTER, gate_runs.UNREACHED_LIST)
            or lint_files.is_cpp(name) or judging.ISSUE_NOTE.fullmatch(name) is not None)


def is_judged(name: str) -> bool:
    """Whether a change to the path keeps a run from passing (foundation decision 36)."""
    return is_snapshotted(name) or name.startswith(TOOLING_READS)


def make_snapshot() -> None:
    """Delete build/gate/ and nothing else, copy the tree into it and make it a repository, which the operations it
    runs list their files from. The held archives are copied too: they are hashed input and no reused result."""
    remove_tree(GATE)
    for name in filter(is_snapshotted, lint_files.listed_files(REPOSITORY)):
        (SNAPSHOT / name).parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(REPOSITORY / name, SNAPSHOT / name)
    if (REPOSITORY / DOWNLOADS).is_dir():
        shutil.copytree(REPOSITORY / DOWNLOADS, SNAPSHOT / DOWNLOADS)
    programs.git(SNAPSHOT, "init", "-q")
    programs.git(SNAPSHOT, "add", "-A")
    programs.git(SNAPSHOT, *IDENTITY, "commit", "-q", "-m", "the gate's snapshot")


def operation(root: Path, *words: str) -> builds.Goal:
    """One `dev.py` operation of the tree at `root`, its verdict this stage's."""

    def run(session: Session) -> str:
        command = [sys.executable, "-B", root / "Scripts" / "dev.py", *words]
        verdict = verdict_of(programs.stream(command, session.toolchain.environment, root))
        if verdict is Verdict.FAIL:
            raise BuildFailure([f"{' '.join(words)} failed, as shown above"])
        if verdict is Verdict.INCOMPLETE:
            raise Refusal(f"{' '.join(words)} could not run to its end, as shown above")
        return " ".join(words)

    return run


def stages() -> Sequence[tuple[str, builds.Goal]]:
    """In order: what builds comes before what reads it, and the plants, which change the snapshot, come last."""
    return (
        ("preflight", gate_runs.preflight),
        ("check_full", operation(SNAPSHOT, "check-full")),
        ("tooling", operation(REPOSITORY, "tooling")),
        ("cited_rows", gate_runs.check_cited_rows),
        ("presets", operation(SNAPSHOT, "verify", "all")),
        ("viewer_check", operation(SNAPSHOT, "viewer", "check")),
        ("build_modes", gate_objects.check_modes),
        ("lone_copy", gate_hosts.prove_lone_copy),
        ("host_flags", gate_hosts.prove_host_flags),
        ("fused_sources", gate_hosts.prove_fused_sources),
        ("arm64_scan", gate_objects.scan_archives),
        ("unity_probe", gate_objects.check_unity_probe),
        ("thread_sanitizer", gate_runs.check_threads),
        ("plant_preflight", gate_proofs.prove_preflight),
        ("plant_parity", gate_proofs.prove_parity),
        ("plant_build_modes", gate_proofs.prove_modes),
        ("plant_warnings", gate_proofs.prove_warnings),
        ("plant_programs", gate_proof_programs.prove_planted_programs),
        ("plant_lone_include", gate_proof_guard.prove_lone_include),
        ("plant_refusals", gate_proof_guard.prove_refusals),
        ("plant_smoke", gate_proof_guard.prove_smoke_macros),
        ("plant_unity", gate_proof_guard.prove_unity),
        ("plant_window", gate_proof_window.prove_window),
        ("plant_guard", gate_proof_guard.prove_guard),
    )


def run(toolchain: Toolchain) -> Verdict:
    opening = tree_state.report_tree(REPOSITORY, is_judged)
    make_snapshot()
    verdicts = [builds.print_report(builds.perform(goal, Session(name, toolchain))) for name, goal in stages()]
    return worst([*verdicts, tree_state.judge_tree(REPOSITORY, opening)])
