#include "solve_stages_checks.h"
#include "solve_stages_driver_states.h"
#include "solve_stages_ladder_states.h"
#include "solve_stages_link_states.h"
#include "solve_stages_rows.h"
#include "solve_stages_terminal_states.h"
#include "solver_state.h"
#include "step_driver.h"
#include "step_failure.h"
#include "step_input.h"
#include "test_registry.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <optional>
#include <vector>

// advance_steps and accept_closed_faces: dispatch, the one shared state and the refusal (node 7 4, 24, 26 to 29).
namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::node_id;
using skeleton_solver::vector2;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_failure_kind;
using skeleton_solver::detail::step_input;
using skeleton_solver::detail::step_output;

[[nodiscard]] step_input make_step_input(std::vector<int> const& numbers);
// The pair 4 and 5, which no event closes, beside the unlinked bisectors 6 and 7.
[[nodiscard]] solver_state make_unclosed_pair_state();
void check_several_rings_are_refused_with_nothing_else_changed();
void check_a_later_input_sees_an_earlier_ones_changes();
void check_failures_keep_the_order_of_their_inputs();
void check_a_triangle_closes_and_accepts_no_wall();
void check_a_layer_gives_its_child();
void check_acceptance_is_never_withdrawn();
void check_no_wall_is_accepted_before_the_first_births();
void check_only_several_rings_is_a_refusal();

void add_driver_step_rows()
{
    add_test("skeleton.solve_stages.driver.several_rings", check_several_rings_are_refused_with_nothing_else_changed);
    add_test("skeleton.solve_stages.driver.later_input_sees_an_earlier_ones_changes",
             check_a_later_input_sees_an_earlier_ones_changes);
    add_test("skeleton.solve_stages.driver.failures_keep_the_order_of_their_inputs",
             check_failures_keep_the_order_of_their_inputs);
    add_test("skeleton.solve_stages.driver.triangle_closes_and_accepts_no_wall",
             check_a_triangle_closes_and_accepts_no_wall);
    add_test("skeleton.solve_stages.driver.layer_gives_its_child", check_a_layer_gives_its_child);
    add_test("skeleton.solve_stages.driver.acceptance_is_never_withdrawn", check_acceptance_is_never_withdrawn);
    add_test("skeleton.solve_stages.driver.no_wall_is_accepted_before_the_first_births",
             check_no_wall_is_accepted_before_the_first_births);
    add_test("skeleton.solve_stages.driver.only_several_rings_is_a_refusal", check_only_several_rings_is_a_refusal);
}

step_input make_step_input(std::vector<int> const& numbers)
{
    return step_input{.members = make_edge_ids(numbers)};
}

solver_state make_unclosed_pair_state()
{
    solver_state state = make_terminal_state({.scene = {.hand_nodes = {point(1, 1), point(1, 2), point(1, 3)},
                                                        .bisectors = {make_parallel_parented(node_id{4}, point(1, 0)),
                                                                      make_parallel_parented(node_id{5}, point(0, 1))}},
                                              .turned = {}});
    add_hand_bisector(state, make_vertex_zero_bisector(point(1, 0)));
    add_hand_bisector(state, make_vertex_zero_bisector(point(0, 1)));
    link_ring(state, {4, 5});
    return state;
}

void check_several_rings_are_refused_with_nothing_else_changed()
{
    solver_state const before = make_linked_holed_state();
    solver_state state = before;
    std::vector<step_input> const inputs{make_step_input({8, 9, 10, 11, 12, 13, 14, 15})};
    step_output const output = skeleton_solver::detail::advance_steps(state, inputs);
    EXPECT_EQ(output.failures, (std::vector<step_failure_kind>{step_failure_kind::several_rings}));
    EXPECT_TRUE(output.child_steps.empty());
    EXPECT_TRUE(state.step_members.empty());
    expect_same_graph(state.graph, before.graph);
    EXPECT_EQ(state.accepted, before.accepted);
    EXPECT_TRUE(state.memo.events.empty());
    for (int number = 8; number < 16; ++number)
    {
        auto const slot = static_cast<std::size_t>(number);
        EXPECT_EQ(number_link(state.wavefront[slot].clockwise.value),
                  number_link(before.wavefront[slot].clockwise.value));
        EXPECT_EQ(number_link(state.wavefront[slot].widdershins.value),
                  number_link(before.wavefront[slot].widdershins.value));
    }
    ASSERT_EQ(state.diagnostics.size(), 1U);
    EXPECT_EQ(state.diagnostics[0].kind, skeleton_solver::diagnostic_kind::multi_ring_step_refused);
    EXPECT_EQ(state.diagnostics[0].detail,
              skeleton_solver::detail::describe_step_failure(step_failure_kind::several_rings));
}

// The first input retires the triangle's links, so that the second, the same three, is three rings of one.
void check_a_later_input_sees_an_earlier_ones_changes()
{
    solver_state state = make_initialised_state(make_triangle_boundary());
    std::vector<step_input> const inputs{make_step_input({3, 4, 5}), make_step_input({3, 4, 5})};
    step_output const output = skeleton_solver::detail::advance_steps(state, inputs);
    EXPECT_EQ(output.failures, (std::vector<step_failure_kind>{step_failure_kind::several_rings}));
    EXPECT_TRUE(output.child_steps.empty());
}

void check_failures_keep_the_order_of_their_inputs()
{
    step_input const pair = make_step_input({4, 5});
    step_input const two_rings = make_step_input({6, 7});
    solver_state forward = make_unclosed_pair_state();
    std::vector<step_input> const in_order{pair, two_rings};
    EXPECT_EQ(skeleton_solver::detail::advance_steps(forward, in_order).failures,
              (std::vector<step_failure_kind>{step_failure_kind::no_pair_event, step_failure_kind::several_rings}));
    EXPECT_TRUE(forward.step_members.empty());
    solver_state backward = make_unclosed_pair_state();
    std::vector<step_input> const reversed{two_rings, pair};
    EXPECT_EQ(skeleton_solver::detail::advance_steps(backward, reversed).failures,
              (std::vector<step_failure_kind>{step_failure_kind::several_rings, step_failure_kind::no_pair_event}));
}

void check_a_triangle_closes_and_accepts_no_wall()
{
    solver_state state = make_initialised_state(make_triangle_boundary());
    std::vector<step_input> const inputs{make_step_input({3, 4, 5})};
    step_output const output = skeleton_solver::detail::advance_steps(state, inputs);
    EXPECT_TRUE(output.failures.empty());
    EXPECT_TRUE(output.child_steps.empty());
    EXPECT_TRUE(list_accepted_walls(state).empty());
    // The three-line solve rounds, so the incentre is met within a few ulps.
    constexpr double incentre_tolerance = 1e-12;
    for (std::size_t slot = 3; slot < state.graph.edges.size(); ++slot)
    {
        std::optional<node_id> const target = state.graph.edges[slot].target;
        if (!target)
        {
            ADD_FAILURE() << "edge " << slot << " has no target";
            continue;
        }
        vector2 const reached = state.graph.nodes[static_cast<std::size_t>(target->value)].position;
        EXPECT_NEAR(reached.x, 1.0, incentre_tolerance);
        EXPECT_NEAR(reached.y, 1.0, incentre_tolerance);
    }
    skeleton_solver::detail::accept_closed_faces(state);
    EXPECT_EQ(list_accepted_walls(state), (std::vector<int>{0, 1, 2}));
}

void check_a_layer_gives_its_child()
{
    solver_state state = make_initialised_state(make_rectangle_boundary());
    std::vector<step_input> const inputs{make_step_input({4, 5, 6, 7})};
    step_output const output = skeleton_solver::detail::advance_steps(state, inputs);
    EXPECT_TRUE(output.failures.empty());
    EXPECT_EQ(list_step_inputs(output.child_steps), (std::vector<std::vector<int>>{{8, 9}}));
    EXPECT_TRUE(state.step_members.empty());
}

void check_acceptance_is_never_withdrawn()
{
    solver_state state = make_initialised_state(make_rectangle_boundary());
    accept_hand_edge(state, edge_id{0});
    skeleton_solver::detail::accept_closed_faces(state);
    EXPECT_EQ(list_accepted_walls(state), (std::vector<int>{0}));
}

void check_no_wall_is_accepted_before_the_first_births()
{
    solver_state state = skeleton_solver::detail::make_solver_state(make_square_boundary());
    skeleton_solver::detail::accept_closed_faces(state);
    EXPECT_TRUE(list_accepted_walls(state).empty());
}

void check_only_several_rings_is_a_refusal()
{
    for (int index = 0; index <= static_cast<int>(step_failure_kind::count); ++index)
    {
        auto const kind = static_cast<step_failure_kind>(index);
        std::optional<skeleton_solver::diagnostic_kind> const expected =
            kind == step_failure_kind::several_rings
                ? std::optional{skeleton_solver::diagnostic_kind::multi_ring_step_refused}
                : std::nullopt;
        EXPECT_EQ(skeleton_solver::detail::find_refusal_diagnostic(kind), expected) << "kind " << index;
    }
}
}
