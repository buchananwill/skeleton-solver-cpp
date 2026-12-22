"""Each deliberate deviation from a lint rule, kept here so that the source names no tool (lint decision 51)."""

from __future__ import annotations

from typing import NamedTuple


class Waiver(NamedTuple):
    path: str  # repository-relative
    check: str  # one exact clang-tidy check or text rule
    line: str  # the offending source line, stripped
    reason: str  # why it stands


PUN_CHECK_INCLUDE_REASON = (
    "A pun-check file names a function through decltype, and the check needs each of its parameter types complete, "
    "which the function's header only forward-declares; this include supplies the type and no name in the file uses it."
)

PREDICATE_ON_DOUBLE_REASON = (
    "Node 7 decision 47 forbids a standard algorithm whose predicate computes on a double, and this scan's predicate "
    "does."
)

WAIVERS: tuple[Waiver, ...] = (
    Waiver("tests/test_main.cpp", "skeleton-raw-pointer", "int main(int argc, char** argv)",
           "The language fixes main's signature and GoogleTest's InitGoogleTest takes the char** argument vector, "
           "so no form of CPS.R73 can stand in for it."),
    Waiver("demo/skeleton_svg/main.cpp", "skeleton-raw-pointer", "int main(int argc, char** argv)",
           "The language fixes main's signature, so no form of CPS.R73 can stand in for the argument vector."),
    Waiver("tests/test_registry.cpp", "skeleton-raw-pointer",
           "[kept = std::move(body)]() -> testing::Test* { return std::make_unique<registered_test>(kept).release(); });",
           "GoogleTest's RegisterTest adopts the factory's raw testing::Test*, so no form of CPS.R73 can return it."),
    Waiver("tests/solve_stages_arrivals_pun_checks.cpp", "misc-include-cleaner", "#include <skeleton_solver/graph.h>",
           PUN_CHECK_INCLUDE_REASON),
    Waiver("tests/solve_stages_links_pun_checks.cpp", "misc-include-cleaner", '#include "collision_event.h"',
           PUN_CHECK_INCLUDE_REASON),
    Waiver("tests/solve_stages_links_pun_checks.cpp", "misc-include-cleaner", '#include "solver_state.h"',
           PUN_CHECK_INCLUDE_REASON),
    Waiver("tests/solve_stages_splits_pun_checks.cpp", "misc-include-cleaner", '#include "arrival.h"',
           PUN_CHECK_INCLUDE_REASON),
    Waiver("tests/solve_stages_splits_pun_checks.cpp", "misc-include-cleaner", '#include "collision_event.h"',
           PUN_CHECK_INCLUDE_REASON),
    Waiver("tests/solve_stages_splits_pun_checks.cpp", "misc-include-cleaner", '#include "solver_state.h"',
           PUN_CHECK_INCLUDE_REASON),
    Waiver("tests/solve_stages_splits_pun_checks.cpp", "misc-include-cleaner", "#include <skeleton_solver/graph.h>",
           PUN_CHECK_INCLUDE_REASON),
    Waiver("tests/solve_stages_bisectors_pun_checks.cpp", "misc-include-cleaner", '#include "solver_state.h"',
           PUN_CHECK_INCLUDE_REASON),
    Waiver("tests/solve_stages_ladder_pun_checks.cpp", "misc-include-cleaner", '#include "solver_state.h"',
           PUN_CHECK_INCLUDE_REASON),
    Waiver("tests/solve_stages_ladder_pun_checks.cpp", "misc-include-cleaner", "#include <skeleton_solver/graph.h>",
           PUN_CHECK_INCLUDE_REASON),
    Waiver("tests/solve_stages_event_order_pun_checks.cpp", "misc-include-cleaner", '#include "solver_state.h"',
           PUN_CHECK_INCLUDE_REASON),
    Waiver("tests/solve_stages_coincidence_pun_checks.cpp", "misc-include-cleaner", '#include "collision_event.h"',
           PUN_CHECK_INCLUDE_REASON),
    Waiver("tests/geometry_direction_angle_pun_checks.cpp", "misc-include-cleaner",
           "#include <skeleton_solver/vector2.h>", PUN_CHECK_INCLUDE_REASON),
    Waiver("tests/solve_stages_pricing_pun_checks.cpp", "misc-include-cleaner", '#include "collision_event.h"',
           PUN_CHECK_INCLUDE_REASON),
    Waiver("tests/solve_stages_pricing_pun_checks.cpp", "misc-include-cleaner", '#include "solver_state.h"',
           PUN_CHECK_INCLUDE_REASON),
    Waiver("tests/solve_stages_layer_events_pun_checks.cpp", "misc-include-cleaner", '#include "collision_event.h"',
           PUN_CHECK_INCLUDE_REASON),
    Waiver("tests/solve_stages_layer_events_pun_checks.cpp", "misc-include-cleaner", '#include "layer_links.h"',
           PUN_CHECK_INCLUDE_REASON),
    Waiver("tests/solve_stages_layer_events_pun_checks.cpp", "misc-include-cleaner", '#include "solver_state.h"',
           PUN_CHECK_INCLUDE_REASON),
    Waiver("solver/src/event_precedence.cpp","readability-use-anyofallof",
           "for (bisector_distance const& held : first)", PREDICATE_ON_DOUBLE_REASON),
    Waiver("solver/src/coincident_events.cpp", "readability-use-anyofallof", "for (vector2 const member : members)",
           PREDICATE_ON_DOUBLE_REASON),
    Waiver("tests/solve_stages_layer_links_pun_checks.cpp", "misc-include-cleaner", '#include "solver_state.h"',
           PUN_CHECK_INCLUDE_REASON),
)
