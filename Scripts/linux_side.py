"""Where a Linux preset's tools are and what they must be: one record, in WSL from Windows or provisioned on a Linux host
(Linux workspace decisions 1, 12, 16, 19 and 22). `hosts` chooses between them.
"""

from __future__ import annotations

from collections.abc import Mapping
from pathlib import Path
from typing import NamedTuple

from toolchain_layout import LINUX_TARGETS, LLVM_VERSION, PROVISIONED_CLANG_VERSION, PROVISIONED_GCC_VERSION, X64_TARGET, conda_triple

USR = "/usr"  # what a Linux host gives: CMake, Ninja, QEMU, Python and Git (decision 9)
SEARCH_PATH = "/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin"
ENVIRONMENT = {"PATH": SEARCH_PATH, "LANG": "C.UTF-8", "TMPDIR": "/tmp"}
WINDOW_VARIABLES = ("DISPLAY", "XAUTHORITY", "XDG_RUNTIME_DIR")  # what a window needs on a Linux host (decision 19)


class LinuxSide(NamedTuple):
    root: str  # the pinned LLVM under WSL; the whole provisioned toolchain on a Linux host
    gcc_bin: str  # where `g++` and `gcc` are
    environment: Mapping[str, str]  # what a stage starts in, before what it adds
    clang_version: str  # of the Linux presets' compiler
    gcc_version: str | None  # the pin of the presets' GCC, None where the distribution's GCC is taken as it is
    clang_targets: tuple[str, ...]  # what a Linux preset's compiler is asked about
    tool_roots: tuple[str, ...]  # where a cached tool may lie
    compiler_roots: tuple[str, ...]  # where the compiler's reported paths may lead
    configuration_roots: tuple[Path, ...]  # where clang may read a configuration file (decision 22)
    window_variables: tuple[str, ...]  # what a window takes from the caller's environment
    path_resolver: str  # what a refusal names, where cached tool paths cannot be resolved

    def tool(self, name: str) -> str:
        return f"{self.root}/bin/{name}"


THROUGH_WSL = LinuxSide(
    root=f"/usr/local/lib/llvm-{LLVM_VERSION}",
    gcc_bin=f"{USR}/bin",
    environment=ENVIRONMENT,
    clang_version=LLVM_VERSION,
    gcc_version=None,
    clang_targets=LINUX_TARGETS,
    tool_roots=(USR,),
    compiler_roots=(USR,),
    configuration_roots=(),
    window_variables=(),
    path_resolver="WSL",
)


def provisioned(root: Path) -> LinuxSide:
    """What `provision` built at `root`: its programs come before the host's, `llvm-symbolizer` among them (SSC.D519)."""
    written = root.as_posix()
    return LinuxSide(
        root=written,
        gcc_bin=f"{written}/bin",
        environment=ENVIRONMENT | {"PATH": f"{written}/bin:{SEARCH_PATH}"},
        clang_version=PROVISIONED_CLANG_VERSION,
        gcc_version=PROVISIONED_GCC_VERSION,
        clang_targets=(conda_triple(X64_TARGET),),
        tool_roots=(USR, written),
        compiler_roots=(written,),
        configuration_roots=(root,),
        window_variables=WINDOW_VARIABLES,
        path_resolver="realpath",
    )
