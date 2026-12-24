"""What an operation says of itself (foundation decision 27)."""

from __future__ import annotations

from collections.abc import Sequence
from enum import Enum


class Verdict(Enum):
    """The value is its exit code."""

    PASS = 0
    FAIL = 1
    INCOMPLETE = 2


def worst(verdicts: Sequence[Verdict]) -> Verdict:
    """FAIL outranks INCOMPLETE, which outranks PASS."""
    return next((each for each in (Verdict.FAIL, Verdict.INCOMPLETE) if each in verdicts), Verdict.PASS)


def verdict_of(exit_code: int) -> Verdict:
    """The verdict a program's exit code is: its own for 0 to 2, and FAIL for any other."""
    return Verdict(exit_code) if exit_code in {each.value for each in Verdict} else Verdict.FAIL
