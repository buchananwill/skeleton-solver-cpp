"""Which lint targets read a file (SSC.D360, SSC.D359 as amended).

The x86-64 target reads every file. The ARM64 target reads only a file whose preprocessor directives branch on the
architecture, because only such a file can come out of the preprocessor differently there. `Scope.EVERY_FILE` has both
targets read every file, which is what a merge to main wants.

The rule is computed, never listed. An architecture macro is a name the compiler defines for one target and not the
other, read from `clang -dM` for each of them, and a file branches on the architecture when one of its directive lines
names one, or names a `__has_` operator, which the compiler also answers per target. The rule reads only the file's own
directives: a file that merely includes an architecture-branching header is read on x86-64 alone, as is a file whose
directives test a macro that an included header defines from the architecture. Clang-tidy attributes nothing in a
header to its includer (`HeaderFilterRegex`), and each header is linted as a file of its own.
"""

from __future__ import annotations

import re
from collections.abc import Callable
from enum import Enum
from functools import cache, partial

import programs
from lint_source import Source
from lint_tidy import logical_lines
from toolchains import TARGETS, Toolchain

OPERATOR_PREFIX = "__has_"  # __has_builtin, __has_feature, __has_include and the others
PREDEFINITION = re.compile(r"^#define (\w+) ?(.*)$", re.MULTILINE)
IDENTIFIER = re.compile(r"[A-Za-z_]\w*")
DIRECTIVE = re.compile(r"\s*#")

TargetsOf = Callable[[Source], tuple[str, ...]]


class Scope(Enum):
    ARCHITECTURE_BRANCHES = "the ARM64 target reads only the files that branch on the architecture"
    EVERY_FILE = "both targets read every file"


def predefined_macros(toolchain: Toolchain, target: str) -> dict[str, str]:
    command = [toolchain.clang, "--no-default-config", f"--target={target}", "-std=c++20", "-x", "c++", "-E", "-dM",
               "-"]
    done = programs.run_or_refuse(f"clang -dM for {target}", command, toolchain.environment)
    return dict(PREDEFINITION.findall(programs.text_of(done.stdout)))


def architecture_macros(toolchain: Toolchain) -> frozenset[str]:
    """The macros that one target defines and the other does not. A macro both define with other values is left out: the
    toolset's version (`_MSC_VER`) is among them, and it is the machine's, not the architecture's."""
    first, second = (frozenset(predefined_macros(toolchain, target)) for target in TARGETS)
    return first ^ second


def branches_on_architecture(source: Source, macros: frozenset[str]) -> bool:
    """Whether a directive line of the file names an architecture macro or a `__has_` operator."""
    return any(DIRECTIVE.match(line) and any(name in macros or name.startswith(OPERATOR_PREFIX)
                                             for name in IDENTIFIER.findall(line))
               for _, _, line in logical_lines(source.code))


def every_target(_source: Source) -> tuple[str, ...]:
    return TARGETS


def branching_targets(macros: Callable[[], frozenset[str]], source: Source) -> tuple[str, ...]:
    """The x86-64 target, and the ARM64 one too where the file branches on the architecture."""
    return TARGETS if branches_on_architecture(source, macros()) else TARGETS[:1]


def targets_of(toolchain: Toolchain, scope: Scope) -> TargetsOf:
    """The targets that read a file, as `scope` says. The macros are read from the compiler once, at the first file."""
    if scope is Scope.EVERY_FILE:
        return every_target
    return partial(branching_targets, cache(partial(architecture_macros, toolchain)))
