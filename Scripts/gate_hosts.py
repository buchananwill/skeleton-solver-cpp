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
import toolchains
from gate_sites import (TOOLCHAIN_PRESETS, TREE, WORK, built, on, output_of, raise_problems, remove_tree, require,
                        run_words, spelt)
from sessions import Done, Session

HOST_SOURCES = "tests/probes/vendor_host"
LONE = WORK / "lone"
SUPPORTED = "supported"
UNSUPPORTED = "unsupported"
REFUSED = "refused"
PROBE_DEFINITION = "SKELETON_SOLVER_DEFINE_FUSION_PROBE("
FUSED_FLAGS = ("-march=x86-64-v3", "-ffp-contract=fast")
MSVC = ("windows_msvc",)
GCC = ("linux_gcc", "linux_arm64_gcc")
CLANG = ("windows_clang", "linux_clang", "linux_arm64_clang")
LINUX = (*GCC, "linux_clang", "linux_arm64_clang")
FAST_TEXT = "fast or finite-only floating point is not supported"
PRECISION_TEXT = "extended intermediate precision is not supported"
CONSTANT_TEXT = "single-precision constants are not supported"


class Row(NamedTuple):
    """One line of decision 32's table."""

    flag: str  # the host's flag, empty for none
    presets: tuple[str, ...]
    wanted: str
    guard_text: str = ""  # of a refused row
    at_link_alone: bool = False


ROWS = (
    Row("", TOOLCHAIN_PRESETS, SUPPORTED),
    Row("/fp:contract", MSVC, SUPPORTED),
    Row("/fp:fast", MSVC, SUPPORTED),
    Row("-ffp-contract=fast", GCC, SUPPORTED),
    Row("-ffp-contract=fast", CLANG, UNSUPPORTED),
    Row("-ffast-math", LINUX, UNSUPPORTED, at_link_alone=True),
    Row("-ffast-math", (*GCC, *CLANG), REFUSED, FAST_TEXT),
    Row("-ffinite-math-only", (*GCC, *CLANG), REFUSED, FAST_TEXT),
    Row("-mfpmath=387", ("linux_gcc",), REFUSED, PRECISION_TEXT),
    Row("-fsingle-precision-constant", ("linux_gcc",), REFUSED, CONSTANT_TEXT),
)


def copy_solver(tree: Path, directory: Path) -> None:
    """An otherwise empty directory holding solver/ and the vendor host."""
    remove_tree(directory)
    directory.mkdir(parents=True)
    shutil.copytree(tree / "solver", directory / "solver")
    for name in ("CMakeLists.txt", "main.cpp"):
        shutil.copy(tree / HOST_SOURCES / name, directory / name)


def library_sources(copy: Path) -> list[Path]:
    return sorted((copy / "solver" / "src").glob("*.cpp"))


def compiler_of(session: Session) -> str:
    if session.preset == "windows_msvc":
        return str(Path(session.toolchain.environment["VCToolsInstallDir"]) / "bin" / "Hostx64" / "x64" / "cl.exe")
    if session.preset == "windows_clang":
        return str(session.toolchain.clang)
    if session.preset == "linux_gcc":
        return "/usr/bin/g++"
    if session.preset == "linux_arm64_gcc":
        return "/usr/bin/aarch64-linux-gnu-g++"
    return toolchains.linux_llvm_tool("clang++")


def target_flags(session: Session) -> list[str]:
    return ["--target=aarch64-linux-gnu"] if session.preset == "linux_arm64_clang" else []


def host_flags(session: Session) -> list[str]:
    """An optimised build with FMA available, which ARM64 always has."""
    if session.preset == "windows_msvc":
        return ["/O2", "/arch:AVX2"]
    return ["-O2"] if "_arm64_" in session.preset else ["-O2", "-march=x86-64-v3"]


def compile_object(session: Session, copy: Path, source: Path, output: Path, flags: Sequence[str]) -> Done:
    includes = [spelt(session, copy / "solver" / name) for name in ("include", "src")]
    if session.preset == "windows_msvc":
        words = [compiler_of(session), "/nologo", "/std:c++20", "/EHsc", *flags, f"/I{includes[0]}",
                 f"/I{includes[1]}", "/c", str(source), f"/Fo{output}"]
    else:
        words = [compiler_of(session), *target_flags(session), "-std=c++20", *flags, "-I", includes[0], "-I",
                 includes[1], "-c", spelt(session, source), "-o", spelt(session, output)]
    return run_words(session, words, isolated=True)


def compile_objects(session: Session, copy: Path, sources: Sequence[Path], directory: Path,
                    flags: Sequence[str]) -> list[Path]:
    directory.mkdir(parents=True, exist_ok=True)
    objects = [directory / f"{source.stem}.o" for source in sources]

    def compile_one(pair: tuple[Path, Path]) -> Done:
        return compile_object(session, copy, pair[0], pair[1], flags)

    failed = [done for done in programs.parallel_map(compile_one, zip(sources, objects)) if done.returncode != 0]
    require(not failed, f"{session.preset}: a plain source did not compile", *[output_of(done) for done in failed[:3]])
    return objects


def link_and_ask(session: Session, objects: Sequence[Path], executable: Path, link_flags: Sequence[str] = ()) -> str:
    """Link the host and return the word it prints."""
    if session.preset == "windows_msvc":
        words = [compiler_of(session), "/nologo", *map(str, objects), f"/Fe{executable}"]
    else:
        words = [compiler_of(session), *target_flags(session), *[spelt(session, each) for each in objects], *link_flags,
                 "-o", spelt(session, executable)]
    done = run_words(session, words, isolated=True)
    require(done.returncode == 0, f"{session.preset}: the host did not link", output_of(done))
    return ask(session, executable)


def ask(session: Session, executable: Path) -> str:
    done = builds.run_built(session, executable)
    require(done.returncode == 0, f"{session.preset}: the host exited with {done.returncode}", output_of(done))
    return programs.text_of(done.stdout).strip()


def executable_name(session: Session) -> str:
    return "vendor_host" if sessions.is_linux(session) else "vendor_host.exe"


def host_sources(copy: Path) -> list[Path]:
    return [*library_sources(copy), copy / "main.cpp"]


def cmake_host(session: Session, copy: Path, build_type: str) -> str:
    """The copy configured and built through CMake, on Linux with no network."""
    directory = copy / f"build-{session.preset}-{build_type or 'none'}"
    arguments = ["-S", spelt(session, copy), "-B", spelt(session, directory), "-G", "Ninja",
                 f"-DCMAKE_CXX_COMPILER={compiler_of(session).replace(chr(92), '/')}",
                 f"-DCMAKE_BUILD_TYPE={build_type}"]
    if "_arm64_" in session.preset:
        arguments += ["-DCMAKE_SYSTEM_NAME=Linux", "-DCMAKE_SYSTEM_PROCESSOR=aarch64"]
        arguments += ["-DCMAKE_CXX_COMPILER_TARGET=aarch64-linux-gnu"] if target_flags(session) else []
    for step in (arguments, ["--build", spelt(session, directory)]):
        done = (run_words(session, ["cmake", *step], isolated=True) if sessions.is_linux(session)
                else builds.run_cmake(session, *step))
        require(done.returncode == 0, f"{session.preset}: cmake {build_type} failed", output_of(done))
    return ask(session, built(session, directory, "vendor_host"))


def plain_host(session: Session, copy: Path) -> str:
    """The copy as plain sources with one include path for its public headers, built by one compiler command each."""
    directory = copy / f"plain-{session.preset}"
    objects = compile_objects(session, copy, host_sources(copy), directory, ())
    return link_and_ask(session, objects, directory / executable_name(session))


def prove_lone_copy(session: Session) -> str:
    copy = LONE
    copy_solver(TREE, copy)
    problems = []
    for preset in TOOLCHAIN_PRESETS:
        host = on(session, preset)
        answers = {"no build type": cmake_host(host, copy, ""), "Release": cmake_host(host, copy, "Release"),
                   "plain sources": plain_host(host, copy)}
        problems += [f"{preset}, {how}: {answer}" for how, answer in answers.items() if answer != SUPPORTED]
    raise_problems(problems)
    return f"{len(TOOLCHAIN_PRESETS)} toolchains, {SUPPORTED}"


def refusal_problem(session: Session, copy: Path, row: Row) -> str | None:
    """Why a refused row's build was not refused with the guard's text, or None. The guard is in every source, so one
    source shows it."""
    directory = copy / "refused"
    directory.mkdir(exist_ok=True)
    done = compile_object(session, copy, copy / "solver" / "src" / "fp_environment.cpp", directory / "refused.o",
                          [*host_flags(session), row.flag])
    if done.returncode != 0 and row.guard_text in output_of(done):
        return None
    return f"{session.preset} with {row.flag}: not {REFUSED}"


def row_problem(session: Session, copy: Path, row: Row, number: int) -> str | None:
    if row.wanted == REFUSED:
        return refusal_problem(session, copy, row)
    directory = copy / f"row-{number}-{session.preset}"
    compiled = [*host_flags(session), *([row.flag] if row.flag and not row.at_link_alone else [])]
    objects = compile_objects(session, copy, host_sources(copy), directory, compiled)
    answer = link_and_ask(session, objects, directory / executable_name(session),
                          [row.flag] if row.at_link_alone else [])
    if answer == row.wanted:
        return None
    where = "at link alone" if row.at_link_alone else "compiled"
    return f"{session.preset} with {row.flag or 'no flag'}, {where}: {answer}, not {row.wanted}"


def prove_host_flags(session: Session) -> str:
    copy = WORK / "matrix"
    copy_solver(TREE, copy)
    cases = [(on(session, preset), row, number) for number, row in enumerate(ROWS) for preset in row.presets]
    problems = [row_problem(host, copy, row, number) for host, row, number in cases]
    raise_problems([problem for problem in problems if problem])
    return f"{len(cases)} builds as the table says"


def probed_sources(sources: Sequence[Path]) -> list[Path]:
    """The library sources that stamp a fusion probe into themselves."""
    return [source for source in sources if PROBE_DEFINITION in source.read_text(encoding="utf-8")]


def fused_alone(session: Session, copy: Path, objects: dict[Path, Path], source: Path) -> str | None:
    directory = copy / f"fused-{source.stem}"
    directory.mkdir()
    fused = directory / f"{source.stem}.o"
    done = compile_object(session, copy, source, fused, [*host_flags(session), *FUSED_FLAGS])
    require(done.returncode == 0, f"{source.name} did not compile with fusion allowed", output_of(done))
    linked = [fused if each == source else unfused for each, unfused in objects.items()]
    answer = link_and_ask(session, linked, directory / executable_name(session))
    return None if answer == UNSUPPORTED else f"{source.name} fused alone: {answer}, not {UNSUPPORTED}"


def prove_fused_sources(session: Session) -> str:
    """Only clang fuses through the guard, so the planted builds are its own."""
    host = on(session, "windows_clang")
    copy = WORK / "fused"
    copy_solver(TREE, copy)
    sources = host_sources(copy)
    unfused = compile_objects(host, copy, sources, copy / "unfused", host_flags(host))
    objects = dict(zip(sources, unfused))
    baseline = link_and_ask(host, unfused, copy / "unfused" / executable_name(host))
    require(baseline == SUPPORTED, f"the unfused build is {baseline}")
    probed = probed_sources(sources[:-1])
    require(bool(probed), "no library source defines a fusion probe")
    problems = programs.parallel_map(partial(fused_alone, host, copy, objects), probed)
    raise_problems([problem for problem in problems if problem])
    return f"{len(probed)} sources, each refused when fused alone"
