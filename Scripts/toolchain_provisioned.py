"""The toolchain on a Linux host: what `provision` built, refused unless it matches the lock, with each tool held to its
own pin (Linux workspace decisions 8, 11, 12 and 22). `toolchains.resolve` reaches it where `hosts` names it.
"""

from __future__ import annotations

from pathlib import Path

import hosts
import linux_side
import programs
import provision
import toolchains
from programs import Refusal
from toolchain_layout import CLANG_FORMAT, CLANG_TIDY, LLVM_VERSION
from toolchains import REPOSITORY, Toolchain

REPORT_SOURCE = "/dev/null"  # what the compiler is asked to read, to report its search


def require_gcc_version(gcc: Path, environment: dict[str, str], pin: str) -> None:
    """GCC names its version by a flag of its own, and `--version` carries conda-forge's build."""
    done = programs.run([gcc, "-dumpfullversion"], environment)
    version = programs.text_of(done.stdout).strip()
    if done.returncode != 0 or version != pin:
        raise Refusal(f"{gcc} is version {version or 'none'}, and the pin is {pin}")


def resolve() -> Toolchain:
    side = hosts.LINUX_SIDE
    root = Path(side.root)
    provision.use_current(root)
    environment = programs.bare_environment()
    roots = (root, REPOSITORY, Path(linux_side.USR))
    tools = [(Path(side.tool("clang++")), side.clang_version), (root / CLANG_FORMAT, LLVM_VERSION),
             (root / CLANG_TIDY, LLVM_VERSION)]
    clang, clang_format, clang_tidy = toolchains.held_to_their_pins(tools, environment, roots)
    gcc = programs.require_tool(Path(side.gcc_bin) / "g++", roots)
    require_gcc_version(gcc, environment, side.gcc_version)
    toolchains.checked_clang_reports(clang, environment, [Path(each) for each in side.compiler_roots],
                                     [toolchains.OTHER_LINUX_LLVM], side.clang_targets, REPORT_SOURCE)
    return toolchains.with_git_required(Toolchain(
        environment=environment, installation=root, roots=roots, clang=clang, clang_format=clang_format,
        clang_tidy=clang_tidy,
        description=(f"clang {side.clang_version}, clang-format and clang-tidy {LLVM_VERSION}, GCC {side.gcc_version} "
                     f"(provisioned at {root})")))
