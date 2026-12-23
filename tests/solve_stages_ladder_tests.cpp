#include "collision_event.h"
#include "parallel_closure.h"
#include "solve_stages_checks.h"
#include "solve_stages_ladder_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "terminal_ladder.h"
#include "test_registry.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::clockwise_parent_id;
using skeleton_solver::edge_id;
using skeleton_solver::exterior_id;
using skeleton_solver::node_id;
using skeleton_solver::vector2;
using skeleton_solver::widdershins_parent_id;
using skeleton_solver::detail::closure_position;
using skeleton_solver::detail::colliding_edges;
using skeleton_solver::detail::collision_target_id;
using skeleton_solver::detail::instigator_id;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::solver_tolerances;
using skeleton_solver::detail::terminal_rung;

struct parents_row
{
    std::string name;
    ladder_setup setup;
    std::vector<int> ids;
    std::vector<exterior_id> expected;
};

struct degenerate_row
{
    std::string name;
    ladder_setup setup;
    std::vector<int> ids;
    std::optional<vector2> expected;
};

struct climb_row
{
    std::string name;
    ladder_setup setup;
    std::vector<int> ids;
    std::optional<terminal_rung> expected;
};

void check_parents(parents_row const& row);
void check_degenerate(degenerate_row const& row);
void check_climb(climb_row const& row);
void check_parallel_closure_refusals(std::vector<degenerate_row> const& rows);

[[nodiscard]] hand_bisector make_crossed_parented(node_id source, vector2 basis);

void add_ladder_rows()
{
    vector2 const up = point(0, 1);
    vector2 const down = point(0, -1);
    vector2 const right = point(1, 0);
    vector2 const left = point(-1, 0);
    vector2 const diagonal = point(0.5, 0.5);
    solver_tolerances const tolerances = make_ladder_state({.hand_nodes = {}, .bisectors = {}}).tolerances;
    double const lane = tolerances.lane.value;
    double const resolution = tolerances.resolution.value;

    std::vector<hand_bisector> const three_parented_edges{
        make_parented_bisector(node_id{0}, diagonal, clockwise_parent_id{edge_id{0}},
                               widdershins_parent_id{edge_id{3}}),
        make_parented_bisector(node_id{0}, diagonal, clockwise_parent_id{edge_id{1}},
                               widdershins_parent_id{edge_id{0}}),
        make_parented_bisector(node_id{0}, diagonal, clockwise_parent_id{edge_id{3}},
                               widdershins_parent_id{edge_id{2}})};
    std::vector<parents_row> const parents_rows{
        {.name = "first_seen_clockwise_before_widdershins",
         .setup = {.hand_nodes = {}, .bisectors = three_parented_edges},
         .ids = {4, 5, 6},
         .expected = {exterior_id{0}, exterior_id{3}, exterior_id{1}, exterior_id{2}}},
        {.name = "first_seen_follows_the_given_ids",
         .setup = {.hand_nodes = {}, .bisectors = three_parented_edges},
         .ids = {6, 5, 4},
         .expected = {exterior_id{3}, exterior_id{2}, exterior_id{1}, exterior_id{0}}}};
    for (parents_row const& row : parents_rows)
    {
        add_test("skeleton.solve_stages.ladder.parents." + row.name, [row] { check_parents(row); });
    }

    ladder_setup const opposed_pair{
        .hand_nodes = {},
        .bisectors = {make_parallel_parented(node_id{0}, up), make_parallel_parented(node_id{1}, down)}};
    double const before_window = 0.9e-8;
    double const middle = 0.4e-8;
    double const past_window = 1.2e-8;
    double const chained_middle = 0.6e-8;
    std::vector<degenerate_row> const degenerate_rows{
        {.name = "first_anchor_in_id_order_forward_arrival_at_birth",
         .setup = opposed_pair,
         .ids = {4, 5},
         .expected = point(0, 0)},
        {.name = "first_anchor_in_id_order_reversed", .setup = opposed_pair, .ids = {5, 4}, .expected = point(0, 2)},
        {.name = "unreachable_first_anchor_falls_through",
         .setup = {.hand_nodes = {},
                   .bisectors = {make_parallel_parented(node_id{0}, up), make_parallel_parented(node_id{1}, right)}},
         .ids = {4, 5},
         .expected = point(0, 2)},
        {.name = "anchors_behind_every_ray_find_none",
         .setup = {.hand_nodes = {},
                   .bisectors = {make_parallel_parented(node_id{0}, down), make_parallel_parented(node_id{1}, up)}},
         .ids = {4, 5},
         .expected = std::nullopt},
        {.name = "lateral_below_the_lane_is_accepted",
         .setup = {.hand_nodes = {point(1, lane / 2)},
                   .bisectors = {make_parallel_parented(node_id{0}, right), make_parallel_parented(node_id{4}, right)}},
         .ids = {4, 5},
         .expected = point(1, lane / 2)},
        {.name = "lateral_at_the_lane_is_refused",
         .setup = {.hand_nodes = {point(1, lane)},
                   .bisectors = {make_parallel_parented(node_id{0}, right), make_parallel_parented(node_id{4}, right)}},
         .ids = {4, 5},
         .expected = std::nullopt},
        {.name = "arrival_before_birth_is_refused",
         .setup = {.hand_nodes = {point(1, 0)},
                   .bisectors = {make_parallel_parented(node_id{0}, up), make_parallel_parented(node_id{4}, left)}},
         .ids = {4, 5},
         .expected = std::nullopt},
        {.name = "edge_sourced_at_the_anchor_arrives_at_its_birth",
         .setup = {.hand_nodes = {},
                   .bisectors = {make_parallel_parented(node_id{0}, diagonal),
                                 make_parallel_parented(node_id{0}, point(-0.5, 0.5))}},
         .ids = {4, 5},
         .expected = point(0, 0)},
        {.name = "arrivals_apart_are_refused",
         .setup = {.hand_nodes = {},
                   .bisectors = {make_parallel_parented(node_id{0}, right),
                                 make_parented_bisector(node_id{3}, left, clockwise_parent_id{edge_id{2}},
                                                        widdershins_parent_id{edge_id{1}})}},
         .ids = {4, 5},
         .expected = std::nullopt},
        {.name = "arrivals_within_the_window_of_the_first_are_accepted",
         .setup = {.hand_nodes = {point(1, 0)},
                   .bisectors = {make_parallel_parented(node_id{0}, point(1 - before_window, 0)),
                                 make_parallel_parented(node_id{0}, point(1 - middle, 0)),
                                 make_parallel_parented(node_id{4}, right)}},
         .ids = {4, 5, 6},
         .expected = point(1, 0)},
        {.name = "arrivals_chained_but_not_anchored_on_the_first_are_refused",
         .setup = {.hand_nodes = {point(1, 0)},
                   .bisectors = {make_parallel_parented(node_id{0}, point(1 - past_window, 0)),
                                 make_parallel_parented(node_id{0}, point(1 - chained_middle, 0)),
                                 make_parallel_parented(node_id{4}, right)}},
         .ids = {4, 5, 6},
         .expected = std::nullopt},
        {.name = "nan_basis_refuses_the_anchor_nan",
         .setup = {.hand_nodes = {point(1, 0)},
                   .bisectors = {make_parallel_parented(node_id{0}, point(not_a_number, 0)),
                                 make_parallel_parented(node_id{4}, right)}},
         .ids = {4, 5},
         .expected = std::nullopt},
        {.name = "lone_anchor_with_a_nan_birth_is_refused_nan",
         .setup = {.hand_nodes = {point(not_a_number, not_a_number)},
                   .bisectors = {make_parallel_parented(node_id{4}, up)}},
         .ids = {4},
         .expected = std::nullopt},
        {.name = "anchor_square_to_a_ray_is_not_ahead_of_it",
         .setup = {.hand_nodes = {point(lane / 2, 0)},
                   .bisectors = {make_parallel_parented(node_id{0}, up),
                                 make_parented_bisector(node_id{4}, up, clockwise_parent_id{edge_id{3}},
                                                        widdershins_parent_id{edge_id{1}})}},
         .ids = {4, 5},
         .expected = std::nullopt}};
    for (degenerate_row const& row : degenerate_rows)
    {
        add_test("skeleton.solve_stages.ladder.degenerate." + row.name, [row] { check_degenerate(row); });
    }

    ladder_setup const same_direction_pair{
        .hand_nodes = {point(1, 1)},
        .bisectors = {make_parallel_parented(node_id{0}, up), make_parallel_parented(node_id{4}, up)}};
    std::vector<hand_bisector> const corridor_pair{make_parallel_parented(node_id{0}, up),
                                                   make_parallel_parented(node_id{4}, down)};
    ladder_setup const corridor_off_the_lane{.hand_nodes = {point(1, 2)}, .bisectors = corridor_pair};
    ladder_setup const crossed_quad{
        .hand_nodes = {point(1, 2), point(0.5, 2), point(0.5, 3)},
        .bisectors = {make_crossed_parented(node_id{0}, up), make_crossed_parented(node_id{4}, down),
                      make_crossed_parented(node_id{5}, down), make_crossed_parented(node_id{6}, down)}};
    ladder_setup const crossed_parents{
        .hand_nodes = {point(1, 1)},
        .bisectors = {make_parallel_parented(node_id{0}, up), make_crossed_parented(node_id{4}, up)}};
    ladder_setup const crossed_bases{
        .hand_nodes = {point(1, 1)},
        .bisectors = {make_parallel_parented(node_id{0}, up), make_parallel_parented(node_id{4}, right)}};
    ladder_setup const head_on_past_the_first{.hand_nodes = {point(1, 1), point(1, 3)},
                                              .bisectors = {make_parallel_parented(node_id{0}, up),
                                                            make_parallel_parented(node_id{4}, up),
                                                            make_parallel_parented(node_id{5}, down)}};
    std::vector<climb_row> const climb_rows{
        {.name = "degenerate_closure_comes_before_the_completion",
         .setup = opposed_pair,
         .ids = {4, 5},
         .expected = closure_position{point(0, 0)}},
        // Only the upper anchor passes the one-sided lane, and the parallel closure would take the lower id's source.
        {.name = "degenerate_closure_comes_before_the_parallel_closure",
         .setup = {.hand_nodes = {},
                   .bisectors = {make_parallel_parented(node_id{0}, up),
                                 make_parallel_parented(node_id{1}, point(1e-6, -1))}},
         .ids = {4, 5},
         .expected = closure_position{point(0, 2)}},
        {.name = "same_direction_closes_at_the_leading_source",
         .setup = same_direction_pair,
         .ids = {4, 5},
         .expected = closure_position{point(1, 1)}},
        {.name = "same_direction_closes_at_the_leading_source_ids_reversed",
         .setup = same_direction_pair,
         .ids = {5, 4},
         .expected = closure_position{point(1, 1)}},
        {.name = "approaching_corridor_off_the_lane_ties_to_the_lowest_id",
         .setup = corridor_off_the_lane,
         .ids = {4, 5},
         .expected = closure_position{point(0, 0)}},
        {.name = "approaching_corridor_off_the_lane_ties_to_the_lowest_id_ids_reversed",
         .setup = corridor_off_the_lane,
         .ids = {5, 4},
         .expected = closure_position{point(0, 0)}},
        {.name = "corridor_just_past_the_lane_closes",
         .setup = {.hand_nodes = {point(2 * lane, 2)}, .bisectors = corridor_pair},
         .ids = {4, 5},
         .expected = closure_position{point(0, 0)}},
        {.name = "corridor_inside_the_lane_is_priced_so_the_completion_follows",
         .setup = {.hand_nodes = {point(lane / 2, 2)}, .bisectors = corridor_pair},
         .ids = {4, 5},
         .expected =
             colliding_edges{.instigator = instigator_id{edge_id{4}}, .target = collision_target_id{edge_id{5}}}},
        {.name = "bases_just_inside_the_resolution_close",
         .setup = {.hand_nodes = {point(1, 1)},
                   .bisectors = {make_parallel_parented(node_id{0}, up),
                                 make_parallel_parented(node_id{4}, point(0.9 * resolution, 1))}},
         .ids = {4, 5},
         .expected = closure_position{point(1, 1)}},
        {.name = "bases_just_past_the_resolution_refuse_the_closure",
         .setup = {.hand_nodes = {point(1, 1)},
                   .bisectors = {make_parallel_parented(node_id{0}, up),
                                 make_parallel_parented(node_id{4}, point(1.1 * resolution, 1))}},
         .ids = {4, 5},
         .expected = std::nullopt},
        {.name = "later_bases_apart_from_each_other_refuse_the_closure",
         .setup = {.hand_nodes = {point(1, 1), point(3, 3)},
                   .bisectors = {make_parallel_parented(node_id{0}, up),
                                 make_parallel_parented(node_id{4}, point(0.7 * resolution, 1)),
                                 make_parallel_parented(node_id{5}, point(-0.7 * resolution, 1))}},
         .ids = {4, 5, 6},
         .expected = std::nullopt},
        {.name = "head_on_pair_past_the_first_edge_is_completed_not_closed",
         .setup = head_on_past_the_first,
         .ids = {4, 5, 6},
         .expected =
             colliding_edges{.instigator = instigator_id{edge_id{5}}, .target = collision_target_id{edge_id{6}}}},
        {.name = "non_parallel_parents_refuse_the_closure",
         .setup = crossed_parents,
         .ids = {4, 5},
         .expected = std::nullopt},
        {.name = "non_parallel_bases_refuse_the_closure",
         .setup = crossed_bases,
         .ids = {4, 5},
         .expected = std::nullopt},
        {.name = "retreating_pair_has_no_leading_source",
         .setup = {.hand_nodes = {point(1, 2)},
                   .bisectors = {make_parallel_parented(node_id{0}, down), make_parallel_parented(node_id{4}, up)}},
         .ids = {4, 5},
         .expected = std::nullopt},
        {.name = "level_sources_have_no_leading_source",
         .setup = {.hand_nodes = {point(1, 0)},
                   .bisectors = {make_parallel_parented(node_id{0}, up), make_parallel_parented(node_id{4}, up)}},
         .ids = {4, 5},
         .expected = std::nullopt},
        {.name = "completion_takes_the_least_offset_first_of_ties",
         .setup = crossed_quad,
         .ids = {4, 5, 6, 7},
         .expected =
             colliding_edges{.instigator = instigator_id{edge_id{4}}, .target = collision_target_id{edge_id{6}}}},
        {.name = "completion_ties_follow_the_given_order",
         .setup = crossed_quad,
         .ids = {7, 6, 5, 4},
         .expected =
             colliding_edges{.instigator = instigator_id{edge_id{7}}, .target = collision_target_id{edge_id{4}}}}};
    for (climb_row const& row : climb_rows)
    {
        add_test("skeleton.solve_stages.ladder.climb." + row.name, [row] { check_climb(row); });
    }
    std::vector<degenerate_row> const refusals{
        {.name = "non_parallel_parents", .setup = crossed_parents, .ids = {4, 5}, .expected = std::nullopt},
        {.name = "non_parallel_bases", .setup = crossed_bases, .ids = {4, 5}, .expected = std::nullopt},
        {.name = "head_on_pair", .setup = head_on_past_the_first, .ids = {4, 5, 6}, .expected = std::nullopt}};
    add_test("skeleton.solve_stages.ladder.climb.every_refusal_of_the_parallel_closure",
             [refusals] { check_parallel_closure_refusals(refusals); });
}

void check_parallel_closure_refusals(std::vector<degenerate_row> const& rows)
{
    for (degenerate_row const& row : rows)
    {
        solver_state const state = make_ladder_state(row.setup);
        std::vector<edge_id> const ids = make_edge_ids(row.ids);
        EXPECT_FALSE(skeleton_solver::detail::find_parallel_closure(state, ids).has_value()) << row.name;
    }
}

hand_bisector make_crossed_parented(node_id source, vector2 basis)
{
    return make_parented_bisector(source, basis, clockwise_parent_id{edge_id{0}}, widdershins_parent_id{edge_id{1}});
}

void check_parents(parents_row const& row)
{
    solver_state const state = make_ladder_state(row.setup);
    std::vector<edge_id> const ids = make_edge_ids(row.ids);
    EXPECT_EQ(skeleton_solver::detail::find_distinct_parents(state.graph, ids), row.expected);
}

void check_degenerate(degenerate_row const& row)
{
    solver_state const state = make_ladder_state(row.setup);
    std::vector<edge_id> const ids = make_edge_ids(row.ids);
    std::optional<closure_position> const found = skeleton_solver::detail::find_degenerate_closure(state, ids);
    ASSERT_EQ(found.has_value(), row.expected.has_value());
    if (found.has_value() && row.expected.has_value())
    {
        expect_same_vector(found->value, *row.expected, "closure");
    }
}

void check_climb(climb_row const& row)
{
    solver_state state = make_ladder_state(row.setup);
    std::vector<edge_id> const ids = make_edge_ids(row.ids);
    std::optional<terminal_rung> const rung = skeleton_solver::detail::climb_terminal_ladder(state, ids);
    ASSERT_EQ(rung.has_value(), row.expected.has_value());
    std::size_t completions = 0;
    if (rung.has_value() && row.expected.has_value())
    {
        ASSERT_EQ(rung->index(), row.expected->index());
        if (std::holds_alternative<closure_position>(*rung))
        {
            expect_same_vector(std::get<closure_position>(*rung).value, std::get<closure_position>(*row.expected).value,
                               "closure");
        }
        else
        {
            colliding_edges const pair = std::get<colliding_edges>(*rung);
            colliding_edges const expected = std::get<colliding_edges>(*row.expected);
            EXPECT_EQ(pair.instigator.value.value, expected.instigator.value.value);
            EXPECT_EQ(pair.target.value.value, expected.target.value.value);
            completions = 1;
        }
    }
    expect_coaxial_completions(state, completions);
}
}
