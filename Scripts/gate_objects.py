"""What the gate reads in what was built: the ARM64 archives (foundation decision 33), the unity probe's object (numeric
decision 28) and the compile databases (foundation decision 38, interactive demo exit decision 11).
"""

from __future__ import annotations

import json
import re
from collections.abc import Sequence
from pathlib import Path

import builds
import programs
import sessions
import toolchains
from gate_sites import (SNAPSHOT, WORK, build_directory, compiler_of, on, raise_problems, require, run_words,
                        spelt)
from lint_files import UNITY_PROBE, VIEWER_PRESET
from sessions import Session

FUSED_MNEMONICS = frozenset({"fmadd", "fmsub", "fnmadd", "fnmsub", "fcmla", "fmad", "fmsb", "fnmad", "fnmsb", "fnmla",
                             "fnmls"})
FUSED_PREFIXES = ("fmla", "fmls")
INSTRUCTION = re.compile(r"^\s*[0-9a-f]+:\s+([a-z][a-z0-9.]*)", re.MULTILINE)
UNDEFINED_FMA = re.compile(r"^\s*U\s+(fmaf?)$", re.MULTILINE)
ARM64_PRESETS = ("linux_arm64_gcc", "linux_arm64_clang")
CORE_ARCHIVE = "libskeleton_solver_core.a"
ARCHIVES = (CORE_ARCHIVE, "libskeleton_solver_geometry.a")
COMPILE_DATABASE = "compile_commands.json"
FORCED_CHECK = "build_mode_check.h"
EXPECTED_MODE = "SKELETON_SOLVER_EXPECT_EXCEPTIONS_AND_RTTI="


def fused_instructions(disassembly: str) -> list[str]:
    return [name for name in INSTRUCTION.findall(disassembly)
            if name in FUSED_MNEMONICS or name.startswith(FUSED_PREFIXES)]


def object_problems(name: str, disassembly: str, undefined: str) -> list[str]:
    """Each way an ARM64 object or archive fails the scan."""
    problems = [f"{name}: a fused instruction, {each}" for each in sorted(set(fused_instructions(disassembly)))]
    problems += [f"{name}: an undefined {each}" for each in sorted(set(UNDEFINED_FMA.findall(undefined)))]
    if "fmul" not in INSTRUCTION.findall(disassembly):
        problems.append(f"{name}: no fmul at all, so the scan read no arithmetic")
    return problems


def llvm_output(session: Session, tool: str, *arguments: str) -> str:
    done = run_words(session, [toolchains.linux_llvm_tool(tool), *arguments])
    require(done.returncode == 0, f"{tool} failed", *sessions.tail_of(done))
    return programs.text_of(done.stdout)


def scan(session: Session, path: Path) -> list[str]:
    name = f"{session.preset} {path.name}"
    require(path.is_file(), f"no {name} to scan")
    disassembly = llvm_output(session, "llvm-objdump", "-d", "--no-show-raw-insn", spelt(session, path))
    undefined = llvm_output(session, "llvm-nm", "-u", spelt(session, path))
    return object_problems(name, disassembly, undefined)


def archive_problems(session: Session, preset: str, archive: str) -> list[str]:
    return scan(on(session, preset), build_directory(SNAPSHOT, preset) / "solver" / archive)


def scan_archives(session: Session) -> str:
    raise_problems([problem for preset in ARM64_PRESETS for archive in ARCHIVES
                    for problem in archive_problems(session, preset, archive)])
    return f"{len(ARM64_PRESETS) * len(ARCHIVES)} archives, no fused instruction"


def unity_problems(session: Session) -> list[str]:
    """Numeric decision 28's build of the unity probe, scanned."""
    host = on(session, "linux_arm64_gcc")
    directory = WORK / "unity"
    directory.mkdir(parents=True, exist_ok=True)
    output = directory / "numeric_unity.o"
    words = [compiler_of(host).path, "-std=c++20", "-Os", "-ffp-contract=off", "-fno-exceptions", "-fno-rtti", "-I",
             spelt(host, SNAPSHOT / "solver" / "include"), "-I", spelt(host, SNAPSHOT / "solver" / "src"), "-c",
             spelt(host, SNAPSHOT / UNITY_PROBE), "-o", spelt(host, output)]
    done = run_words(host, words)
    require(done.returncode == 0, "the unity probe did not compile", *sessions.tail_of(done))
    return scan(host, output)


def check_unity_probe(session: Session) -> str:
    raise_problems(unity_problems(session))
    return "no fused instruction"


def database(preset: str) -> list[dict[str, str]]:
    path = build_directory(SNAPSHOT, preset) / COMPILE_DATABASE
    require(path.is_file(), f"{preset} left no {COMPILE_DATABASE}")
    return json.loads(path.read_text(encoding="utf-8"))


def expects_exceptions_and_rtti(preset: str) -> bool:
    return preset.endswith("_exceptions_rtti")


def mode_problems(preset: str, entries: Sequence[dict[str, str]]) -> list[str]:
    """Each entry that is not held to the preset's mode by the forced check."""
    wanted = f"{EXPECTED_MODE}{int(expects_exceptions_and_rtti(preset))}"
    problems = [f"{preset}: {entry['file']} is compiled without {FORCED_CHECK} and {wanted}" for entry in entries
                if FORCED_CHECK not in entry["command"] or wanted not in entry["command"]]
    return problems if entries else [f"{preset}: the compile database is empty"]


def slashed(path: str) -> str:
    return path.replace("\\", "/")


def library_commands(entries: Sequence[dict[str, str]], directory: str) -> dict[str, str]:
    """Each library source's compile command, its build directory written as one placeholder."""
    return {slashed(entry["file"]): slashed(entry["command"]).replace(slashed(directory), "<build>")
            for entry in entries if "/solver/src/" in slashed(entry["file"])}


def viewer_problems() -> list[str]:
    """The viewer's preset compiles the library exactly as windows_msvc does."""
    commands = {preset: library_commands(database(preset), str(build_directory(SNAPSHOT, preset)))
                for preset in (builds.REFERENCE_PRESET, VIEWER_PRESET)}
    reference, viewer = commands[builds.REFERENCE_PRESET], commands[VIEWER_PRESET]
    differing = sorted(name for name in reference.keys() | viewer.keys() if reference.get(name) != viewer.get(name))
    if not reference:
        return ["the compile database names no library source"]
    return [f"{VIEWER_PRESET} and {builds.REFERENCE_PRESET} compile {name} differently" for name in differing]


def check_modes(_session: Session) -> str:
    problems = [problem for preset in builds.PRESETS for problem in mode_problems(preset, database(preset))]
    raise_problems([*problems, *viewer_problems()])
    return f"{len(builds.PRESETS)} presets in their modes, the viewer's library commands unchanged"
