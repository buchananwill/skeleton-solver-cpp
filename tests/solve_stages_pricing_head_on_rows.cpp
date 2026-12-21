#include "arrival.h"
#include "collision.h"
#include "collision_event.h"
#include "ray_intersection.h"
#include "solve_stages_arrival_values.h"
#include "solve_stages_checks.h"
#include "solve_stages_link_states.h"
#include "solve_stages_pricing_checks.h"
#include "solve_stages_pricing_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "test_registry.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/strong_value.h>
#include <skeleton_solver/vector2.h>

#include <optional>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::vector2;
using skeleton_solver::detail::arrival;
using skeleton_solver::detail::collide_interior_edges;
using skeleton_solver::detail::colliding_edges;
using skeleton_solver::detail::collision_type;
using skeleton_solver::detail::intersection_kind;
using skeleton_solver::detail::price_head_on_pair;
using skeleton_solver::detail::solver_state;

using wall_zero_weight = skeleton_solver::strong_value<struct wall_zero_weight_tag, double>;
using wall_two_weight = skeleton_solver::strong_value<struct wall_two_weight_tag, double>;

// The two walls that the head-on state's bisectors take their time from, weighted.
struct wall_weights
{
    wall_zero_weight wall_zero;
    wall_two_weight wall_two;
};

struct head_on_row
{
    std::string name;
    wall_weights weights;
    colliding_edges pair;
    expected_event expected;
};

[[nodiscard]] solver_state make_weighted_head_on_state(wall_weights weights);
[[nodiscard]] expected_event make_head_on_event(arrival at, vector2 position, colliding_edges edges,
                                                collision_type type);
void check_head_on(head_on_row const& row);
void check_priced_head_on_is_adjacent_by_link();
void check_priced_head_on_meets_at_the_midpoint_when_the_rates_cancel();

// Events 24: the meeting splits the separation where the two times agree. The target's source offset is -2 in the
// first row and the instigator's in the second.
void add_head_on_rows()
{
    std::vector<head_on_row> const rows{
        {.name = "numerator_with_a_target_offset",
         .weights = {.wall_zero{3}, .wall_two{1}},
         .pair = make_edge_pair(4, 5),
         .expected = make_head_on_event(make_arrival(1.5, 3), point(1.5, 2), make_edge_pair(4, 5),
                                        collision_type::interior_non_adjacent)},
        {.name = "numerator_with_an_instigator_offset",
         .weights = {.wall_zero{1}, .wall_two{3}},
         .pair = make_edge_pair(5, 4),
         .expected = make_head_on_event(make_arrival(1.5, 3), point(0.5, 2), make_edge_pair(5, 4),
                                        collision_type::interior_non_adjacent)},
        {.name = "unit_weights",
         .weights = {.wall_zero{1}, .wall_two{1}},
         .pair = make_edge_pair(4, 5),
         .expected = make_head_on_event(make_arrival(1, 1), point(1, 2), make_edge_pair(4, 5),
                                        collision_type::interior_non_adjacent)}};
    for (head_on_row const& row : rows)
    {
        add_test("skeleton.solve_stages.pricing.head_on." + row.name, [row] { check_head_on(row); });
    }
    add_test("skeleton.solve_stages.pricing.head_on.priced_pair_is_adjacent_by_link",
             check_priced_head_on_is_adjacent_by_link);
    add_test("skeleton.solve_stages.pricing.head_on.priced_pair_meets_at_the_midpoint_when_the_rates_cancel",
             check_priced_head_on_meets_at_the_midpoint_when_the_rates_cancel);
}

solver_state make_weighted_head_on_state(wall_weights weights)
{
    solver_state state = make_head_on_state();
    state.graph.exterior_weights[0] = weights.wall_zero.value;
    state.graph.exterior_weights[2] = weights.wall_two.value;
    return state;
}

expected_event make_head_on_event(arrival at, vector2 position, colliding_edges edges, collision_type type)
{
    return expected_event{.at = at,
                          .position = position,
                          .edges = edges,
                          .kind = intersection_kind::head_on,
                          .type = type,
                          .struck = std::nullopt};
}

// The pair's own event is the only one, as neither bisector is a reflex primary one.
void check_head_on(head_on_row const& row)
{
    solver_state const state = make_weighted_head_on_state(row.weights);
    expect_events(collide_interior_edges(state, row.pair), {row.expected});
}

// The priced meeting is the same as the normal lane's, the pair taking its type from its links alone.
void check_priced_head_on_is_adjacent_by_link()
{
    solver_state state = make_weighted_head_on_state({.wall_zero{3}, .wall_two{1}});
    expect_event(price_head_on_pair(state, make_edge_pair(4, 5)),
                 make_head_on_event(make_arrival(1.5, 3), point(1.5, 2), make_edge_pair(4, 5),
                                    collision_type::interior_non_adjacent));
    set_clockwise_edge(state, edge_id{4}, edge_id{5});
    expect_event(
        price_head_on_pair(state, make_edge_pair(4, 5)),
        make_head_on_event(make_arrival(1.5, 3), point(1.5, 2), make_edge_pair(4, 5), collision_type::interior_pair));
}

// Rates 1 and -1 leave no time at which the two agree; the separation 2 is halved, and the arrivals 1 and -1 differ
// without the event being phantom.
void check_priced_head_on_meets_at_the_midpoint_when_the_rates_cancel()
{
    solver_state const state = make_cancelling_state();
    expect_event(price_head_on_pair(state, make_edge_pair(4, 5)),
                 make_head_on_event(make_arrival(1, 1), point(1, 2), make_edge_pair(4, 5),
                                    collision_type::interior_non_adjacent));
}
}
