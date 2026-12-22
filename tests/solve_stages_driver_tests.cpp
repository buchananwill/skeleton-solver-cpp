#include "boundary.h"
#include "solve_stages_checks.h"
#include "solve_stages_driver_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "step_driver.h"
#include "step_failure.h"
#include "step_input.h"
#include "test_registry.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <span>
#include <string>
#include <vector>

// drive_steps: the step boundaries, the acceptance at each and the step limit (node 7 25, 29 to 31).
namespace skeleton_solver_tests::detail
{
using skeleton_solver::detail::prepared_boundary;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_failure_kind;
using skeleton_solver::detail::step_input;
using skeleton_solver::detail::step_limit;

// What the observer sees at one step boundary.
struct seen_boundary
{
    std::vector<std::vector<int>> inputs;
    std::vector<step_failure_kind> failures;
    std::vector<int> accepted_walls;
    bool holds_no_step_members{};
};

struct drive_row
{
    std::string name;
    prepared_boundary prepared;
    step_limit limit;
    std::vector<seen_boundary> boundaries;
    std::vector<step_failure_kind> failures;
};

[[nodiscard]] std::vector<drive_row> make_drive_rows();
[[nodiscard]] std::vector<seen_boundary> drive_and_record(solver_state& state, step_limit limit,
                                                          std::vector<step_failure_kind>& failures);
void expect_boundaries(std::vector<seen_boundary> const& actual, std::vector<seen_boundary> const& expected);
void check_drive_row(drive_row const& row);
void check_drive_without_an_observer();
void check_step_limits();

void add_driver_solve_rows()
{
    for (drive_row const& row : make_drive_rows())
    {
        add_test("skeleton.solve_stages.driver.drive." + row.name, [row] { check_drive_row(row); });
    }
    add_test("skeleton.solve_stages.driver.drive_without_an_observer", check_drive_without_an_observer);
    add_test("skeleton.solve_stages.driver.step_limit_is_sixteen_a_node_and_sixty_four", check_step_limits);
}

std::vector<drive_row> make_drive_rows()
{
    seen_boundary const rectangle_first{
        .inputs = {{4, 5, 6, 7}}, .failures = {}, .accepted_walls = {}, .holds_no_step_members = true};
    // The end walls 0 and 2 close with the collapses, the long walls 1 and 3 only with the pair that follows.
    seen_boundary const rectangle_second{
        .inputs = {{8, 9}}, .failures = {}, .accepted_walls = {0, 2}, .holds_no_step_members = true};
    seen_boundary const rectangle_last{
        .inputs = {}, .failures = {}, .accepted_walls = {0, 1, 2, 3}, .holds_no_step_members = true};
    seen_boundary const rectangle_cut{.inputs = {},
                                      .failures = {step_failure_kind::step_limit_reached},
                                      .accepted_walls = {0, 2},
                                      .holds_no_step_members = true};
    std::vector<step_failure_kind> const cut{step_failure_kind::step_limit_reached};
    return {
        {.name = "rectangle_takes_a_layer_and_then_a_pair",
         .prepared = make_rectangle_boundary(),
         .limit = step_limit{100},
         .boundaries = {rectangle_first, rectangle_second, rectangle_last},
         .failures = {}},
        {.name = "limit_of_one_step_stops_after_it",
         .prepared = make_rectangle_boundary(),
         .limit = step_limit{1},
         .boundaries = {rectangle_first, rectangle_cut},
         .failures = cut},
        // Four first bisectors and two more: six interior edges after the first step.
        {.name = "limit_of_edges_reached_stops",
         .prepared = make_rectangle_boundary(),
         .limit = step_limit{6},
         .boundaries = {rectangle_first, rectangle_cut},
         .failures = cut},
        {.name = "limit_above_the_edges_goes_on",
         .prepared = make_rectangle_boundary(),
         .limit = step_limit{7},
         .boundaries = {rectangle_first, rectangle_second, rectangle_last},
         .failures = {}},
        // The square closes in one layer, whose one child holds no bisector and is dropped.
        {.name = "square_closes_in_one_layer",
         .prepared = make_square_boundary(),
         .limit = step_limit{100},
         .boundaries = {rectangle_first,
                        {.inputs = {}, .failures = {}, .accepted_walls = {0, 1, 2, 3}, .holds_no_step_members = true}},
         .failures = {}},
        // A limit reached where no input remains is no failure.
        {.name = "limit_reached_as_the_triangle_closes_is_no_failure",
         .prepared = make_triangle_boundary(),
         .limit = step_limit{1},
         .boundaries = {{.inputs = {{3, 4, 5}}, .failures = {}, .accepted_walls = {}, .holds_no_step_members = true},
                        {.inputs = {}, .failures = {}, .accepted_walls = {0, 1, 2}, .holds_no_step_members = true}},
         .failures = {}},
        {.name = "two_rings_are_refused_after_the_first_boundary",
         .prepared = make_holed_boundary(),
         .limit = step_limit{100},
         .boundaries = {{.inputs = {{8, 9, 10, 11, 12, 13, 14, 15}},
                         .failures = {},
                         .accepted_walls = {},
                         .holds_no_step_members = true},
                        {.inputs = {},
                         .failures = {step_failure_kind::several_rings},
                         .accepted_walls = {},
                         .holds_no_step_members = true}},
         .failures = {step_failure_kind::several_rings}}};
}

std::vector<seen_boundary> drive_and_record(solver_state& state, step_limit limit,
                                            std::vector<step_failure_kind>& failures)
{
    std::vector<seen_boundary> seen;
    auto const record = [&seen](solver_state const& at, std::span<step_input const> inputs,
                                std::span<step_failure_kind const> step_failures) {
        seen.push_back(seen_boundary{.inputs = list_step_inputs({inputs.begin(), inputs.end()}),
                                     .failures = {step_failures.begin(), step_failures.end()},
                                     .accepted_walls = list_accepted_walls(at),
                                     .holds_no_step_members = at.step_members.empty()});
    };
    failures = skeleton_solver::detail::drive_steps(state, limit, record);
    return seen;
}

void expect_boundaries(std::vector<seen_boundary> const& actual, std::vector<seen_boundary> const& expected)
{
    ASSERT_EQ(actual.size(), expected.size());
    for (std::size_t index = 0; index < actual.size(); ++index)
    {
        std::string const at = "boundary " + std::to_string(index);
        EXPECT_EQ(actual[index].inputs, expected[index].inputs) << at;
        EXPECT_EQ(actual[index].failures, expected[index].failures) << at;
        EXPECT_EQ(actual[index].accepted_walls, expected[index].accepted_walls) << at;
        EXPECT_EQ(actual[index].holds_no_step_members, expected[index].holds_no_step_members) << at;
    }
}

void check_drive_row(drive_row const& row)
{
    solver_state state = make_initialised_state(row.prepared);
    std::vector<step_failure_kind> failures;
    std::vector<seen_boundary> const seen = drive_and_record(state, row.limit, failures);
    expect_boundaries(seen, row.boundaries);
    EXPECT_EQ(failures, row.failures);
}

void check_drive_without_an_observer()
{
    solver_state state = make_initialised_state(make_rectangle_boundary());
    std::vector<step_failure_kind> const failures = skeleton_solver::detail::drive_steps(state, step_limit{100}, {});
    EXPECT_TRUE(failures.empty());
    EXPECT_EQ(list_accepted_walls(state), (std::vector<int>{0, 1, 2, 3}));
}

void check_step_limits()
{
    solver_state const square = make_initialised_state(make_square_boundary());
    solver_state const holed = make_initialised_state(make_holed_boundary());
    EXPECT_EQ(skeleton_solver::detail::make_step_limit(square.graph).value, 128);
    EXPECT_EQ(skeleton_solver::detail::make_step_limit(holed.graph).value, 192);
}
}
