"""The environment every operation builds from scratch, the pinned LLVM tools and the roots no path may leave.

Foundation decisions 42 to 44 and the LLVM 22 toolchain decisions. Nothing here reads the caller's PATH, compiler,
Unreal, AutoSDK or LLVM variables. It also holds the verdicts every operation shares.
"""

from __future__ import annotations

import os
import posixpath
import re
import subprocess
from collections.abc import Iterator, Mapping, Sequence
from enum import Enum
from pathlib import Path
from typing import NamedTuple

import programs
from programs import PROGRAM_FILES_X86, SYSTEM32, WINDOWS, Refusal

REPOSITORY = Path(__file__).resolve().parents[1]
LLVM_VERSION = "22.1.8"
WINDOWS_LLVM = Path(rf"C:\Toolchains\llvm-{LLVM_VERSION}")
LINUX_LLVM = f"/usr/local/lib/llvm-{LLVM_VERSION}"
LLVM_VARIABLE = "SKELETON_SOLVER_LLVM"  # the host's pinned root, given to CMake alone
VISUAL_STUDIO_LLVM = Path("VC") / "Tools" / "Llvm"  # under the installation: another LLVM
OTHER_LINUX_LLVM = "/usr/lib/llvm-"  # how the path of a distribution's LLVM starts
MSVC_TOOLSETS = ("tools", "msvc")  # the components, in lower case, under which each installed toolset lies
TARGETS = ("x86_64-pc-windows-msvc", "aarch64-pc-windows-msvc")
VISUAL_STUDIO_RELEASE = 2022
VISUAL_STUDIO_VERSIONS = "[17.0,18.0)"  # that release's installer versions
INSTALLER = PROGRAM_FILES_X86 / "Microsoft Visual Studio" / "Installer"
SEARCH_PATHS = ("PATH", "INCLUDE", "EXTERNAL_INCLUDE", "LIB", "LIBPATH")
BUILT_VARIABLES = ("VCToolsVersion", "VCToolsInstallDir", "WindowsSDKVersion")  # what resolve reads


class Verdict(Enum):
    """What an operation says of itself; the value is its exit code."""

    PASS = 0
    FAIL = 1
    INCOMPLETE = 2


def worst(verdicts: Sequence[Verdict]) -> Verdict:
    """FAIL outranks INCOMPLETE, which outranks PASS (foundation decision 27)."""
    return next((each for each in (Verdict.FAIL, Verdict.INCOMPLETE) if each in verdicts), Verdict.PASS)


def verdict_of(exit_code: int) -> Verdict:
    """The verdict a program's exit code is: its own for 0 to 2, and FAIL for any other."""
    return Verdict(exit_code) if exit_code in {each.value for each in Verdict} else Verdict.FAIL


class Toolchain(NamedTuple):
    environment: dict[str, str]
    installation: Path  # Visual Studio's
    roots: tuple[Path, ...]  # where a path may lead
    clang: Path
    clang_format: Path
    clang_tidy: Path
    msvc_version: str
    sdk_version: str


# -- reach -------------------------------------------------------------------------------------------------------------


def allowed_roots(installation: Path) -> tuple[Path, ...]:
    return (installation, INSTALLER, PROGRAM_FILES_X86 / "Windows Kits", PROGRAM_FILES_X86 / "Microsoft SDKs", WINDOWS,
            REPOSITORY, WINDOWS_LLVM)


def windows_other_llvms(installation: Path) -> list[str]:
    """Visual Studio's LLVM, links followed, as the one other LLVM a Windows path may lead into."""
    return [os.path.realpath(installation / VISUAL_STUDIO_LLVM)]


def llvm_spelling(path: str) -> str:
    return posixpath.normpath(path.replace("\\", "/")).casefold()


def refuse_other_llvm(path: str, others: Sequence[str]) -> None:
    """Refuse a path, already resolved, that begins with another LLVM's; case and slash form do not matter."""
    if any(llvm_spelling(path).startswith(llvm_spelling(other)) for other in others):
        raise Refusal(f"inside another LLVM, not opened: {path}")


# -- the toolchain -----------------------------------------------------------------------------------------------------


def find_visual_studio(environment: Mapping[str, str]) -> Path:
    vswhere = programs.require_tool(INSTALLER / "vswhere.exe", [INSTALLER])
    command = [vswhere, "-latest", "-version", VISUAL_STUDIO_VERSIONS, "-products", "*", "-utf8", "-property",
               "installationPath"]
    done = programs.run_or_refuse("vswhere", command, environment)
    installation = programs.text_of(done.stdout).strip()
    if not installation:
        raise Refusal(f"vswhere found no Visual Studio {VISUAL_STUDIO_RELEASE}")
    return Path(installation)


def developer_environment(installation: Path, bare: Mapping[str, str]) -> dict[str, str]:
    batch = programs.require_tool(installation / "VC" / "Auxiliary" / "Build" / "vcvars64.bat", [installation])
    # One string, as cmd reads these quotes itself and would not understand an argument list's escapes.
    command = f'"{bare["ComSpec"]}" /d /s /c ""{batch}" >nul && set"'
    # cmd searches its working directory before PATH, so it is one that only an administrator writes.
    done = programs.run_or_refuse("vcvars64.bat", command, bare, cwd=SYSTEM32)
    # cmd writes its variables in the console's OEM code page.
    lines = done.stdout.decode("oem", errors="replace").splitlines()
    built = dict(line.split("=", 1) for line in lines if "=" in line and not line.startswith("="))
    missing = [name for name in BUILT_VARIABLES if name not in built]
    if missing:
        raise Refusal(f"vcvars64.bat set no {', '.join(missing)}: {programs.text_of(done.stderr).strip()}")
    return built


def added_path_entries(bare: Mapping[str, str], built: Mapping[str, str]) -> Iterator[tuple[str, str]]:
    """Each path in a variable that vcvars set or changed: every part of a search path, and any absolute part."""
    for name, value in built.items():
        if bare.get(name) != value:
            searched = name.upper() in SEARCH_PATHS
            yield from ((name, part) for part in value.split(";") if part and (searched or os.path.isabs(part)))


def without_other_llvm(environment: Mapping[str, str], installation: Path) -> dict[str, str]:
    """The environment without any search-path entry inside Visual Studio's LLVM, which vcvars puts first on PATH."""
    others = [installation / VISUAL_STUDIO_LLVM]

    def kept(value: str) -> str:
        return ";".join(part for part in value.split(";") if not part or not programs.is_inside(part, others))

    return {name: kept(value) if name.upper() in SEARCH_PATHS else value for name, value in environment.items()}


def check_search_paths(bare: Mapping[str, str], built: Mapping[str, str], roots: Sequence[Path]) -> None:
    """Refuse any path vcvars added that leaves the roots, and any relative entry of a search path."""
    for name, part in added_path_entries(bare, built):
        if not os.path.isabs(part):
            raise Refusal(f"relative entry in {name}: {part}")
        programs.require_inside(part, roots)


def reported_paths(report: str) -> list[str]:
    """The include directories and installation directory a `clang -v` report names; a configuration file is refused."""
    searched = re.search(r"^#include <\.\.\.> search starts here:\n(.*?)^End of search list\.", report,
                         re.MULTILINE | re.DOTALL)
    if not searched:
        raise Refusal("clang reported no include search list")
    configuration = re.search(r"^(?:User |System )?[Cc]onfiguration file: (.+)$", report, re.MULTILINE)
    if configuration:
        raise Refusal(f"clang reported a configuration file, which would change every build: "
                      f"{configuration[1].strip()}")
    named = re.findall(r"^InstalledDir: (.+)$", report, re.MULTILINE)
    return [line.strip() for line in searched[1].splitlines()] + [path.strip() for path in named]


def require_toolset_headers(reported: Sequence[str], environment: Mapping[str, str]) -> None:
    """Every MSVC toolset directory that clang reports is under VCToolsInstallDir, not another installed toolset."""
    toolset = Path(environment["VCToolsInstallDir"])
    for path in reported:
        lowered = [part.casefold() for part in Path(path).parts]
        in_a_toolset = any(lowered[index:index + 2] == list(MSVC_TOOLSETS) for index in range(len(lowered)))
        if in_a_toolset and not programs.is_inside(path, [toolset]):
            raise Refusal(f"in an MSVC toolset other than VCToolsInstallDir, not opened: {path}")


def check_clang_reports(clang: Path, environment: Mapping[str, str], roots: Sequence[Path],
                        installation: Path) -> None:
    resource = programs.run_or_refuse("clang -print-resource-dir", [clang, "-print-resource-dir"], environment)
    paths = [programs.text_of(resource.stdout).strip()]
    for target in TARGETS:
        command = [clang, f"--target={target}", "-v", "-E", "-x", "c++", "-"]
        report = programs.run_or_refuse(f"clang -v for {target}", command, environment)
        paths += reported_paths(programs.text_of(report.stderr))
    others = windows_other_llvms(installation)
    for path in paths:
        programs.require_inside(path, roots)
        refuse_other_llvm(os.path.realpath(path), others)
    require_toolset_headers(paths, environment)


def reported_version(done: subprocess.CompletedProcess[bytes]) -> str:
    found = re.search(r"version (\S+)", programs.text_of(done.stdout))
    return found[1] if found else "none"


def require_pinned_version(tool: object, done: subprocess.CompletedProcess[bytes]) -> None:
    """The answer of `<tool> --version` is exactly the pinned release."""
    version = reported_version(done)
    if done.returncode != 0 or version != LLVM_VERSION:
        raise Refusal(f"{tool} is version {version}, and the pin is {LLVM_VERSION}")


def require_version(tool: Path, environment: Mapping[str, str]) -> None:
    require_pinned_version(tool, programs.run([tool, "--version"], environment))


def resolve() -> Toolchain:
    bare = programs.bare_environment()
    installation = find_visual_studio(bare)
    roots = allowed_roots(installation)
    environment = without_other_llvm(developer_environment(installation, bare), installation)
    check_search_paths(bare, environment, roots)
    llvm = WINDOWS_LLVM / "bin"
    names = ("clang++.exe", "clang-format.exe", "clang-tidy.exe")
    tools = [programs.require_tool(llvm / name, roots) for name in names]
    for tool in tools:
        require_version(tool, environment)
    clang, clang_format, clang_tidy = tools
    check_clang_reports(clang, environment, roots, installation)
    programs.require_tool(programs.GIT, [programs.GIT_ROOT])
    return Toolchain(environment=environment, installation=installation, roots=roots, clang=clang,
                     clang_format=clang_format, clang_tidy=clang_tidy, msvc_version=environment["VCToolsVersion"],
                     sdk_version=environment["WindowsSDKVersion"].rstrip("\\"))
