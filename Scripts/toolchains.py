"""The environment every operation builds from scratch, the pinned LLVM tools and the roots no path may leave.

Foundation decisions 42 to 44. Nothing here reads the caller's PATH, compiler, Unreal, AutoSDK or LLVM variables.
It also holds what every operation shares: its verdicts and how it runs a program.
"""

from __future__ import annotations

import os
import re
import subprocess
import sys
import tempfile
from collections.abc import Callable, Iterable, Iterator, Mapping, Sequence
from concurrent.futures import ThreadPoolExecutor
from enum import Enum
from pathlib import Path
from typing import NamedTuple, TypeVar

REPOSITORY = Path(__file__).resolve().parents[1]
LLVM_VERSION = "19.1.5"
TARGETS = ("x86_64-pc-windows-msvc", "aarch64-pc-windows-msvc")
Item = TypeVar("Item")
Result = TypeVar("Result")

WINDOWS = Path(r"C:\Windows")
SYSTEM32 = WINDOWS / "System32"
PROGRAM_FILES = Path(r"C:\Program Files")
PROGRAM_FILES_X86 = Path(r"C:\Program Files (x86)")
INSTALLER = PROGRAM_FILES_X86 / "Microsoft Visual Studio" / "Installer"
GIT_ROOT = PROGRAM_FILES / "Git"
GIT = GIT_ROOT / "cmd" / "git.exe"
SEARCH_PATHS = ("PATH", "INCLUDE", "EXTERNAL_INCLUDE", "LIB", "LIBPATH")
BUILT_VARIABLES = ("VCToolsInstallDir", "VCToolsVersion", "WindowsSDKVersion")


class Verdict(Enum):
    """What an operation says of itself; the value is its exit code."""

    PASS = 0
    FAIL = 1
    INCOMPLETE = 2


class Refusal(Exception):
    """What could not run or was refused: the operation that meets it is INCOMPLETE."""


class Toolchain(NamedTuple):
    environment: dict[str, str]
    installation: Path  # Visual Studio's
    roots: tuple[Path, ...]  # where a path may lead
    clang: Path
    clang_format: Path
    clang_tidy: Path
    msvc_version: str
    sdk_version: str


# -- running -----------------------------------------------------------------------------------------------------------


def bare_environment() -> dict[str, str]:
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


def with_git(environment: Mapping[str, str]) -> dict[str, str]:
    """The environment with Git's directory on its PATH, for a program that runs git by name."""
    return dict(environment) | {"PATH": f"{environment['PATH']};{GIT.parent}"}


def run(command: Sequence[str | Path] | str, environment: Mapping[str, str], *, cwd: Path | None = None,
        data: bytes = b"") -> subprocess.CompletedProcess[bytes]:
    arguments = command if isinstance(command, str) else [str(part) for part in command]
    try:
        return subprocess.run(arguments, env=dict(environment), cwd=cwd, input=data, capture_output=True, timeout=600,
                              check=False)
    except (OSError, subprocess.TimeoutExpired) as error:
        raise Refusal(f"could not run {arguments}: {error}") from error


def run_or_refuse(what: str, command: Sequence[str | Path] | str, environment: Mapping[str, str], *,
                  cwd: Path | None = None, data: bytes = b"") -> subprocess.CompletedProcess[bytes]:
    """Run a program that has to succeed."""
    done = run(command, environment, cwd=cwd, data=data)
    if done.returncode != 0:
        raise Refusal(f"{what} failed: {text_of(done.stderr).strip()}")
    return done


def stream(command: Sequence[str | Path], environment: Mapping[str, str], cwd: Path) -> int:
    """Run a program that writes where this one does, after what this one has written; return its exit code."""
    sys.stdout.flush()
    return subprocess.run([str(part) for part in command], cwd=cwd, env=dict(environment), check=False).returncode


def parallel_map(function: Callable[[Item], Result], items: Iterable[Item]) -> list[Result]:
    """Each item's result, in the items' order, with no more running at once than there are processors."""
    with ThreadPoolExecutor(os.cpu_count()) as pool:
        return list(pool.map(function, items))


def text_of(output: bytes) -> str:
    return output.decode("utf-8", errors="replace").replace("\r\n", "\n")


# -- reach -------------------------------------------------------------------------------------------------------------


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


def allowed_roots(installation: Path) -> tuple[Path, ...]:
    return (installation, INSTALLER, PROGRAM_FILES_X86 / "Windows Kits", PROGRAM_FILES_X86 / "Microsoft SDKs", WINDOWS,
            REPOSITORY)


# -- git ---------------------------------------------------------------------------------------------------------------


def git(root: Path, *arguments: str) -> str:
    require_tool(GIT, [GIT_ROOT])
    done = run_or_refuse(f"git {' '.join(arguments)}", [GIT, "--no-optional-locks", "-C", root, *arguments],
                         bare_environment())
    # A file name that is not UTF-8 survives the round trip back to the file system.
    return done.stdout.decode("utf-8", errors="surrogateescape")


def report_tree(root: Path) -> None:
    commit = git(root, "rev-parse", "HEAD").strip()
    changes = git(root, "status", "--porcelain").splitlines()
    print(f"commit: {commit}")
    print("tree: not clean" if changes else "tree: clean")
    for change in changes:
        print(f"  {change}")


# -- the toolchain -----------------------------------------------------------------------------------------------------


def find_visual_studio(environment: Mapping[str, str]) -> Path:
    vswhere = require_tool(INSTALLER / "vswhere.exe", [INSTALLER])
    done = run_or_refuse("vswhere", [vswhere, "-latest", "-products", "*", "-utf8", "-property", "installationPath"],
                         environment)
    installation = text_of(done.stdout).strip()
    if not installation:
        raise Refusal("vswhere found no Visual Studio")
    return Path(installation)


def developer_environment(installation: Path, bare: Mapping[str, str]) -> dict[str, str]:
    batch = require_tool(installation / "VC" / "Auxiliary" / "Build" / "vcvars64.bat", [installation])
    # One string, as cmd reads these quotes itself and would not understand an argument list's escapes.
    command = f'"{bare["ComSpec"]}" /d /s /c ""{batch}" >nul && set"'
    # cmd searches its working directory before PATH, so it is one that only an administrator writes.
    done = run_or_refuse("vcvars64.bat", command, bare, cwd=SYSTEM32)
    # cmd writes its variables in the console's OEM code page.
    lines = done.stdout.decode("oem", errors="replace").splitlines()
    built = dict(line.split("=", 1) for line in lines if "=" in line and not line.startswith("="))
    missing = [name for name in BUILT_VARIABLES if name not in built]
    if missing:
        raise Refusal(f"vcvars64.bat set no {', '.join(missing)}: {text_of(done.stderr).strip()}")
    return built


def added_path_entries(bare: Mapping[str, str], built: Mapping[str, str]) -> Iterator[tuple[str, str]]:
    """Each path in a variable that vcvars set or changed: every part of a search path, and any absolute part."""
    for name, value in built.items():
        if bare.get(name) != value:
            searched = name.upper() in SEARCH_PATHS
            yield from ((name, part) for part in value.split(";") if part and (searched or os.path.isabs(part)))


def check_search_paths(bare: Mapping[str, str], built: Mapping[str, str], roots: Sequence[Path]) -> None:
    """Refuse any path vcvars added that leaves the roots, and any relative entry of a search path."""
    for name, part in added_path_entries(bare, built):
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
    resource = run_or_refuse("clang -print-resource-dir", [clang, "-print-resource-dir"], environment)
    paths = [text_of(resource.stdout).strip()]
    for target in TARGETS:
        report = run_or_refuse(f"clang -v for {target}", [clang, f"--target={target}", "-v", "-E", "-x", "c++", "-"],
                               environment)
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
    require_tool(GIT, [GIT_ROOT])
    return Toolchain(environment=environment, installation=installation, roots=roots, clang=clang,
                     clang_format=clang_format, clang_tidy=clang_tidy, msvc_version=environment["VCToolsVersion"],
                     sdk_version=environment["WindowsSDKVersion"].rstrip("\\"))
