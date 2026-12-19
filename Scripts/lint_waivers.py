"""Each deliberate deviation from a lint rule, kept here so that the source names no tool (lint decision 51)."""

from __future__ import annotations

from typing import NamedTuple


class Waiver(NamedTuple):
    path: str  # repository-relative
    check: str  # one exact clang-tidy check or text rule
    line: str  # the offending source line, stripped
    reason: str  # why it stands


WAIVERS: tuple[Waiver, ...] = (
    Waiver("tests/test_main.cpp", "skeleton-raw-pointer", "int main(int argc, char** argv)",
           "The language fixes main's signature and GoogleTest's InitGoogleTest takes the char** argument vector, "
           "so no form of CPS.R73 can stand in for it."),
    Waiver("demo/skeleton_svg/main.cpp", "skeleton-raw-pointer", "int main(int argc, char** argv)",
           "The language fixes main's signature, so no form of CPS.R73 can stand in for the argument vector."),
    Waiver("tests/test_registry.cpp", "skeleton-raw-pointer",
           "[kept = std::move(body)]() -> testing::Test* { return std::make_unique<registered_test>(kept).release(); });",
           "GoogleTest's RegisterTest adopts the factory's raw testing::Test*, so no form of CPS.R73 can return it."),
    Waiver("solver/src/event_order.cpp", "readability-use-anyofallof", "for (bisector_distance const& held : first)",
           "Node 7 decision 47 forbids a standard algorithm whose predicate computes on a double, and this scan's "
           "predicate compares a difference of two doubles."),
    Waiver("solver/src/coincident_events.cpp", "readability-use-anyofallof", "for (vector2 const member : members)",
           "Node 7 decision 47 forbids a standard algorithm whose predicate computes on a double, and this scan's "
           "predicate is are_same_point."),
)
