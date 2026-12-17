"""Each deliberate deviation from a lint rule, kept here so that the source names no tool (foundation decision 51).

An entry names one file, one check and one line. It fails when it matches no line or more than one, and compiler
diagnostics, formatting and suppressions cannot be waived.
"""

from __future__ import annotations

from typing import NamedTuple


class Waiver(NamedTuple):
    path: str  # repository-relative
    check: str  # one exact clang-tidy check or text rule
    line: str  # the offending source line, stripped
    reason: str  # why it stands


WAIVERS: tuple[Waiver, ...] = ()
