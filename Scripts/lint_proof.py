"""The proof of what lint owns (foundation decision 58): each sample of `lint_samples`, planted alone in a scratch tree.

The configuration, lint's own checks and the samples have to agree: every named check has a sample, every violating
sample fires its check and every conforming sample leaves lint silent.
"""

from __future__ import annotations

import shutil
import tempfile
from collections.abc import Sequence
from functools import partial
from pathlib import Path
from typing import NamedTuple

import lint
import lint_files
import programs
from lint_files import Finding
from lint_samples import Sample
from programs import Refusal
from toolchains import Toolchain


class Conforming(NamedTuple):
    """A source that lint must say nothing about, and the tree it stands in."""

    source: str
    at: str
    companions: tuple[tuple[str, str], ...]
    needs: str


def write(tree: Path, path: str, text: str) -> Path:
    written = tree / path
    written.parent.mkdir(parents=True, exist_ok=True)
    written.write_bytes(text.encode())
    return written


def copy_configurations(repository: Path, tree: Path) -> None:
    for name in lint_files.CONFIGURATIONS:
        (tree / name).parent.mkdir(parents=True, exist_ok=True)
        shutil.copy(repository / name, tree / name)


def is_present(repository: Path, needs: str) -> bool:
    """Whether the repository holds the directory that a source needs, if it needs one."""
    return not needs or (repository / needs).is_dir()


def plant(toolchain: Toolchain, repository: Path, source: str, at: str,
          companions: Sequence[tuple[str, str]] = (), needs: str = "") -> list[Finding]:
    """What lint says of the source, in a scratch tree that holds the repository's configurations."""
    with tempfile.TemporaryDirectory() as folder:
        tree = Path(folder)
        copy_configurations(repository, tree)
        if needs and is_present(repository, needs):
            shutil.copytree(repository / needs, tree / needs)
        for path, text in (*companions, (at, source)):
            write(tree, path, text)
        report = lint.file_findings(toolchain, tree, at)
    if report.refusals:
        raise Refusal("; ".join(report.refusals))
    return report.findings


def prove_violating(toolchain: Toolchain, repository: Path, sample: Sample) -> list[str]:
    found = plant(toolchain, repository, sample.violating, sample.path, sample.companions, sample.needs)
    fired = {finding.check for finding in found}
    if sample.check in fired:
        return []
    return [f"silent: {sample.rule} {sample.check} on {sample.violating!r}; fired {sorted(fired)}"]


def conforming_sources(repository: Path, samples: Sequence[Sample]) -> dict[Conforming, list[str]]:
    """Each distinct conforming source that this tree can be asked about, with the entries that give it."""
    sources: dict[Conforming, list[str]] = {}
    for sample in samples:
        if sample.conforming and is_present(repository, sample.needs):
            source = Conforming(sample.conforming, sample.conforming_path or sample.path, sample.companions,
                                sample.needs)
            sources.setdefault(source, []).append(f"{sample.rule} {sample.check}")
    return sources


def prove_conforming(toolchain: Toolchain, repository: Path, entry: tuple[Conforming, list[str]]) -> list[str]:
    source, given_by = entry
    noise = plant(toolchain, repository, source.source, source.at, source.companions, source.needs)
    return [f"noisy: conforming sample of {', '.join(given_by)} at {finding.path}:{finding.line}: {finding.check} "
            f"{finding.message}" for finding in noise]


def unproven(repository: Path, samples: Sequence[Sample]) -> list[str]:
    """The conforming samples this tree cannot yet be asked about."""
    return [f"{sample.rule} {sample.check}: its conforming sample needs {sample.needs}" for sample in samples
            if not is_present(repository, sample.needs)]


def configured_checks(repository: Path) -> set[str]:
    """Every check the configuration names, and every check of lint's own.

    The analyzer also loads core checkers that the configuration does not name, and they report nothing.
    """
    config = (repository / lint_files.TIDY_CONFIG).read_text(encoding="utf-8")
    listed = config.split("Checks: >-")[1].split("WarningsAsErrors")[0]
    named = {name.strip() for name in listed.split(",") if "*" not in name}
    return named | lint.OWN_CHECKS


def prove(toolchain: Toolchain, repository: Path, samples: Sequence[Sample]) -> list[str]:
    violating = programs.parallel_map(partial(prove_violating, toolchain, repository), samples)
    conforming = programs.parallel_map(partial(prove_conforming, toolchain, repository),
                                         conforming_sources(repository, samples).items())
    return [failure for failures in (*violating, *conforming) for failure in failures]
