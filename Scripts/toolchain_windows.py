"""The toolchain on Windows: Visual Studio's environment and the pinned LLVM at its Windows path (foundation decisions 42
to 44 and the LLVM 22 toolchain decisions). `toolchains.resolve` reaches it where `hosts` names it.
"""

from __future__ import annotations

import os
from collections.abc import Iterator, Mapping, Sequence
from pathlib import Path

import hosts
import programs
import toolchains
from programs import Refusal
from toolchains import REPOSITORY, Toolchain, windows_other_llvms
from windows_api import PROGRAM_FILES_X86, SYSTEM32, WINDOWS

MSVC_TOOLSETS = ("tools", "msvc")  # the components, in lower case, under which each installed toolset lies
VISUAL_STUDIO_RELEASE = 2022
VISUAL_STUDIO_VERSIONS = "[17.0,18.0)"  # that release's installer versions
INSTALLER = PROGRAM_FILES_X86 / "Microsoft Visual Studio" / "Installer"
SEARCH_PATHS = ("PATH", "INCLUDE", "EXTERNAL_INCLUDE", "LIB", "LIBPATH")
BUILT_VARIABLES = ("VCToolsVersion", "VCToolsInstallDir", "WindowsSDKVersion")  # what resolve reads


def windows_llvm_tool(name: str) -> Path:
    return hosts.host_api.WINDOWS_LLVM / "bin" / f"{name}.exe"


def allowed_roots(installation: Path) -> tuple[Path, ...]:
    return (installation, INSTALLER, PROGRAM_FILES_X86 / "Windows Kits", PROGRAM_FILES_X86 / "Microsoft SDKs", WINDOWS,
            REPOSITORY, hosts.host_api.WINDOWS_LLVM)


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


def checked_without_other_llvm(bare: Mapping[str, str], built: Mapping[str, str], installation: Path,
                               roots: Sequence[Path]) -> dict[str, str]:
    """Check vcvars' additions before resolving any entry to drop Visual Studio's LLVM from the search paths."""
    check_search_paths(bare, built, roots)
    others = windows_other_llvms(installation)

    def kept(value: str) -> str:
        return ";".join(part for part in value.split(";")
                        if not part or not toolchains.is_other_llvm(os.path.realpath(part), others))

    return {name: kept(value) if name.upper() in SEARCH_PATHS else value for name, value in built.items()}


def check_search_paths(bare: Mapping[str, str], built: Mapping[str, str], roots: Sequence[Path]) -> None:
    """Refuse any path vcvars added that leaves the roots, and any relative entry of a search path."""
    for name, part in added_path_entries(bare, built):
        if not os.path.isabs(part):
            raise Refusal(f"relative entry in {name}: {part}")
        programs.require_inside(part, roots)


def is_in_a_toolset(path: str) -> bool:
    lowered = [part.casefold() for part in Path(path).parts]
    return any(lowered[index:index + 2] == list(MSVC_TOOLSETS) for index in range(len(lowered)))


def require_toolset_headers(reported: Sequence[str], environment: Mapping[str, str]) -> None:
    """Every MSVC toolset directory that clang reports, as spelt and with links followed, is under VCToolsInstallDir,
    not another installed toolset."""
    toolset = Path(environment["VCToolsInstallDir"])
    for path in reported:
        for form in (path, os.path.realpath(path)):
            if is_in_a_toolset(form) and not programs.is_inside(form, [toolset]):
                raise Refusal(f"in an MSVC toolset other than VCToolsInstallDir, not opened: {path}")


def check_clang_reports(clang: Path, environment: Mapping[str, str], roots: Sequence[Path],
                        installation: Path) -> None:
    paths = toolchains.checked_clang_reports(clang, environment, roots, windows_other_llvms(installation),
                                             hosts.LINT.targets, "-")
    require_toolset_headers(paths, environment)


def resolve() -> Toolchain:
    bare = programs.bare_environment()
    installation = find_visual_studio(bare)
    roots = allowed_roots(installation)
    built = developer_environment(installation, bare)
    environment = checked_without_other_llvm(bare, built, installation, roots)
    names = ("clang++", "clang-format", "clang-tidy")
    tools = [(windows_llvm_tool(name), toolchains.LLVM_VERSION) for name in names]
    clang, clang_format, clang_tidy = toolchains.held_to_their_pins(tools, environment, roots)
    check_clang_reports(clang, environment, roots, installation)
    msvc_version, sdk_version = environment["VCToolsVersion"], environment["WindowsSDKVersion"].rstrip("\\")
    return toolchains.with_git_required(Toolchain(
        environment=environment, installation=installation, roots=roots, clang=clang, clang_format=clang_format,
        clang_tidy=clang_tidy,
        description=f"LLVM {toolchains.LLVM_VERSION} (pinned), MSVC {msvc_version}, SDK {sdk_version}"))
