"""Each deliberate deviation from a lint rule, kept here so that the source names no tool (lint decision 51)."""

from __future__ import annotations

from collections.abc import Iterable
from typing import NamedTuple

import hosts


class Waiver(NamedTuple):
    path: str  # repository-relative
    check: str  # one exact clang-tidy check or text rule
    line: str  # the offending source line, stripped
    reason: str  # why it stands
    linux_only: bool = False  # of what only a Linux lint target raises, so Windows neither applies it nor calls it stale


PUN_CHECK_INCLUDE_REASON = (
    "A pun-check file names a function through decltype, and the check needs each of its parameter types complete, "
    "which the function's header only forward-declares; this include supplies the type and no name in the file uses it."
)

PREDICATE_ON_DOUBLE_REASON = (
    "Node 7 decision 47 forbids a standard algorithm whose predicate computes on a double, and this scan's predicate "
    "does."
)

MAIN_REASON = "The language fixes main's signature, so no form of CPS.R73 can stand in for the argument vector."

DELETER_REASON = (
    "A unique_ptr calls its deleter's call operator with its own raw pointer, so that operator's parameter must be the "
    "pointer type and no form of CPS.R73 can stand in for it."
)

def waivers_on_host(waivers: Iterable[Waiver], applies_linux_only: bool) -> tuple[Waiver, ...]:
    """The waivers a host applies (SSC.D526)."""
    return tuple(waiver for waiver in waivers if applies_linux_only or not waiver.linux_only)


DECLARED: tuple[Waiver, ...] = (
    Waiver("tests/test_main.cpp", "skeleton-raw-pointer", "int main(int argc, char** argv)",
           "The language fixes main's signature and GoogleTest's InitGoogleTest takes the char** argument vector, "
           "so no form of CPS.R73 can stand in for it."),
    Waiver("demo/skeleton_svg/main.cpp", "skeleton-raw-pointer", "int main(int argc, char** argv)", MAIN_REASON),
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
    Waiver("tests/solve_stages_layer_pun_checks.cpp", "misc-include-cleaner", '#include "solver_state.h"',
           PUN_CHECK_INCLUDE_REASON),
    Waiver("tests/solve_stages_terminal_pun_checks.cpp", "misc-include-cleaner", '#include "solver_state.h"',
           PUN_CHECK_INCLUDE_REASON),
    Waiver("tests/solve_stages_event_order_pun_checks.cpp", "misc-include-cleaner", '#include "solver_state.h"',
           PUN_CHECK_INCLUDE_REASON),
    Waiver("tests/solve_stages_coincidence_pun_checks.cpp", "misc-include-cleaner", '#include "collision_event.h"',
           PUN_CHECK_INCLUDE_REASON),
    Waiver("tests/solve_stages_driver_pun_checks.cpp", "misc-include-cleaner", '#include "solver_state.h"',
           PUN_CHECK_INCLUDE_REASON),
    Waiver("tests/solve_stages_driver_pun_checks.cpp", "misc-include-cleaner", '#include "step_input.h"',
           PUN_CHECK_INCLUDE_REASON),
    Waiver("tests/geometry_direction_angle_pun_checks.cpp", "misc-include-cleaner",
           "#include <skeleton_solver/vector2.h>", PUN_CHECK_INCLUDE_REASON),
    Waiver("tests/solve_stages_pricing_pun_checks.cpp", "misc-include-cleaner", '#include "collision_event.h"',
           PUN_CHECK_INCLUDE_REASON),
    Waiver("tests/solve_stages_pricing_pun_checks.cpp", "misc-include-cleaner", '#include "solver_state.h"',
           PUN_CHECK_INCLUDE_REASON),
    Waiver("demo/viewer/main.cpp", "skeleton-raw-pointer", "int main(int argc, char** argv)",
           MAIN_REASON),
    Waiver("tests/viewer_check/main.cpp", "skeleton-raw-pointer", "int main(int argc, char** argv)",
           MAIN_REASON),
    Waiver("demo/viewer/sdl_host.h", "skeleton-raw-pointer", "void operator()(SDL_Window* window) const;",
           DELETER_REASON),
    Waiver("demo/viewer/sdl_host.cpp", "skeleton-raw-pointer", "void window_shutdown::operator()(SDL_Window* window) const",
           DELETER_REASON),
    Waiver("demo/viewer/sdl_host.h", "skeleton-raw-pointer", "void operator()(SDL_Renderer* renderer) const;",
           DELETER_REASON),
    Waiver("demo/viewer/sdl_host.cpp", "skeleton-raw-pointer", "void renderer_shutdown::operator()(SDL_Renderer* renderer) const",
           DELETER_REASON),
    Waiver("demo/viewer/sdl_host.h", "skeleton-raw-pointer", "void operator()(ImGuiContext* context) const;",
           DELETER_REASON),
    Waiver("demo/viewer/sdl_host.cpp", "skeleton-raw-pointer", "void imgui_shutdown::operator()(ImGuiContext* context) const",
           DELETER_REASON),
    Waiver("tests/viewer_check/frame_reading.cpp", "skeleton-raw-pointer", "void operator()(SDL_Surface* surface) const;",
           DELETER_REASON),
    Waiver("tests/viewer_check/frame_reading.cpp", "skeleton-raw-pointer", "void surface_shutdown::operator()(SDL_Surface* surface) const",
           DELETER_REASON),
    Waiver("tests/solve_stages_layer_events_pun_checks.cpp", "misc-include-cleaner", '#include "collision_event.h"',
           PUN_CHECK_INCLUDE_REASON),
    Waiver("tests/solve_stages_layer_events_pun_checks.cpp", "misc-include-cleaner", '#include "layer_links.h"',
           PUN_CHECK_INCLUDE_REASON),
    Waiver("tests/solve_stages_layer_events_pun_checks.cpp", "misc-include-cleaner", '#include "solver_state.h"',
           PUN_CHECK_INCLUDE_REASON),
    Waiver("tests/solve_stages_births_pun_checks.cpp", "misc-include-cleaner", '#include "layer_links.h"',
           PUN_CHECK_INCLUDE_REASON),
    Waiver("tests/solve_stages_births_pun_checks.cpp", "misc-include-cleaner", '#include "solver_state.h"',
           PUN_CHECK_INCLUDE_REASON),
    Waiver("tests/interactive_demo_inspection_pun_checks.cpp", "misc-include-cleaner",
           "#include <skeleton_solver_demo/session.h>", PUN_CHECK_INCLUDE_REASON),
    Waiver("solver/src/event_precedence.cpp","readability-use-anyofallof",
           "for (bisector_distance const& held : first)", PREDICATE_ON_DOUBLE_REASON),
    Waiver("solver/src/coincident_events.cpp", "readability-use-anyofallof", "for (vector2 const member : members)",
           PREDICATE_ON_DOUBLE_REASON),
    Waiver("tests/solve_stages_layer_links_pun_checks.cpp", "misc-include-cleaner", '#include "solver_state.h"',
           PUN_CHECK_INCLUDE_REASON),
    Waiver("tests/solve_stages_merges_pun_checks.cpp", "misc-include-cleaner", '#include "solver_state.h"',
           PUN_CHECK_INCLUDE_REASON),
    Waiver("tests/solve_stages_pipeline_pun_checks.cpp", "misc-include-cleaner",
           "#include <skeleton_solver/graph.h>", PUN_CHECK_INCLUDE_REASON),
    Waiver("tests/solve_stages_pipeline_pun_checks.cpp", "misc-include-cleaner",
           "#include <skeleton_solver/solve_options.h>", PUN_CHECK_INCLUDE_REASON),
    Waiver("solver/src/causality_readers.cpp", "bugprone-unchecked-optional-access",
           "return edge_travel{.source = found.source, .target = *found.target, .basis = found.basis};",
           "`has_target` returned early unless this same edge of the const graph has a target; the check does not follow "
           "the two calls of get_edge to one edge.", linux_only=True),
    Waiver("solver/src/collision_handling.cpp", "bugprone-unchecked-optional-access",
           "return bear_strike(state, layer, site, *event.struck_segment);",
           "is_split_event tests the type, and make_split_event alone makes that type, from a segment it holds by value; "
           "make_pair_event's types and the out-of-bounds rewrite are others (collision_handling.h's precondition).",
           linux_only=True),
    Waiver("solver/src/loop_maps.cpp", "bugprone-unchecked-optional-access",
           "return found == backwards.end() ? canonical_vertex_index{0} : **found;",
           "`found` is not the end here, so it is what find_if's predicate accepted, which is an optional with a value.",
           linux_only=True),
)
WAIVERS = waivers_on_host(DECLARED, hosts.LINT.applies_linux_only_waivers)
