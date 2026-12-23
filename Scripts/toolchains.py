"""The environment every operation builds from scratch, the pinned LLVM tools and the roots no path may leave.

Foundation decisions 42 to 44 and the LLVM 22 toolchain decisions. Nothing here reads the caller's PATH, compiler,
Unreal, AutoSDK or LLVM variables. It also holds the verdicts every operation shares.
"""

from __future__ import annotations

import os
import posixpath
import re
import subprocess
from collections.abc import Callable, Iterator, Mapping, Sequence
from enum import Enum
from pathlib import Path
from typing import NamedTuple

import programs
import provision
from hosts import IS_WINDOWS
from programs import PROGRAM_FILES_X86, SYSTEM32, WINDOWS, Refusal

REPOSITORY = Path(__file__).resolve().parents[1]
LLVM_VERSION = "22.1.8"
LINUX_WORKSPACE_CLANG_VERSION = "22.1.5"  # conda-forge has no clang 22.1.8 (Linux workspace decision 12)
LINUX_WORKSPACE_GCC_VERSION = "15.2.0"
LINUX_CLANG_VERSION = LLVM_VERSION if IS_WINDOWS else LINUX_WORKSPACE_CLANG_VERSION  # of the Linux presets' compiler
WINDOWS_LLVM = Path(rf"C:\Toolchains\llvm-{LLVM_VERSION}")
LINUX_LLVM = f"/usr/local/lib/llvm-{LLVM_VERSION}" if IS_WINDOWS else provision.toolchain_root().as_posix()
LINUX_GCC = "/usr/bin" if IS_WINDOWS else f"{LINUX_LLVM}/bin"  # where `g++` and `gcc` are, for a Linux preset
# A Linux host's presets find the toolchain's programs before the host's, `llvm-symbolizer` among them (SSC.D519).
LINUX_STAGE_PATH = programs.LINUX_SEARCH_PATH if IS_WINDOWS else f"{LINUX_LLVM}/bin:{programs.LINUX_SEARCH_PATH}"
LLVM_VARIABLE = "SKELETON_SOLVER_LLVM"  # the host's pinned root, given to CMake alone
GCC_VARIABLE = "SKELETON_SOLVER_GCC"  # and this its GCC's, for a Linux preset
TOOLCHAIN_VARIABLE = "SKELETON_SOLVER_TOOLCHAIN"  # and this the provisioned toolchain's, where there is one
VISUAL_STUDIO_LLVM = Path("VC") / "Tools" / "Llvm"  # under the installation: another LLVM
OTHER_LINUX_LLVM = "/usr/lib/llvm-"  # how the path of a distribution's LLVM starts
MSVC_TOOLSETS = ("tools", "msvc")  # the components, in lower case, under which each installed toolset lies
LINUX_TARGETS = ("x86_64-linux-gnu", "aarch64-linux-gnu")
TARGETS = ("x86_64-pc-windows-msvc", "aarch64-pc-windows-msvc") if IS_WINDOWS else LINUX_TARGETS  # lint's two
CONDA_TARGET = "x86_64-conda-linux-gnu"  # what the provisioned clang compiles for, under its configuration file
LINUX_CLANG_TARGETS = LINUX_TARGETS if IS_WINDOWS else (CONDA_TARGET,)  # what a Linux preset's compiler is asked about
VISUAL_STUDIO_RELEASE = 2022
VISUAL_STUDIO_VERSIONS = "[17.0,18.0)"  # that release's installer versions
INSTALLER = PROGRAM_FILES_X86 / "Microsoft Visual Studio" / "Installer"
SEARCH_PATHS = ("PATH", "INCLUDE", "EXTERNAL_INCLUDE", "LIB", "LIBPATH")
BUILT_VARIABLES = ("VCToolsVersion", "VCToolsInstallDir", "WindowsSDKVersion")  # what resolve reads
Run = Callable[[Sequence[str | Path]], subprocess.CompletedProcess[bytes]]  # a program on the host that asks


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


def target_flags(target: str) -> list[str]:
    """What a lint target reads against beyond the compiler's own search: here, the target's provisioned sysroot and
    GCC, whose conda triple clang-tidy's wheel does not search for."""
    if IS_WINDOWS:
        return []
    triple = target.replace("-linux-gnu", "-conda-linux-gnu")
    return [f"--sysroot={LINUX_LLVM}/{triple}/sysroot",
            f"--gcc-install-dir={LINUX_LLVM}/lib/gcc/{triple}/{LINUX_WORKSPACE_GCC_VERSION}"]


def windows_llvm_tool(name: str) -> Path:
    return WINDOWS_LLVM / "bin" / f"{name}.exe"


def linux_llvm_tool(name: str) -> str:
    return f"{LINUX_LLVM}/bin/{name}"


def allowed_roots(installation: Path) -> tuple[Path, ...]:
    return (installation, INSTALLER, PROGRAM_FILES_X86 / "Windows Kits", PROGRAM_FILES_X86 / "Microsoft SDKs", WINDOWS,
            REPOSITORY, WINDOWS_LLVM)


def windows_other_llvms(installation: Path) -> list[str]:
    """Visual Studio's LLVM, links followed, as the one other LLVM a Windows path may lead into."""
    return [os.path.realpath(installation / VISUAL_STUDIO_LLVM)]


def spelling(path: str) -> str:
    """The one form in which two paths are compared as text: slashes, dots and case do not matter."""
    return posixpath.normpath(path.replace("\\", "/")).casefold()


def is_other_llvm(path: str, others: Sequence[str]) -> bool:
    """Whether a path, already resolved, begins with another LLVM's."""
    return any(spelling(path).startswith(spelling(other)) for other in others)


def refuse_other_llvm(path: str, others: Sequence[str]) -> None:
    if is_other_llvm(path, others):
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


def checked_without_other_llvm(bare: Mapping[str, str], built: Mapping[str, str], installation: Path,
                               roots: Sequence[Path]) -> dict[str, str]:
    """Check vcvars' additions before resolving any entry to drop Visual Studio's LLVM from the search paths."""
    check_search_paths(bare, built, roots)
    others = windows_other_llvms(installation)

    def kept(value: str) -> str:
        return ";".join(part for part in value.split(";")
                        if not part or not is_other_llvm(os.path.realpath(part), others))

    return {name: kept(value) if name.upper() in SEARCH_PATHS else value for name, value in built.items()}


def check_search_paths(bare: Mapping[str, str], built: Mapping[str, str], roots: Sequence[Path]) -> None:
    """Refuse any path vcvars added that leaves the roots, and any relative entry of a search path."""
    for name, part in added_path_entries(bare, built):
        if not os.path.isabs(part):
            raise Refusal(f"relative entry in {name}: {part}")
        programs.require_inside(part, roots)


def is_provisioned_configuration(path: str) -> bool:
    """The conda configuration file that the provisioned clang needs to find its headers (Linux workspace decision 22)."""
    return not IS_WINDOWS and programs.is_inside(path, [Path(LINUX_LLVM)])


def reported_paths(report: str) -> list[str]:
    """The include directories and installation directory a `clang -v` report names; a configuration file is refused
    unless it is the provisioned toolchain's."""
    searched = re.search(r"^#include <\.\.\.> search starts here:\n(.*?)^End of search list\.", report,
                         re.MULTILINE | re.DOTALL)
    if not searched:
        raise Refusal("clang reported no include search list")
    configuration = re.search(r"^(?:User |System )?[Cc]onfiguration file: (.+)$", report, re.MULTILINE)
    if configuration and not is_provisioned_configuration(configuration[1].strip()):
        raise Refusal(f"clang reported a configuration file, which would change every build: "
                      f"{configuration[1].strip()}")
    named = re.findall(r"^InstalledDir: (.+)$", report, re.MULTILINE)
    return [line.strip() for line in searched[1].splitlines()] + [path.strip() for path in named]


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


def run_in(environment: Mapping[str, str]) -> Run:
    """Programs run on Windows, in this environment."""

    def run(command: Sequence[str | Path]) -> subprocess.CompletedProcess[bytes]:
        return programs.run(command, environment)

    return run


def clang_reported_paths(clang: Path | str, run: Run, targets: Sequence[str], source: str) -> list[str]:
    """The resource directory and what `clang -v` names for each target, from the host's own run of the compiler."""
    resource = run([clang, "-print-resource-dir"])
    programs.require_succeeded("clang -print-resource-dir", resource)
    paths = [programs.text_of(resource.stdout).strip()]
    for target in targets:
        report = run([clang, f"--target={target}", "-v", "-E", "-x", "c++", source])
        programs.require_succeeded(f"clang -v for {target}", report)
        paths += reported_paths(programs.text_of(report.stderr))
    return paths


def check_clang_reports(clang: Path, environment: Mapping[str, str], roots: Sequence[Path],
                        installation: Path) -> None:
    paths = clang_reported_paths(clang, run_in(environment), TARGETS, "-")
    others = windows_other_llvms(installation)
    for path in paths:
        programs.require_inside(path, roots)
        refuse_other_llvm(os.path.realpath(path), others)
    require_toolset_headers(paths, environment)


def reported_version(done: subprocess.CompletedProcess[bytes]) -> str:
    found = re.search(r"version (\S+)", programs.text_of(done.stdout))
    return found[1] if found else "none"


def require_version(tool: Path | str, run: Run, pin: str = LLVM_VERSION) -> None:
    """The answer of `<tool> --version` is exactly its pinned release."""
    done = run([tool, "--version"])
    version = reported_version(done)
    if done.returncode != 0 or version != pin:
        raise Refusal(f"{tool} is version {version}, and the pin is {pin}")


def resolve_provisioned() -> Toolchain:
    """The toolchain `provision` built, refused unless it matches the lock, and each tool held to its own pin."""
    provision.require_current(Path(LINUX_LLVM))
    environment = programs.bare_environment()
    root = Path(LINUX_LLVM)
    roots = (root, REPOSITORY, provision.HOST_ROOT)
    clang = programs.require_tool(root / "bin" / "clang++", roots)
    clang_format = programs.require_tool(root / provision.CLANG_FORMAT, roots)
    clang_tidy = programs.require_tool(root / provision.CLANG_TIDY, roots)
    require_version(clang, run_in(environment), LINUX_WORKSPACE_CLANG_VERSION)
    require_version(clang_format, run_in(environment))
    require_version(clang_tidy, run_in(environment))
    programs.require_tool(programs.GIT, [programs.GIT_ROOT])
    return Toolchain(environment=environment, installation=root, roots=roots, clang=clang, clang_format=clang_format,
                     clang_tidy=clang_tidy, msvc_version="", sdk_version="")


def described(toolchain: Toolchain) -> str:
    if IS_WINDOWS:
        return f"LLVM {LLVM_VERSION} (pinned), MSVC {toolchain.msvc_version}, SDK {toolchain.sdk_version}"
    return (f"clang {LINUX_WORKSPACE_CLANG_VERSION}, clang-format and clang-tidy {LLVM_VERSION}, "
            f"GCC {LINUX_WORKSPACE_GCC_VERSION} (provisioned at {toolchain.installation})")


def resolve() -> Toolchain:
    if not IS_WINDOWS:
        return resolve_provisioned()
    bare = programs.bare_environment()
    installation = find_visual_studio(bare)
    roots = allowed_roots(installation)
    built = developer_environment(installation, bare)
    environment = checked_without_other_llvm(bare, built, installation, roots)
    names = ("clang++", "clang-format", "clang-tidy")
    tools = [programs.require_tool(windows_llvm_tool(name), roots) for name in names]
    for tool in tools:
        require_version(tool, run_in(environment))
    clang, clang_format, clang_tidy = tools
    check_clang_reports(clang, environment, roots, installation)
    programs.require_tool(programs.GIT, [programs.GIT_ROOT])
    return Toolchain(environment=environment, installation=installation, roots=roots, clang=clang,
                     clang_format=clang_format, clang_tidy=clang_tidy, msvc_version=environment["VCToolsVersion"],
                     sdk_version=environment["WindowsSDKVersion"].rstrip("\\"))
