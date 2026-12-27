#include "boundary.h"
#include "finding_lines.h"
#include "solve_stages_builders.h"
#include "solve_stages_checks.h"
#include "solve_stages_driver_states.h"
#include "solve_stages_merge_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "step_driver.h"
#include "step_failure.h"
#include "step_input.h"
#include "test_registry.h"
#include "wavefront_invariants.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/strong_value.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <span>
#include <string>
#include <vector>

// drive_steps: the step boundaries, the acceptance at each and the step limit (node 7 25, 29 to 31).
namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::detail::failure_source;
using skeleton_solver::detail::prepared_boundary;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_failure_kind;
using skeleton_solver::detail::step_input;
using skeleton_solver::detail::step_limit;

using input_numbers = skeleton_solver::strong_value<struct input_numbers_tag, std::vector<std::vector<int>>>;
using source_numbers = skeleton_solver::strong_value<struct source_numbers_tag, std::vector<std::vector<int>>>;
using wall_numbers = skeleton_solver::strong_value<struct wall_numbers_tag, std::vector<int>>;

struct seen_boundary
{
    input_numbers inputs;
    std::vector<step_failure_kind> failures;
    source_numbers sources;
    wall_numbers accepted_walls;
};

struct drive_row
{
    std::string name;
    prepared_boundary prepared;
    std::vector<edge_id> accepted_by_hand;
    std::vector<ring_numbers> relinked_by_hand;
    step_limit limit;
    std::vector<seen_boundary> boundaries;
};

struct driven_solve
{
    std::vector<seen_boundary> boundaries;
    std::vector<step_failure_kind> failures;
    std::vector<std::string> breaches;
};

[[nodiscard]] std::vector<drive_row> make_drive_rows();
[[nodiscard]] driven_solve drive_and_record(solver_state& state, step_limit limit);
[[nodiscard]] std::vector<step_failure_kind> join_failures(std::vector<seen_boundary> const& boundaries);
void expect_boundaries(std::vector<seen_boundary> const& actual, std::vector<seen_boundary> const& expected);
void check_drive_row(drive_row const& row);
void check_drive_without_an_observer();
void check_step_limits();
void check_failures_before_the_last_boundary_are_kept();

void add_driver_solve_rows()
{
    for (drive_row const& row : make_drive_rows())
    {
        add_test("skeleton.solve_stages.driver.drive." + row.name, [row] { check_drive_row(row); });
    }
    add_test("skeleton.solve_stages.driver.drive_without_an_observer", check_drive_without_an_observer);
    add_test("skeleton.solve_stages.driver.step_limit_is_sixteen_a_node_and_sixty_four", check_step_limits);
    add_test("skeleton.solve_stages.driver.failures_before_the_last_boundary_are_kept",
             check_failures_before_the_last_boundary_are_kept);
}

std::vector<drive_row> make_drive_rows()
{
    seen_boundary const four_born{
        .inputs = input_numbers{{{4, 5, 6, 7}}}, .failures = {}, .sources = {}, .accepted_walls = {}};
    // The end walls 0 and 2 close with the collapses, the long walls 1 and 3 only with the pair that follows.
    seen_boundary const ends_collapsed{
        .inputs = input_numbers{{{8, 9}}}, .failures = {}, .sources = {}, .accepted_walls = wall_numbers{{0, 2}}};
    seen_boundary const all_closed{
        .inputs = {}, .failures = {}, .sources = {}, .accepted_walls = wall_numbers{{0, 1, 2, 3}}};
    // The step limit is reached by no input, so its source is empty.
    seen_boundary const cut_after_one{.inputs = {},
                                      .failures = {step_failure_kind::step_limit_reached},
                                      .sources = source_numbers{{std::vector<int>{}}},
                                      .accepted_walls = wall_numbers{{0, 2}}};
    // The hole's bisectors relinked as two rings of two, so that the first step holds a ring under three.
    std::vector<ring_numbers> const hole_of_two_rings = make_hole_of_two_rings();
    seen_boundary const two_rings_born{
        .inputs = input_numbers{{{8, 9, 10, 11, 12, 13, 14, 15}}}, .failures = {}, .sources = {}, .accepted_walls = {}};
    // Refused before it bears anything, the step's source is its input alone.
    source_numbers const two_rings_refused{{{8, 9, 10, 11, 12, 13, 14, 15}}};
    return {{.name = "rectangle_takes_a_layer_and_then_a_pair",
             .prepared = make_rectangle_boundary(),
             .accepted_by_hand = {},
             .relinked_by_hand = {},
             .limit = step_limit{100},
             .boundaries = {four_born, ends_collapsed, all_closed}},
            {.name = "limit_of_one_step_stops_after_it",
             .prepared = make_rectangle_boundary(),
             .accepted_by_hand = {},
             .relinked_by_hand = {},
             .limit = step_limit{1},
             .boundaries = {four_born, cut_after_one}},
            // Four first bisectors and two more: six interior edges after the first step.
            {.name = "limit_of_edges_reached_stops",
             .prepared = make_rectangle_boundary(),
             .accepted_by_hand = {},
             .relinked_by_hand = {},
             .limit = step_limit{6},
             .boundaries = {four_born, cut_after_one}},
            {.name = "limit_above_the_edges_goes_on",
             .prepared = make_rectangle_boundary(),
             .accepted_by_hand = {},
             .relinked_by_hand = {},
             .limit = step_limit{7},
             .boundaries = {four_born, ends_collapsed, all_closed}},
            // The square closes in one layer, whose one child holds no bisector and is dropped.
            {.name = "square_closes_in_one_layer",
             .prepared = make_square_boundary(),
             .accepted_by_hand = {},
             .relinked_by_hand = {},
             .limit = step_limit{100},
             .boundaries = {four_born, all_closed}},
            {.name = "limit_reached_as_the_triangle_closes_is_no_failure",
             .prepared = make_triangle_boundary(),
             .accepted_by_hand = {},
             .relinked_by_hand = {},
             .limit = step_limit{1},
             .boundaries = {{.inputs = input_numbers{{{3, 4, 5}}}, .failures = {}, .sources = {}, .accepted_walls = {}},
                            {.inputs = {}, .failures = {}, .sources = {}, .accepted_walls = wall_numbers{{0, 1, 2}}}}},
            {.name = "ring_under_three_is_refused_after_the_first_boundary",
             .prepared = make_holed_boundary(),
             .accepted_by_hand = {},
             .relinked_by_hand = hole_of_two_rings,
             .limit = step_limit{100},
             .boundaries = {two_rings_born,
                            {.inputs = {},
                             .failures = {step_failure_kind::several_rings},
                             .sources = two_rings_refused,
                             .accepted_walls = {}}}},
            // The bisectors 8 and 9 are all that name wall 0.
            {.name = "wall_closes_at_the_boundary_of_a_failed_step",
             .prepared = make_holed_boundary(),
             .accepted_by_hand = {edge_id{8}, edge_id{9}},
             .relinked_by_hand = hole_of_two_rings,
             .limit = step_limit{100},
             .boundaries = {two_rings_born,
                            {.inputs = {},
                             .failures = {step_failure_kind::several_rings},
                             .sources = two_rings_refused,
                             .accepted_walls = wall_numbers{{0}}}}}};
}

driven_solve drive_and_record(solver_state& state, step_limit limit)
{
    driven_solve driven;
    std::vector<edge_id> refused;
    auto const record = [&driven, &refused](solver_state const& at, std::span<step_input const> inputs,
                                            std::span<step_failure_kind const> step_failures,
                                            std::span<failure_source const> sources) {
        EXPECT_TRUE(at.step_members.empty());
        std::string const boundary = "boundary " + std::to_string(driven.boundaries.size()) + ": ";
        add_refused_edges(step_failures, sources, refused);
        for (std::string const& breach : find_wavefront_breaches(at, inputs, refused))
        {
            driven.breaches.push_back(boundary + breach);
        }
        driven.boundaries.push_back(
            seen_boundary{.inputs = input_numbers{list_step_inputs({inputs.begin(), inputs.end()})},
                          .failures = {step_failures.begin(), step_failures.end()},
                          .sources = source_numbers{list_failure_sources({sources.begin(), sources.end()})},
                          .accepted_walls = wall_numbers{list_accepted_walls(at)}});
    };
    driven.failures = skeleton_solver::detail::drive_steps(state, limit, record);
    return driven;
}

std::vector<step_failure_kind> join_failures(std::vector<seen_boundary> const& boundaries)
{
    std::vector<step_failure_kind> failures;
    for (seen_boundary const& boundary : boundaries)
    {
        failures.insert(failures.end(), boundary.failures.begin(), boundary.failures.end());
    }
    return failures;
}

void expect_boundaries(std::vector<seen_boundary> const& actual, std::vector<seen_boundary> const& expected)
{
    ASSERT_EQ(actual.size(), expected.size());
    for (std::size_t index = 0; index < actual.size(); ++index)
    {
        std::string const at = "boundary " + std::to_string(index);
        EXPECT_EQ(actual[index].inputs.value, expected[index].inputs.value) << at;
        EXPECT_EQ(actual[index].failures, expected[index].failures) << at;
        EXPECT_EQ(actual[index].sources.value, expected[index].sources.value) << at;
        EXPECT_EQ(actual[index].accepted_walls.value, expected[index].accepted_walls.value) << at;
    }
}

void check_drive_row(drive_row const& row)
{
    solver_state state = make_initialised_state(row.prepared);
    for (edge_id const id : row.accepted_by_hand)
    {
        accept_hand_edge(state, id);
    }
    link_rings(state, row.relinked_by_hand);
    driven_solve const driven = drive_and_record(state, row.limit);
    expect_boundaries(driven.boundaries, row.boundaries);
    std::vector<step_failure_kind> const expected_failures = join_failures(row.boundaries);
    EXPECT_EQ(driven.failures, expected_failures);
    // A cut or refused drive leaves its wavefront standing in no input.
    if (expected_failures.empty())
    {
        EXPECT_TRUE(driven.breaches.empty()) << join_findings(driven.breaches);
    }
}

void check_drive_without_an_observer()
{
    solver_state state = make_initialised_state(make_rectangle_boundary());
    std::vector<step_failure_kind> const failures = skeleton_solver::detail::drive_steps(state, step_limit{100}, {});
    EXPECT_TRUE(failures.empty());
    EXPECT_EQ(list_accepted_walls(state), (std::vector<int>{0, 1, 2, 3}));
    std::vector<std::string> const found = find_wavefront_breaches(state, {}, {});
    EXPECT_TRUE(found.empty()) << join_findings(found);
}

void check_step_limits()
{
    solver_state const square = make_initialised_state(make_square_boundary());
    solver_state const holed = make_initialised_state(make_holed_boundary());
    EXPECT_EQ(skeleton_solver::detail::make_step_limit(square.graph).value, 128);
    EXPECT_EQ(skeleton_solver::detail::make_step_limit(holed.graph).value, 192);
}

// The first step fails one child and keeps another, whose step is the last: each boundary reports its own step's
// failures, and the drive every step's.
void check_failures_before_the_last_boundary_are_kept()
{
    solver_state state = make_lone_child_state();
    driven_solve const driven = drive_and_record(state, step_limit{100});
    ASSERT_EQ(driven.boundaries.size(), 3U);
    EXPECT_EQ(driven.boundaries[1].inputs.value, (std::vector<std::vector<int>>{{5, 6, 9}}));
    EXPECT_EQ(driven.boundaries[1].failures, (std::vector<step_failure_kind>{step_failure_kind::one_bisector_child}));
    EXPECT_EQ(driven.boundaries[1].sources.value, (std::vector<std::vector<int>>{{4, 5, 6, 7, 8, 9}}));
    EXPECT_EQ(std::ranges::count(driven.failures, step_failure_kind::one_bisector_child), 1);
    EXPECT_EQ(driven.failures, join_failures(driven.boundaries));
}
}
