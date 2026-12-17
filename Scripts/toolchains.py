"""The environment every operation builds from scratch, the pinned LLVM tools and the roots no path may leave.

Foundation decisions 42 to 44. Nothing here reads the caller's PATH, compiler, Unreal, AutoSDK or LLVM variables.
"""

from __future__ import annotations

import os
import re
import subprocess
import tempfile
from collections.abc import Iterable, Mapping, Sequence
from pathlib import Path
from typing import NamedTuple

REPOSITORY = Path(__file__).resolve().parents[1]
LLVM_VERSION = "19.1.5"
TARGETS = ("x86_64-pc-windows-msvc", "aarch64-pc-windows-msvc")

WINDOWS = Path(r"C:\Windows")
SYSTEM32 = WINDOWS / "System32"
PROGRAM_FILES = Path(r"C:\Program Files")
PROGRAM_FILES_X86 = Path(r"C:\Program Files (x86)")
INSTALLER = PROGRAM_FILES_X86 / "Microsoft Visual Studio" / "Installer"
GIT = PROGRAM_FILES / "Git" / "cmd" / "git.exe"
SEARCH_PATHS = ("PATH", "INCLUDE", "EXTERNAL_INCLUDE", "LIB", "LIBPATH")


class Refusal(Exception):
    """What could not run or was refused: the operation that meets it is INCOMPLETE."""


class Toolchain(NamedTuple):
    environment: dict[str, str]
    clang: Path
    clang_format: Path
    clang_tidy: Path
    msvc_version: str
    sdk_version: str


def bare_environment() -> dict[str, str]:
    """The Windows directories, program-file roots, temporary directory, processor variables and System32."""
    temporary = tempfile.gettempdir()
    return {
        "SystemRoot": str(WINDOWS),
        "windir": str(WINDOWS),
        "SystemDrive": WINDOWS.drive,
        "ComSpec": str(SYSTEM32 / "cmd.exe"),
        "PATH": str(SYSTEM32),
        "ProgramFiles": str(PROGRAM_FILES),
        "ProgramFiles(x86)": str(PROGRAM_FILES_X86),
        "ProgramW6432": str(PROGRAM_FILES),
        "TEMP": temporary,
        "TMP": temporary,
        "PROCESSOR_ARCHITECTURE": "AMD64",
        "NUMBER_OF_PROCESSORS": str(os.cpu_count()),
    }


def run(command: Sequence[str | Path] | str, environment: Mapping[str, str], *, cwd: Path | None = None,
        data: bytes = b"") -> subprocess.CompletedProcess[bytes]:
    arguments = command if isinstance(command, str) else [str(part) for part in command]
    try:
        return subprocess.run(arguments, env=dict(environment), cwd=cwd, input=data, capture_output=True, timeout=600,
                              check=False)
    except (OSError, subprocess.TimeoutExpired) as error:
        raise Refusal(f"could not run {arguments}: {error}") from error


def text_of(output: bytes) -> str:
    return output.decode("utf-8", errors="replace").replace("\r\n", "\n")


def is_inside(path: str | Path, roots: Iterable[Path]) -> bool:
    """Whether the path, junctions followed, is one of the roots or lies under one."""
    resolved = Path(os.path.realpath(path))
    return any(resolved.is_relative_to(os.path.realpath(root)) for root in roots)


def require_inside(path: str | Path, roots: Iterable[Path]) -> None:
    if not is_inside(path, roots):
        raise Refusal(f"outside the allowed roots, not opened: {path}")


def require_tool(tool: Path, roots: Iterable[Path]) -> Path:
    require_inside(tool, roots)
    if not tool.is_file():
        raise Refusal(f"no such tool: {tool}")
    return tool


def git(root: Path, *arguments: str) -> str:
    require_tool(GIT, [PROGRAM_FILES / "Git"])
    done = run([GIT, "--no-optional-locks", "-C", root, *arguments], bare_environment())
    if done.returncode != 0:
        raise Refusal(f"git {' '.join(arguments)} failed: {text_of(done.stderr).strip()}")
    return done.stdout.decode("utf-8", errors="surrogateescape")


def allowed_roots(installation: Path) -> tuple[Path, ...]:
    return (installation, INSTALLER, PROGRAM_FILES_X86 / "Windows Kits", PROGRAM_FILES_X86 / "Microsoft SDKs", WINDOWS,
            REPOSITORY)


def find_visual_studio(environment: Mapping[str, str]) -> Path:
    vswhere = require_tool(INSTALLER / "vswhere.exe", [INSTALLER])
    done = run([vswhere, "-latest", "-products", "*", "-utf8", "-property", "installationPath"], environment)
    installation = text_of(done.stdout).strip()
    if done.returncode != 0 or not installation:
        raise Refusal("vswhere found no Visual Studio")
    return Path(installation)


def developer_environment(installation: Path, bare: Mapping[str, str]) -> dict[str, str]:
    batch = require_tool(installation / "VC" / "Auxiliary" / "Build" / "vcvars64.bat", [installation])
    command = f'"{bare["ComSpec"]}" /d /s /c ""{batch}" >nul && set"'
    done = run(command, bare, cwd=Path(bare["TEMP"]))
    lines = done.stdout.decode("oem", errors="replace").splitlines()
    built = dict(line.split("=", 1) for line in lines if "=" in line and not line.startswith("="))
    if done.returncode != 0 or "VCToolsInstallDir" not in built:
        raise Refusal(f"vcvars64.bat failed: {done.stderr.decode('oem', errors='replace').strip()}")
    return built


def check_search_paths(bare: Mapping[str, str], built: Mapping[str, str], roots: Sequence[Path]) -> None:
    """Refuse any path vcvars added that leaves the roots, and any relative entry of a search path."""
    added = [(name, value) for name, value in built.items() if bare.get(name) != value]
    for name, value in added:
        for part in value.split(";"):
            if part and (name.upper() in SEARCH_PATHS or os.path.isabs(part)):
                if not os.path.isabs(part):
                    raise Refusal(f"relative entry in {name}: {part}")
                require_inside(part, roots)


def reported_paths(report: str) -> list[str]:
    """The include directories, configuration files and installation directory a `clang -v` report names."""
    searched = re.search(r"^#include <\.\.\.> search starts here:\n(.*?)^End of search list\.", report,
                         re.MULTILINE | re.DOTALL)
    if not searched:
        raise Refusal("clang reported no include search list")
    named = re.findall(r"^(?:Configuration file|InstalledDir): (.+)$", report, re.MULTILINE)
    return [line.strip() for line in searched[1].splitlines()] + [path.strip() for path in named]


def check_clang_reports(clang: Path, environment: Mapping[str, str], roots: Sequence[Path]) -> None:
    resource = run([clang, "-print-resource-dir"], environment)
    paths = [text_of(resource.stdout).strip()]
    for target in TARGETS:
        report = run([clang, f"--target={target}", "-v", "-E", "-x", "c++", "-"], environment)
        paths += reported_paths(text_of(report.stderr))
    for path in paths:
        require_inside(path, roots)


def require_version(tool: Path, environment: Mapping[str, str]) -> None:
    done = run([tool, "--version"], environment)
    found = re.search(r"version (\S+)", text_of(done.stdout))
    version = found[1] if found else "none"
    if done.returncode != 0 or version != LLVM_VERSION:
        raise Refusal(f"{tool} is version {version}, and the pin is {LLVM_VERSION}")


def resolve() -> Toolchain:
    bare = bare_environment()
    installation = find_visual_studio(bare)
    roots = allowed_roots(installation)
    environment = developer_environment(installation, bare)
    check_search_paths(bare, environment, roots)
    llvm = installation / "VC" / "Tools" / "Llvm" / "x64" / "bin"
    tools = [require_tool(llvm / name, roots) for name in ("clang++.exe", "clang-format.exe", "clang-tidy.exe")]
    for tool in tools:
        require_version(tool, environment)
    clang, clang_format, clang_tidy = tools
    check_clang_reports(clang, environment, roots)
    require_tool(GIT, [PROGRAM_FILES / "Git"])
    return Toolchain(environment=environment, clang=clang, clang_format=clang_format, clang_tidy=clang_tidy,
                     msvc_version=environment["VCToolsVersion"],
                     sdk_version=environment["WindowsSDKVersion"].rstrip("\\"))
