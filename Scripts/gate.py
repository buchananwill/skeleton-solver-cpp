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
import gate_proofs
import gate_runs
import judging
import lint_files
import programs
import toolchains
from gate_sites import GATE, TREE, remove_tree
from programs import Refusal
from sessions import BuildFailure, Session
from toolchains import REPOSITORY, Toolchain, Verdict, worst

ROOT_FILES = ("CMakeLists.txt", "CMakePresets.json", lint_files.FORMAT_CONFIG, lint_files.TIDY_CONFIG,
              ".gitattributes", ".gitignore", "LICENSE")
# Scripts is what the snapshot's operations run, and the difference register is what the parity check reads.
DIRECTORIES = ("cmake/", "solver/", "tests/", "demo/", "tools/oracle_reader/", "Scripts/")
REGISTER = "Notes/core/difference-register.md"
DOWNLOADS = Path("build") / "downloads"
IDENTITY = ("-c", "user.name=gate", "-c", "user.email=gate@localhost")


def is_snapshotted(name: str) -> bool:
    return (name in ROOT_FILES or name.startswith(DIRECTORIES) or name == REGISTER or lint_files.is_cpp(name)
            or judging.ISSUE_NOTE.fullmatch(name) is not None)


def changed_names(status: str) -> list[str]:
    """The snapshotted paths that `git status --porcelain` names, a rename by either of its names."""
    named = [name.strip('"') for line in status.splitlines() for name in line[3:].split(" -> ")]
    return sorted({name for name in named if is_snapshotted(name)})


def report_repository() -> None:
    print(f"commit: {programs.git(REPOSITORY, 'rev-parse', 'HEAD').strip()}")
    changes = changed_names(programs.git(REPOSITORY, "status", "--porcelain", "--untracked-files=all"))
    print("tree: not clean" if changes else "tree: clean")
    for name in changes:
        print(f"  {name}")


def make_snapshot() -> None:
    """Delete build/gate/ and nothing else, copy the tree into it and make it a repository, which the operations it
    runs list their files from. The held archives are copied too: they are hashed input and no reused result."""
    remove_tree(GATE)
    for name in filter(is_snapshotted, lint_files.listed_files(REPOSITORY)):
        (TREE / name).parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(REPOSITORY / name, TREE / name)
    if (REPOSITORY / DOWNLOADS).is_dir():
        shutil.copytree(REPOSITORY / DOWNLOADS, TREE / DOWNLOADS)
    programs.git(TREE, "init", "-q")
    programs.git(TREE, "add", "-A")
    programs.git(TREE, *IDENTITY, "commit", "-q", "-m", "the gate's snapshot")


def operation(root: Path, *words: str) -> builds.Goal:
    """One `dev.py` operation of the tree at `root`, its verdict this stage's."""

    def run(session: Session) -> str:
        command = [sys.executable, "-B", root / "Scripts" / "dev.py", *words]
        verdict = toolchains.verdict_of(programs.stream(command, session.toolchain.environment, root))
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
        ("check_full", operation(TREE, "check-full")),
        ("tooling", operation(REPOSITORY, "tooling")),
        ("cited_rows", gate_runs.check_cited_rows),
        ("presets", operation(TREE, "verify", "all")),
        ("viewer_check", operation(TREE, "viewer", "check")),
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
        ("plant_programs", gate_proofs.prove_planted_programs),
        ("plant_lone_include", gate_proofs.prove_lone_include),
        ("plant_refusals", gate_proofs.prove_refusals),
        ("plant_smoke", gate_proofs.prove_smoke_macros),
        ("plant_unity", gate_proofs.prove_unity),
        ("plant_window", gate_proofs.prove_window),
        ("plant_guard", gate_proofs.prove_guard),
    )


def run(toolchain: Toolchain) -> Verdict:
    report_repository()
    make_snapshot()
    verdicts = [builds.print_report(builds.perform(goal, Session(name, toolchain))) for name, goal in stages()]
    return worst(verdicts)
