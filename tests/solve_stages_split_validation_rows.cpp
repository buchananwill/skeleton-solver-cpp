#include "arrival.h"
#include "edge_queries.h"
#include "geometry_roles.h"
#include "solve_stages_arrival_values.h"
#include "solve_stages_checks.h"
#include "solve_stages_link_states.h"
#include "solve_stages_rows.h"
#include "solve_stages_split_checks.h"
#include "solve_stages_split_states.h"
#include "solver_state.h"
#include "split_validation.h"
#include "step_failure.h"
#include "test_registry.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::exterior_id;
using skeleton_solver::node_id;
using skeleton_solver::detail::arrival;
using skeleton_solver::detail::instigator_id;
using skeleton_solver::detail::perpendicular_distance;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_failure_kind;
using skeleton_solver::detail::wall_basis;

enum class birth_expectation { born, unborn };
enum class end_acceptance { live, accepted };

struct birth_row
{
    std::string name;
    double distance;
    birth_expectation expected{};
};

// The end born after the strike: the wall whose weight is 2, the bisector and where it starts.
struct unborn_row
{
    std::string name;
    exterior_id weighted_wall;
    edge_id end;
    skeleton_solver::vector2 source;
};

struct diverging_row
{
    std::string name;
    edge_id end;
    node_id source;
};

struct broken_row
{
    std::string name;
    clockwise_number clockwise_of_from_end;
    end_acceptance to_end{};
};

void check_vertex_reads_the_bisector_first();
void check_vertex_of_a_parallel_wall_stays_at_source();
void check_segment_is_found();
void check_segments_ascend_outside_a_step();
void check_step_members_keep_only_their_segments();
void check_birth(birth_row const& row);
void check_diverging_end(diverging_row const& row);
void check_weighted_end_unborn(unborn_row const& row);
void check_weighted_end_reaches_instigator();
void check_end_reached_exactly_refuses();
void check_end_inside_the_wall_validates();
void check_broken_link(broken_row const& row);
void check_broken_link_outside_the_step_fails();

[[nodiscard]] segment_result find_segments(solver_state const& state, arrival at);
[[nodiscard]] segment_result find_l_segments(solver_state const& state);

void add_split_validation_rows()
{
    add_test("skeleton.solve_stages.splits.vertex_at_offset.reads_the_bisector_first",
             check_vertex_reads_the_bisector_first);
    add_test("skeleton.solve_stages.splits.vertex_at_offset.parallel_wall_stays_at_source",
             check_vertex_of_a_parallel_wall_stays_at_source);
    add_test("skeleton.solve_stages.splits.validating.finds_the_segment", check_segment_is_found);
    add_test("skeleton.solve_stages.splits.validating.segments_ascend_outside_a_step",
             check_segments_ascend_outside_a_step);
    add_test("skeleton.solve_stages.splits.validating.step_members_keep_only_their_segments",
             check_step_members_keep_only_their_segments);
    std::vector<birth_row> const birth_rows{
        {.name = "at_the_birth_is_born", .distance = 0, .expected = birth_expectation::born},
        {.name = "inside_the_window_is_born", .distance = -5e-9, .expected = birth_expectation::born},
        {.name = "at_the_window_is_unborn", .distance = -1e-8, .expected = birth_expectation::unborn},
        {.name = "before_the_birth_is_unborn", .distance = -1, .expected = birth_expectation::unborn}};
    for (birth_row const& row : birth_rows)
    {
        add_test("skeleton.solve_stages.splits.validating.birth." + row.name, [row] { check_birth(row); });
    }
    std::vector<unborn_row> const unborn_rows{
        {.name = "from_end", .weighted_wall = exterior_id{1}, .end = strike_from_end, .source = point(0, 0.5)},
        {.name = "to_end", .weighted_wall = exterior_id{2}, .end = strike_to_end, .source = point(6, 2)}};
    for (unborn_row const& row : unborn_rows)
    {
        add_test("skeleton.solve_stages.splits.validating.weighted_" + row.name + "_unborn",
                 [row] { check_weighted_end_unborn(row); });
    }
    add_test("skeleton.solve_stages.splits.validating.weighted_end_reaches_instigator",
             check_weighted_end_reaches_instigator);
    std::vector<diverging_row> const diverging_rows{{.name = "to_end", .end = strike_to_end, .source = node_id{1}},
                                                    {.name = "from_end", .end = strike_from_end, .source = node_id{2}}};
    for (auto const& row : diverging_rows)
    {
        add_test("skeleton.solve_stages.splits.validating." + row.name + "_diverging_refuses",
                 [row] { check_diverging_end(row); });
    }
    add_test("skeleton.solve_stages.splits.validating.end_reached_exactly_refuses", check_end_reached_exactly_refuses);
    add_test("skeleton.solve_stages.splits.validating.end_inside_the_wall_validates",
             check_end_inside_the_wall_validates);
    std::vector<broken_row> const broken_rows{
        {.name = "absent_link", .clockwise_of_from_end = clockwise_number{-1}, .to_end = end_acceptance::live},
        {.name = "birth_token", .clockwise_of_from_end = clockwise_number{-2}, .to_end = end_acceptance::live},
        {.name = "exterior_wall", .clockwise_of_from_end = clockwise_number{2}, .to_end = end_acceptance::live},
        {.name = "past_last_bisector", .clockwise_of_from_end = clockwise_number{7}, .to_end = end_acceptance::live},
        {.name = "accepted_bisector",
         .clockwise_of_from_end = clockwise_number{strike_to_end.value},
         .to_end = end_acceptance::accepted}};
    for (broken_row const& row : broken_rows)
    {
        add_test("skeleton.solve_stages.splits.validating.broken." + row.name, [row] { check_broken_link(row); });
    }
    add_test("skeleton.solve_stages.splits.validating.broken.outside_the_step_fails",
             check_broken_link_outside_the_step_fails);
}

segment_result find_segments(solver_state const& state, arrival at)
{
    return skeleton_solver::detail::find_validating_segments(state, instigator_id{strike_instigator}, strike_wall, at);
}

segment_result find_l_segments(solver_state const& state)
{
    return skeleton_solver::detail::find_validating_segments(state, instigator_id{edge_id{9}}, exterior_id{5},
                                                             make_arrival(1, 1));
}

// Bisector (0.5, 0.5) and wall (0, 1) cross to +0.5, so the vertex is at 2 along the bisector: exchanged they would
// cross to -0.5 and the vertex would lie behind the source.
void check_vertex_reads_the_bisector_first()
{
    solver_state const state = make_strike_state(point(0.5, 0.5));
    skeleton_solver::vector2 const vertex = skeleton_solver::detail::make_vertex_at_offset(
        state.graph, strike_instigator, wall_basis{point(0, 1)}, perpendicular_distance{1});
    expect_same_vector(vertex, point(1, 1), "vertex");
}

void check_vertex_of_a_parallel_wall_stays_at_source()
{
    solver_state const state = make_strike_state(point(0.5, 0.5));
    skeleton_solver::vector2 const vertex = skeleton_solver::detail::make_vertex_at_offset(
        state.graph, strike_instigator, wall_basis{point(1, 1)}, perpendicular_distance{3});
    expect_same_vector(vertex, point(0, 0), "vertex");
}

void check_segment_is_found()
{
    solver_state const state = make_strike_state(point(0.5, 0.5));
    EXPECT_EQ(list_validating(find_segments(state, make_arrival(1, 1))), (std::vector<std::array<int, 2>>{{5, 6}}));
}

void check_segments_ascend_outside_a_step()
{
    solver_state const state = make_two_segment_strike_state();
    EXPECT_EQ(list_validating(find_segments(state, make_arrival(1, 1))),
              (std::vector<std::array<int, 2>>{{5, 6}, {7, 8}}));
}

void check_step_members_keep_only_their_segments()
{
    solver_state state = make_two_segment_strike_state();
    state.step_members = make_edge_ids({7});
    EXPECT_EQ(list_validating(find_segments(state, make_arrival(1, 1))), (std::vector<std::array<int, 2>>{{7, 8}}));
}

void check_birth(birth_row const& row)
{
    solver_state const state = make_strike_state(point(0.5, 0.5));
    std::vector<std::array<int, 2>> const expected = row.expected == birth_expectation::born
                                                         ? std::vector<std::array<int, 2>>{{5, 6}}
                                                         : std::vector<std::array<int, 2>>{};
    EXPECT_EQ(list_validating(find_segments(state, make_arrival(row.distance, 1))), expected);
}

void check_diverging_end(diverging_row const& row)
{
    solver_state state = make_strike_state(point(0.5, 0.5));
    skeleton_solver::detail::get_edge(state.graph, row.end).source = row.source;
    EXPECT_TRUE(list_validating(find_segments(state, make_arrival(1, 1))).empty());
}

// At time 1/2, extrapolating either end before its birth, the from end's at 3/4 or the to end's at 1, would admit the
// strike at (1, 1).
void check_weighted_end_unborn(unborn_row const& row)
{
    solver_state state = make_strike_state(point(0.5, 0.5));
    state.graph.exterior_weights[static_cast<std::size_t>(row.weighted_wall.value)] = 2;
    node_id const source = add_hand_node(state.graph, row.source);
    skeleton_solver::detail::get_edge(state.graph, row.end).source = source;
    EXPECT_TRUE(list_validating(find_segments(state, make_arrival(1, 2))).empty());
}

void check_weighted_end_reaches_instigator()
{
    solver_state state = make_strike_state(point(0.5, 0.5));
    state.graph.exterior_weights[1] = 2;
    EXPECT_TRUE(list_validating(find_segments(state, make_arrival(1, 1))).empty());
}

// The L's vertex 3 reaches wall 5 at (1, 1), where bisector 6 stands at time 1: that end's ray is met at distance 0.
void check_end_reached_exactly_refuses()
{
    solver_state const state = make_l_split_state();
    EXPECT_TRUE(list_validating(find_l_segments(state)).empty());
}

void check_end_inside_the_wall_validates()
{
    solver_state const state = make_turned_l_state();
    EXPECT_EQ(list_validating(find_l_segments(state)), (std::vector<std::array<int, 2>>{{11, 6}}));
}

void check_broken_link(broken_row const& row)
{
    solver_state state = make_strike_state(point(0.5, 0.5));
    set_links(state, strike_from_end, row.clockwise_of_from_end, widdershins_number{strike_to_end.value});
    state.accepted[static_cast<std::size_t>(strike_to_end.value)] = row.to_end == end_acceptance::accepted;
    expect_segment_failure(find_segments(state, make_arrival(1, 1)),
                           expected_failure{step_failure_kind::broken_wavefront_link});
}

// The broken segment's `from` stands outside the step, and the segment of the step would validate.
void check_broken_link_outside_the_step_fails()
{
    solver_state state = make_two_segment_strike_state();
    break_from_end_link(state);
    state.step_members = make_edge_ids({7, 8});
    expect_segment_failure(find_segments(state, make_arrival(1, 1)),
                           expected_failure{step_failure_kind::broken_wavefront_link});
}
}
