"""Which lint targets read each file: the x86-64 target every file, the ARM64 one only where a file branches on the
architecture.

Lint decisions 98 to 100.
"""

from __future__ import annotations

import re
from enum import Enum, auto
from functools import cached_property

import hosts
import programs
from lint_source import DIRECTIVE_WITH_CONTINUATIONS, LINE_CONTINUATION, Source
from programs import Refusal
from toolchains import Toolchain

OPERATOR_PREFIXES = ("__has_", "__is_target_")  # __has_builtin and __has_include, __is_target_arch and the others
PREDEFINED_NAME = re.compile(r"^#define (\w+)", re.MULTILINE)
IDENTIFIER = re.compile(r"[A-Za-z_]\w*")
X86_64_ONLY = tuple(target for target in hosts.LINT.targets if target.startswith("x86_64-"))


class Scope(Enum):
    ARCHITECTURE_BRANCHES = auto()  # the ARM64 target reads the files that branch on the architecture
    EVERY_FILE = auto()  # both targets read every file


def predefined_names(toolchain: Toolchain, target: str) -> frozenset[str]:
    """The macros the compiler defines for the target before it reads a file."""
    command = [toolchain.clang, "--no-default-config", f"--target={target}", "-std=c++20", "-x", "c++", "-E", "-dM",
               "-"]
    done = programs.run(command, toolchain.environment, kill_on_close=True)
    programs.require_succeeded(f"clang -dM for {target}", done)
    return frozenset(PREDEFINED_NAME.findall(programs.text_of(done.stdout)))


def architecture_macros(toolchain: Toolchain) -> frozenset[str]:
    """The macros that one target defines and the other does not. A macro both define, whatever its values, is left
    out: the toolset's version (`_MSC_VER`) differs between them, and it is the machine's, not the architecture's."""
    first, second = (predefined_names(toolchain, target) for target in hosts.LINT.targets)
    return first ^ second


def names_architecture(directive: str, macros: frozenset[str]) -> bool:
    return any(name in macros or name.startswith(OPERATOR_PREFIXES) for name in IDENTIFIER.findall(directive))


def branches_on_architecture(source: Source, macros: frozenset[str]) -> bool:
    """Whether a directive of the file, its continuations joined, names an architecture macro or an operator that the
    compiler answers per target."""
    directives = (LINE_CONTINUATION.sub("", found[0]) for found in DIRECTIVE_WITH_CONTINUATIONS.finditer(source.code))
    return any(names_architecture(directive, macros) for directive in directives)


class Targets:
    """The lint targets that read each file, as `scope` says, and how many files each run gave the ARM64 target."""

    def __init__(self, toolchain: Toolchain, scope: Scope) -> None:
        self.toolchain = toolchain
        self.scope = scope
        self.files = 0
        self.arm64_files = 0
        self.refusals: list[str] = []

    @cached_property
    def macros(self) -> frozenset[str] | None:
        """Read at the first file that asks, which is inside the run's turn at clang (decisions 86 to 93): `clang -dM`
        is a clang run, so it too waits for that turn, and a run whose scope never asks runs none. None where it
        refused."""
        try:
            return architecture_macros(self.toolchain)
        except Refusal as refusal:
            self.refusals.append(str(refusal))
            return None

    def branches(self, source: Source) -> bool:
        """A compiler that cannot be read leaves the rule unknown, so each file is taken to branch and read on both."""
        macros = self.macros
        return macros is None or branches_on_architecture(source, macros)

    def of(self, source: Source) -> tuple[str, ...]:
        reads_arm64 = self.scope is Scope.EVERY_FILE or self.branches(source)
        self.files += 1
        self.arm64_files += reads_arm64
        return hosts.LINT.targets if reads_arm64 else X86_64_ONLY

    def summary(self) -> str:
        return f"ARM64 target: read {self.arm64_files} of {self.files} files"
