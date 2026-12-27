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

STD_ARRAY_ITERATOR_REASON = (
    "A bare `auto const` is the project's form for a found iterator: over a std::array the `auto const*` the check "
    "asks for does not compile with MSVC, whose iterator is a class, and a spelled `std::ranges::iterator_t<...>` "
    "draws modernize-use-auto (SSC.D544)."
)

C_INTERFACE_SIGNATURE_REASON = (
    "The Bevy package's spec fixes this C function's parameters (Bevy package decision 13), and no C record may hold "
    "the pointers a params struct would carry (Bevy package decision 9), so CPS.R23 cannot apply."
)

UNSEEN_ASSERTION_RESULT = "the check does not see through GoogleTest's AssertionResult."

UNFOLLOWED_NAMED_CONDITION = "the check does not follow the named condition."

USE_ATTRIBUTED_ELSEWHERE = "the Linux target attributes that use elsewhere."

WALL_TESTED_REASON = (
    "`if (walls[at])` holds for this element of the const vector `walls`, and nothing between the test and the access "
    "writes it; the check does not follow an element of a vector from one subscript to the next."
)

BEST_MATCHES_EXPECTED_REASON = (
    "`ASSERT_EQ(best.has_value(), row.expected.has_value())` returns from the function unless the two agree, and "
    "`if (best.has_value())` encloses this line, so `row.expected` holds a value; " + UNSEEN_ASSERTION_RESULT
)


def after_assertion(*assertions: str) -> str:
    """The reason for an optional read that follows a fatal GoogleTest assertion of its value (SSC.D540)."""
    named = " and ".join(f"`{assertion}`" for assertion in assertions)
    subject = "it" if len(assertions) == 1 else "each"
    return (f"{named}: {subject} comes before this line on every path and returns from the function when it fails; "
            + UNSEEN_ASSERTION_RESULT)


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
    Waiver("tests/solve_stages_holed_guard_pun_checks.cpp", "misc-include-cleaner",
           "#include <skeleton_solver/graph.h>", PUN_CHECK_INCLUDE_REASON),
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
    Waiver("tests/solve_stages_holed_driver_pun_checks.cpp", "misc-include-cleaner", '#include "solver_state.h"',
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
    Waiver("solver/src/holed_guard.cpp", "readability-use-anyofallof", "for (wall_reading const earlier : readings)",
           PREDICATE_ON_DOUBLE_REASON),
    Waiver("solver/src/holed_guard.cpp", "readability-use-anyofallof", "for (wall_reading const later : readings)",
           PREDICATE_ON_DOUBLE_REASON),
    Waiver("tests/solve_stages_layer_links_pun_checks.cpp", "misc-include-cleaner", '#include "solver_state.h"',
           PUN_CHECK_INCLUDE_REASON),
    Waiver("tests/solve_stages_merges_pun_checks.cpp", "misc-include-cleaner", '#include "solver_state.h"',
           PUN_CHECK_INCLUDE_REASON),
    Waiver("tests/solve_stages_third_fronts_pun_checks.cpp", "misc-include-cleaner", '#include "solver_state.h"',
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
    Waiver("solver/src/third_fronts.cpp", "bugprone-unchecked-optional-access",
           "return is_member_strike && !does_merge_hold_segment_end(*split.struck_segment, merge);",
           "`is_member_strike` holds only for a split-typed event, and make_split_event alone makes that type, from a "
           "segment it holds by value (meets_third_front's precondition in third_fronts.h).", linux_only=True),
    Waiver("solver/src/third_fronts.cpp", "bugprone-unchecked-optional-access",
           "segments.push_back(*split.struck_segment);",
           "Every split here passed meets_third_front, so it is split-typed and holds its segment (meets_third_front's "
           "precondition in third_fronts.h).", linux_only=True),
    Waiver("solver/src/loop_maps.cpp", "bugprone-unchecked-optional-access",
           "return found == backwards.end() ? canonical_vertex_index{0} : **found;",
           "`found` is not the end here, so it is what find_if's predicate accepted, which is an optional with a value.",
           linux_only=True),
    Waiver("demo/document/src/record_words.cpp", "readability-qualified-auto",
           "auto const found = std::ranges::find(winding_policies, word, spell_winding);",
           STD_ARRAY_ITERATOR_REASON, linux_only=True),
    Waiver("tests/headless_demo_tests.cpp", "bugprone-unchecked-optional-access",
           "check_loops_inside(*view, drawn.loops);",
           after_assertion("ASSERT_TRUE(view.has_value())"), linux_only=True),
    Waiver("tests/headless_demo_tests.cpp", "bugprone-unchecked-optional-access",
           "check_stepped_inside(*view, std::get<skeleton_solver::stepped_solve_result>(drawn.outcome));",
           after_assertion("ASSERT_TRUE(view.has_value())"), linux_only=True),
    Waiver("tests/interactive_demo_camera_tests.cpp", "bugprone-unchecked-optional-access",
           "camera const& actual = *made;",
           after_assertion("ASSERT_TRUE(made.has_value())"), linux_only=True),
    Waiver("tests/interactive_demo_camera_tests.cpp", "bugprone-unchecked-optional-access",
           "camera const& zoomed = *turned;",
           after_assertion("ASSERT_TRUE(turned.has_value())"), linux_only=True),
    Waiver("tests/interactive_demo_camera_tests.cpp", "bugprone-unchecked-optional-access",
           "skeleton_solver_demo::map_to_canvas({.size = view.size, .camera = *turned}, *under);",
           after_assertion("ASSERT_TRUE(under.has_value())", "ASSERT_TRUE(turned.has_value())"), linux_only=True),
    Waiver("tests/interactive_demo_camera_tests.cpp", "bugprone-unchecked-optional-access",
           "canvas_point const& returned = *still;",
           after_assertion("ASSERT_TRUE(still.has_value())"), linux_only=True),
    Waiver("tests/interactive_demo_camera_tests.cpp", "bugprone-unchecked-optional-access",
           "check_same_point(*origin, {.x = 40, .y = 840});",
           after_assertion("ASSERT_TRUE(origin.has_value())"), linux_only=True),
    Waiver("tests/interactive_demo_canvas_case_tests.cpp", "bugprone-unchecked-optional-access",
           ".camera = *fitted};",
           after_assertion("ASSERT_TRUE(fitted.has_value())"), linux_only=True),
    Waiver("tests/interactive_demo_click_tests.cpp", "bugprone-unchecked-optional-access",
           "skeleton_solver_demo::insert_vertex const& inserted = *made;",
           after_assertion("ASSERT_TRUE(made.has_value())"), linux_only=True),
    Waiver("tests/interactive_demo_edit_tests.cpp", "bugprone-unchecked-optional-access",
           "EXPECT_TRUE(have_same_input(*changed, *row.expected));",
           "`if (!row.expected)` returns before this line, and `ASSERT_TRUE(changed.has_value())` returns from the "
           "function when it fails; " + UNSEEN_ASSERTION_RESULT, linux_only=True),
    Waiver("tests/interactive_demo_mapping_tests.cpp", "bugprone-unchecked-optional-access",
           "check_same_point(*mapped, {.x = 500, .y = 100});",
           after_assertion("ASSERT_TRUE(mapped.has_value())"), linux_only=True),
    Waiver("tests/interactive_demo_mapping_tests.cpp", "bugprone-unchecked-optional-access",
           "check_same_point(*mapped, {.x = 1, .y = 2});",
           after_assertion("ASSERT_TRUE(mapped.has_value())"), linux_only=True),
    Waiver("tests/interactive_demo_mapping_tests.cpp", "bugprone-unchecked-optional-access",
           "std::optional<vector2> const back = skeleton_solver_demo::map_to_caller(make_dyadic_view(), *mapped);",
           after_assertion("ASSERT_TRUE(mapped.has_value())"), linux_only=True),
    Waiver("tests/interactive_demo_mapping_tests.cpp", "bugprone-unchecked-optional-access",
           "check_same_point(*back, point);",
           after_assertion("ASSERT_TRUE(back.has_value())"), linux_only=True),
    Waiver("tests/interactive_demo_mapping_tests.cpp", "bugprone-unchecked-optional-access",
           "camera const& doubled_camera = *zoomed;",
           after_assertion("ASSERT_TRUE(zoomed.has_value())"), linux_only=True),
    Waiver("tests/interactive_demo_mapping_tests.cpp", "bugprone-unchecked-optional-access",
           "skeleton_solver_demo::map_to_canvas({.size = view.size, .camera = *zoomed}, {.x = 1, .y = 2});",
           after_assertion("ASSERT_TRUE(zoomed.has_value())"), linux_only=True),
    Waiver("tests/interactive_demo_mapping_tests.cpp", "bugprone-unchecked-optional-access",
           "check_same_point(*caller_point_on_canvas, pointer);",
           after_assertion("ASSERT_TRUE(caller_point_on_canvas.has_value())"), linux_only=True),
    Waiver("tests/interactive_demo_mapping_tests.cpp", "bugprone-unchecked-optional-access",
           "camera const& zoomed_camera = *zoomed;",
           after_assertion("ASSERT_TRUE(zoomed.has_value())"), linux_only=True),
    Waiver("tests/interactive_demo_mapping_tests.cpp", "bugprone-unchecked-optional-access",
           "skeleton_solver_demo::map_to_canvas({.size = view.size, .camera = *zoomed}, *under);",
           after_assertion("ASSERT_TRUE(under.has_value())", "ASSERT_TRUE(zoomed.has_value())"), linux_only=True),
    Waiver("tests/interactive_demo_mapping_tests.cpp", "bugprone-unchecked-optional-access",
           "check_same_point(*still, pointer);",
           after_assertion("ASSERT_TRUE(still.has_value())"), linux_only=True),
    Waiver("tests/interactive_demo_mapping_tests.cpp", "bugprone-unchecked-optional-access",
           "camera const& panned_camera = *panned;",
           after_assertion("ASSERT_TRUE(panned.has_value())"), linux_only=True),
    Waiver("tests/interactive_demo_mapping_tests.cpp", "bugprone-unchecked-optional-access",
           "skeleton_solver_demo::map_to_canvas({.size = view.size, .camera = *panned}, point);",
           after_assertion("ASSERT_TRUE(panned.has_value())"), linux_only=True),
    Waiver("tests/interactive_demo_mapping_tests.cpp", "bugprone-unchecked-optional-access",
           "canvas_point const& was = *before;",
           after_assertion("ASSERT_TRUE(before.has_value())"), linux_only=True),
    Waiver("tests/interactive_demo_mapping_tests.cpp", "bugprone-unchecked-optional-access",
           "check_same_point(*after, {.x = was.x + moved.x, .y = was.y + moved.y});",
           after_assertion("ASSERT_TRUE(after.has_value())"), linux_only=True),
    Waiver("tests/interactive_demo_mapping_tests.cpp", "bugprone-unchecked-optional-access",
           "check_same_point(*mapped, {.x = 402, .y = 302});",
           after_assertion("ASSERT_TRUE(mapped.has_value())"), linux_only=True),
    Waiver("tests/interactive_demo_mapping_tests.cpp", "bugprone-unchecked-optional-access",
           "std::optional<vector2> const back = skeleton_solver_demo::map_to_caller(view, *mapped);",
           after_assertion("ASSERT_TRUE(mapped.has_value())"), linux_only=True),
    Waiver("tests/interactive_demo_mapping_tests.cpp", "bugprone-unchecked-optional-access",
           "check_same_point(*back, {.x = 1e13 + 1, .y = 1e13 - 1});",
           after_assertion("ASSERT_TRUE(back.has_value())"), linux_only=True),
    Waiver("tests/interactive_demo_mapping_tests.cpp", "bugprone-unchecked-optional-access",
           "check_same_point(*far_from_the_centre, {.x = 400 + 1e15, .y = 300 - 1e15});",
           after_assertion("ASSERT_TRUE(far_from_the_centre.has_value())"), linux_only=True),
    Waiver("tests/interactive_demo_number_tests.cpp", "bugprone-unchecked-optional-access",
           'EXPECT_TRUE(have_same_number("parsed", "expected", *parsed, row.value));',
           after_assertion("ASSERT_TRUE(parsed.has_value())"), linux_only=True),
    Waiver("tests/interactive_demo_number_tests.cpp", "bugprone-unchecked-optional-access",
           'EXPECT_TRUE(have_same_number("parsed " + text, "value", *parsed, value));',
           after_assertion("ASSERT_TRUE(parsed.has_value())"), linux_only=True),
    Waiver("tests/interactive_demo_placement_tests.cpp", "bugprone-unchecked-optional-access",
           "skeleton_solver_demo::add_hole const& hole = *made;",
           after_assertion("ASSERT_TRUE(made.has_value())"), linux_only=True),
    Waiver("tests/interactive_demo_saving_tests.cpp", "bugprone-unchecked-optional-access",
           "write_out(skeleton_solver_demo::file_path{file.string()}, *text);",
           after_assertion("ASSERT_TRUE(text.has_value())"), linux_only=True),
    Waiver("tests/interactive_demo_saving_tests.cpp", "bugprone-unchecked-optional-access",
           "EXPECT_EQ(read_back(file), *text);",
           after_assertion("ASSERT_TRUE(text.has_value())"), linux_only=True),
    Waiver("tests/interactive_demo_session_opening_tests.cpp", "bugprone-unchecked-optional-access",
           "ASSERT_TRUE(skeleton_solver_demo::did_write_text(skeleton_solver_demo::file_path{path}, *text));",
           after_assertion("ASSERT_TRUE(text.has_value())"), linux_only=True),
    Waiver("tests/interactive_demo_worker_tests.cpp", "bugprone-unchecked-optional-access",
           "expect_identical(arrived->outcome, **plain_solved);",
           "`is_missing` is `!arrived || !*plain_solved`, and `if (is_missing)` returns before this line, so both "
           "optionals hold a value here; " + UNFOLLOWED_NAMED_CONDITION, linux_only=True),
    Waiver("tests/oracle_reader_boundary_value_tests.cpp", "misc-include-cleaner",
           "#include <skeleton_solver/graph.h>",
           "The file reads skeleton_solver::loop's `start` and `count`, which graph.h provides, through member access "
           "on boundary_result::loops; " + USE_ATTRIBUTED_ELSEWHERE, linux_only=True),
    Waiver("tests/oracle_reader_boundary_value_tests.cpp", "misc-include-cleaner",
           "#include <skeleton_solver/loop_map.h>",
           "The file reads skeleton_solver::loop_map's `vertex_to_node`, `edge_to_edge` and `reversed`, which "
           "loop_map.h provides, through member access on boundary_result::loop_maps; " + USE_ATTRIBUTED_ELSEWHERE,
           linux_only=True),
    Waiver("tests/oracle_reader_boundary_value_tests.cpp", "bugprone-unchecked-optional-access",
           "ASSERT_TRUE(std::holds_alternative<skeleton_solver::canonical_polygon>(*record->for_solve));",
           after_assertion("ASSERT_TRUE(record->for_solve.has_value())"), linux_only=True),
    Waiver("tests/oracle_reader_boundary_value_tests.cpp", "bugprone-unchecked-optional-access",
           "check_solved_polygon(std::get<skeleton_solver::canonical_polygon>(*record->for_solve));",
           after_assertion("ASSERT_TRUE(record->for_solve.has_value())"), linux_only=True),
    Waiver("tests/oracle_reader_boundary_value_tests.cpp", "bugprone-unchecked-optional-access",
           "ASSERT_TRUE(std::holds_alternative<skeleton_solver::input_refusal>(*record->for_solve));",
           after_assertion("ASSERT_TRUE(record->for_solve.has_value())"), linux_only=True),
    Waiver("tests/oracle_reader_boundary_value_tests.cpp", "bugprone-unchecked-optional-access",
           "auto const& refusal = std::get<skeleton_solver::input_refusal>(*record->for_solve);",
           after_assertion("ASSERT_TRUE(record->for_solve.has_value())"), linux_only=True),
    Waiver("tests/oracle_reader_boundary_value_tests.cpp", "bugprone-unchecked-optional-access",
           "ASSERT_TRUE(std::holds_alternative<skeleton_solver::input_edge_index>(*refusal.index));",
           after_assertion("ASSERT_TRUE(refusal.index.has_value())"), linux_only=True),
    Waiver("tests/oracle_reader_boundary_value_tests.cpp", "bugprone-unchecked-optional-access",
           "EXPECT_EQ(std::get<skeleton_solver::input_edge_index>(*refusal.index).value, 2);",
           after_assertion("ASSERT_TRUE(refusal.index.has_value())"), linux_only=True),
    Waiver("tests/oracle_reader_value_tests.cpp", "bugprone-unchecked-optional-access",
           "EXPECT_TRUE(std::holds_alternative<skeleton_solver::input_edge_index>(*refusal.index));",
           after_assertion("ASSERT_TRUE(refusal.index.has_value())"), linux_only=True),
    Waiver("tests/oracle_reader_value_tests.cpp", "bugprone-unchecked-optional-access",
           "EXPECT_EQ(std::get<skeleton_solver::input_edge_index>(*refusal.index).value, 1);",
           after_assertion("ASSERT_TRUE(refusal.index.has_value())"), linux_only=True),
    Waiver("tests/planted_rows.cpp", "bugprone-unchecked-optional-access",
           "EXPECT_TRUE(has_fault(find_failure(row.file, *text), row.fault, row.line));",
           after_assertion("ASSERT_TRUE(text.has_value())"), linux_only=True),
    Waiver("tests/solve_comparison_tests.cpp", "misc-include-cleaner",
           '#include "wavefront_link_types.h"',
           "The file writes wavefront_links' `clockwise` and `widdershins`, which wavefront_link_types.h provides, "
           "through member access on solver_state::wavefront; " + USE_ATTRIBUTED_ELSEWHERE, linux_only=True),
    Waiver("tests/solve_exhibit_checks.cpp", "bugprone-unchecked-optional-access",
           "times[at] = skeleton_solver::detail::distance_to_wall_line(solved, *walls[at], solved.nodes[at].position)",
           WALL_TESTED_REASON, linux_only=True),
    Waiver("tests/solve_exhibit_checks.cpp", "bugprone-unchecked-optional-access",
           "/ get_weight(solved, *walls[at]);",
           WALL_TESTED_REASON, linux_only=True),
    Waiver("tests/solve_stages_best_event_rows.cpp", "bugprone-unchecked-optional-access",
           "EXPECT_EQ(best->edges.instigator.value.value, (*row.expected)[0]);",
           BEST_MATCHES_EXPECTED_REASON, linux_only=True),
    Waiver("tests/solve_stages_best_event_rows.cpp", "bugprone-unchecked-optional-access",
           "EXPECT_EQ(best->edges.target.value.value, (*row.expected)[1]);",
           BEST_MATCHES_EXPECTED_REASON, linux_only=True),
    Waiver("tests/solve_stages_ladder_apply_tests.cpp", "bugprone-unchecked-optional-access",
           "EXPECT_EQ(*failed, step_failure_kind::non_finite_node);",
           after_assertion("ASSERT_TRUE(failed.has_value())"), linux_only=True),
    Waiver("tests/solve_stages_split_checks.cpp", "bugprone-unchecked-optional-access",
           "return is_split ? *std::get<std::optional<collision_event>>(actual) : collision_event{};",
           "`is_split` is true only where the variant holds the optional and `has_value()` holds, and the ternary "
           "reads the value only when `is_split` is true; " + UNFOLLOWED_NAMED_CONDITION, linux_only=True),
    Waiver("tools/oracle_reader/src/index_entry.cpp", "readability-qualified-auto",
           "auto const named =",
           STD_ARRAY_ITERATOR_REASON, linux_only=True),
    Waiver("solver/src/flat_rings.cpp", "readability-use-anyofallof",
           "for (front_span const segment : segments)", PREDICATE_ON_DOUBLE_REASON),
    Waiver("solver/src/flat_rings.cpp", "readability-use-anyofallof",
           "for (plan_node const end : std::array<plan_node, 2>{segment.from, segment.to})",
           PREDICATE_ON_DOUBLE_REASON),
    Waiver("solver/src/flat_rings.cpp", "readability-use-anyofallof",
           "for (front_span const tested : segments)", PREDICATE_ON_DOUBLE_REASON),
    Waiver("solver/src/flat_rings.cpp", "readability-use-anyofallof",
           "for (flat_stretch const covered : stretches)", PREDICATE_ON_DOUBLE_REASON),
    Waiver("solver/src/flat_rings.cpp", "readability-use-anyofallof",
           "for (flat_stretch const stretch : stretches)", PREDICATE_ON_DOUBLE_REASON),
    Waiver("solver/src/flat_rings.cpp", "readability-use-anyofallof",
           "for (vector2 const node : nodes)", PREDICATE_ON_DOUBLE_REASON),
    Waiver("solver/src/flat_rings.cpp", "readability-use-anyofallof",
           "for (flat_stretch const measured : stretches)", PREDICATE_ON_DOUBLE_REASON),
    Waiver("tests/solve_stages_ring_children_pun_checks.cpp", "misc-include-cleaner", '#include "collision_event.h"',
           PUN_CHECK_INCLUDE_REASON),
    Waiver("tests/solve_stages_ring_children_pun_checks.cpp", "misc-include-cleaner", '#include "layer_births.h"',
           PUN_CHECK_INCLUDE_REASON),
    Waiver("tests/solve_stages_ring_children_pun_checks.cpp", "misc-include-cleaner", '#include "solver_state.h"',
           PUN_CHECK_INCLUDE_REASON),
    Waiver("tests/solve_stages_ring_children_pun_checks.cpp", "misc-include-cleaner", '#include "step_input.h"',
           PUN_CHECK_INCLUDE_REASON),
    Waiver("tests/solve_stages_flat_rings_pun_checks.cpp", "misc-include-cleaner", '#include "ring_components.h"',
           PUN_CHECK_INCLUDE_REASON),
    Waiver("tests/solve_stages_flat_rings_pun_checks.cpp", "misc-include-cleaner", '#include "solver_state.h"',
           PUN_CHECK_INCLUDE_REASON),
    Waiver("bindings/bevy/shim/skeleton_solver_c.cpp", "readability-function-size",
           "skeleton_solver_outcome* skeleton_solver_solve(skeleton_solver_vector2 const* vertices,",
           C_INTERFACE_SIGNATURE_REASON),
    Waiver("bindings/bevy/shim/skeleton_solver_c.cpp", "readability-function-size",
           "skeleton_solver_outcome* skeleton_solver_solve_stepped(skeleton_solver_vector2 const* vertices,",
           C_INTERFACE_SIGNATURE_REASON),
    Waiver("bindings/bevy/shim/skeleton_solver_c.cpp", "readability-function-size",
           "skeleton_solver_canonical* skeleton_solver_canonicalise(skeleton_solver_vector2 const* vertices,",
           C_INTERFACE_SIGNATURE_REASON),
)
WAIVERS = waivers_on_host(DECLARED, hosts.LINT.applies_linux_only_waivers)
