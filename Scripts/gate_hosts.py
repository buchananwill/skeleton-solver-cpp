"""The copy of solver/ as a host builds it: the lone copy (foundation decision 31), the host-flag matrix (decision 32)
and one build per probed source with fusion allowed for that source alone (SSC.D185).
"""

from __future__ import annotations

import shutil
from collections.abc import Sequence
from functools import partial
from pathlib import Path
from typing import NamedTuple

import builds
import programs
import sessions
from gate_sites import (SNAPSHOT, TOOLCHAIN_PRESETS, WORK, cmake_build, compiler_of, on, raise_problems, remove_tree,
                        require, run_words, spelt)
from sessions import Done, Session

HOST_SOURCES = "tests/probes/vendor_host"
HOST_TARGET = "vendor_host"
SUPPORTED = "supported"
UNSUPPORTED = "unsupported"
REFUSED = "refused"
PROBE_DEFINITION = "SKELETON_SOLVER_DEFINE_FUSION_PROBE("
FUSED_FLAGS = ("-ffp-contract=fast",)  # beside the host flags, which make FMA available
MSVC = ("windows_msvc",)
GCC = ("linux_gcc", "linux_arm64_gcc")
CLANG = ("windows_clang", "linux_clang", "linux_arm64_clang")
LINUX = (*GCC, "linux_clang", "linux_arm64_clang")
FAST_TEXT = "fast or finite-only floating point is not supported"
PRECISION_TEXT = "extended intermediate precision is not supported"
CONSTANT_TEXT = "single-precision constants are not supported"


class Row(NamedTuple):
    """A line of decision 32's table whose build is asked."""

    flag: str  # the host's flag, empty for none
    presets: tuple[str, ...]
    wanted: str
    at_link_alone: bool = False


class RefusedRow(NamedTuple):
    """A line of decision 32's table that must not compile."""

    flag: str
    presets: tuple[str, ...]
    guard_text: str


ROWS = (
    Row("", TOOLCHAIN_PRESETS, SUPPORTED),
    Row("/fp:contract", MSVC, SUPPORTED),
    Row("/fp:fast", MSVC, SUPPORTED),
    Row("-ffp-contract=fast", GCC, SUPPORTED),
    Row("-ffp-contract=fast", CLANG, UNSUPPORTED),
    Row("-ffast-math", LINUX, UNSUPPORTED, at_link_alone=True),
)
REFUSED_ROWS = (
    RefusedRow("-ffast-math", (*GCC, *CLANG), FAST_TEXT),
    RefusedRow("-ffinite-math-only", (*GCC, *CLANG), FAST_TEXT),
    RefusedRow("-mfpmath=387", ("linux_gcc",), PRECISION_TEXT),
    RefusedRow("-fsingle-precision-constant", ("linux_gcc",), CONSTANT_TEXT),
)


def copy_solver(directory: Path) -> None:
    """An otherwise empty directory holding the snapshot's solver/ and the vendor host."""
    remove_tree(directory)
    directory.mkdir(parents=True)
    shutil.copytree(SNAPSHOT / "solver", directory / "solver")
    for name in ("CMakeLists.txt", "main.cpp"):
        shutil.copy(SNAPSHOT / HOST_SOURCES / name, directory / name)


def library_sources(copy: Path) -> list[Path]:
    return sorted((copy / "solver" / "src").glob("*.cpp"))


def compile_object(session: Session, copy: Path, source: Path, output: Path, flags: Sequence[str]) -> Done:
    compiler = compiler_of(session)
    include = spelt(session, copy / "solver" / "include")
    if sessions.is_msvc(session):
        words = [compiler.path, "/nologo", "/std:c++20", "/EHsc", *flags, f"/I{include}", "/c", str(source),
                 f"/Fo{output}"]
    else:
        words = [compiler.path, *compiler.target_flags, "-std=c++20", *flags, "-I", include, "-c",
                 spelt(session, source), "-o", spelt(session, output)]
    return run_words(session, words, isolated=True)


def compile_objects(session: Session, copy: Path, sources: Sequence[Path], directory: Path,
                    flags: Sequence[str]) -> list[Path]:
    directory.mkdir(parents=True, exist_ok=True)
    objects = [directory / f"{source.stem}.o" for source in sources]

    def compile_one(pair: tuple[Path, Path]) -> Done:
        return compile_object(session, copy, pair[0], pair[1], flags)

    failed = [done for done in programs.parallel_map(compile_one, zip(sources, objects)) if done.returncode != 0]
    require(not failed, f"{session.preset}: a plain source did not compile",
            *sessions.last_lines(*[stream for done in failed for stream in (done.stdout, done.stderr)]))
    return objects


def link_and_ask(session: Session, objects: Sequence[Path], executable: Path, link_flags: Sequence[str] = ()) -> str:
    """Link the host and return the word it prints."""
    compiler = compiler_of(session)
    if sessions.is_msvc(session):
        words = [compiler.path, "/nologo", *map(str, objects), f"/Fe{executable}"]
    else:
        words = [compiler.path, *compiler.target_flags, *[spelt(session, each) for each in objects], *link_flags, "-o",
                 spelt(session, executable)]
    done = run_words(session, words, isolated=True)
    require(done.returncode == 0, f"{session.preset}: the host did not link", *sessions.tail_of(done))
    return ask(session, executable)


def ask(session: Session, executable: Path) -> str:
    done = builds.run_built(session, executable)
    require(done.returncode == 0, f"{session.preset}: the host exited with {done.returncode}", *sessions.tail_of(done))
    return programs.text_of(done.stdout).strip()


def host_sources(copy: Path) -> list[Path]:
    return [*library_sources(copy), copy / "main.cpp"]


def cmake_host(session: Session, copy: Path, build_type: str) -> str:
    """The copy configured and built through CMake, on Linux with no network."""
    directory = copy / f"build-{session.preset}-{build_type or 'none'}"
    compiler = compiler_of(session)
    definitions = [f"-DCMAKE_CXX_COMPILER={Path(compiler.path).as_posix()}", f"-DCMAKE_BUILD_TYPE={build_type}",
                   *compiler.cmake_definitions]
    cmake_build(session, copy, directory, definitions, f"cmake {build_type}", isolated=True)
    return ask(session, builds.find_target(session, directory, HOST_TARGET))


def plain_host(session: Session, copy: Path) -> str:
    """The copy as plain sources with one include path for its public headers, built by one compiler command each."""
    directory = copy / f"plain-{session.preset}"
    objects = compile_objects(session, copy, host_sources(copy), directory, ())
    return link_and_ask(session, objects, directory / builds.executable_name(session, HOST_TARGET))


def prove_lone_copy(session: Session) -> str:
    copy = WORK / "lone"
    copy_solver(copy)
    problems = []
    for preset in TOOLCHAIN_PRESETS:
        host = on(session, preset)
        answers = {"no build type": cmake_host(host, copy, ""), "Release": cmake_host(host, copy, "Release"),
                   "plain sources": plain_host(host, copy)}
        problems += [f"{preset}, {how}: {answer}" for how, answer in answers.items() if answer != SUPPORTED]
    raise_problems(problems)
    return f"{len(TOOLCHAIN_PRESETS)} toolchains, {SUPPORTED}"


def refusal_problem(session: Session, copy: Path, row: RefusedRow) -> str | None:
    """Why a refused row's build was not refused with the guard's text, or None. The guard is in every source, so one
    source shows it."""
    directory = copy / "refused"
    directory.mkdir(exist_ok=True)
    done = compile_object(session, copy, copy / "solver" / "src" / "fp_environment.cpp", directory / "refused.o",
                          [*compiler_of(session).host_flags, row.flag])
    if done.returncode != 0 and row.guard_text in programs.output_of(done):
        return None
    return f"{session.preset} with {row.flag}: not {REFUSED}"


def row_problem(session: Session, copy: Path, row: Row, number: int) -> str | None:
    directory = copy / f"row-{number}-{session.preset}"
    compiled = [*compiler_of(session).host_flags, *([row.flag] if row.flag and not row.at_link_alone else [])]
    objects = compile_objects(session, copy, host_sources(copy), directory, compiled)
    answer = link_and_ask(session, objects, directory / builds.executable_name(session, HOST_TARGET),
                          [row.flag] if row.at_link_alone else [])
    if answer == row.wanted:
        return None
    where = "at link alone" if row.at_link_alone else "compiled"
    return f"{session.preset} with {row.flag or 'no flag'}, {where}: {answer}, not {row.wanted}"


def prove_host_flags(session: Session) -> str:
    copy = WORK / "matrix"
    copy_solver(copy)
    asked = [row_problem(on(session, preset), copy, row, number)
             for number, row in enumerate(ROWS) for preset in row.presets]
    refused = [refusal_problem(on(session, preset), copy, row) for row in REFUSED_ROWS for preset in row.presets]
    raise_problems([problem for problem in (*asked, *refused) if problem])
    return f"{len(asked) + len(refused)} builds as the table says"


def probed_sources(sources: Sequence[Path]) -> list[Path]:
    """The library sources that stamp a fusion probe into themselves."""
    return [source for source in sources if PROBE_DEFINITION in source.read_text(encoding="utf-8")]


def fused_alone(session: Session, copy: Path, objects: dict[Path, Path], source: Path) -> str | None:
    directory = copy / f"fused-{source.stem}"
    directory.mkdir()
    fused = directory / f"{source.stem}.o"
    done = compile_object(session, copy, source, fused, [*compiler_of(session).host_flags, *FUSED_FLAGS])
    require(done.returncode == 0, f"{source.name} did not compile with fusion allowed", *sessions.tail_of(done))
    linked = [fused if each == source else unfused for each, unfused in objects.items()]
    answer = link_and_ask(session, linked, directory / builds.executable_name(session, HOST_TARGET))
    return None if answer == UNSUPPORTED else f"{source.name} fused alone: {answer}, not {UNSUPPORTED}"


def prove_fused_sources(session: Session) -> str:
    """Only clang fuses through the guard, so the planted builds are its own."""
    host = on(session, "windows_clang")
    copy = WORK / "fused"
    copy_solver(copy)
    sources = host_sources(copy)
    unfused = compile_objects(host, copy, sources, copy / "unfused", compiler_of(host).host_flags)
    objects = dict(zip(sources, unfused))
    baseline = link_and_ask(host, unfused, copy / "unfused" / builds.executable_name(host, HOST_TARGET))
    require(baseline == SUPPORTED, f"the unfused build is {baseline}")
    probed = probed_sources(sources[:-1])
    require(bool(probed), "no library source defines a fusion probe")
    problems = programs.parallel_map(partial(fused_alone, host, copy, objects), probed)
    raise_problems([problem for problem in problems if problem])
    return f"{len(probed)} sources, each refused when fused alone"
