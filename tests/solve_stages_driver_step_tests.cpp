#include "solve_stages_builders.h"
#include "solve_stages_checks.h"
#include "solve_stages_driver_states.h"
#include "solve_stages_ladder_states.h"
#include "solve_stages_link_states.h"
#include "solve_stages_merge_states.h"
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

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <vector>

// advance_steps and accept_closed_faces: dispatch, the one shared state and the refusal (node 7 4, 24, 26 to 29).
namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::node_id;
using skeleton_solver::vector2;
using skeleton_solver::detail::failure_source;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_failure_kind;
using skeleton_solver::detail::step_input;
using skeleton_solver::detail::step_limit;
using skeleton_solver::detail::step_output;

// The pair 4 and 5, which no event closes, beside the unlinked bisectors 6 and 7.
[[nodiscard]] solver_state make_unclosed_pair_state();
void check_several_rings_are_refused_with_nothing_else_changed();
void check_a_later_input_sees_an_earlier_ones_changes();
void check_failures_keep_the_order_of_their_inputs();
void check_a_triangle_closes_and_accepts_no_wall();
void check_a_layer_gives_its_child();
void check_acceptance_is_never_withdrawn();
void check_no_wall_is_accepted_before_the_first_births();
void check_several_rings_is_node_7s_only_refusal();
void check_the_step_count_alone_reaches_the_limit();
void check_a_child_of_one_bisector_fails_and_the_others_go_on();
void check_a_layer_splits_only_its_own_segments();
[[nodiscard]] std::size_t count_nodes_near(solver_state const& state, vector2 at);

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
    add_test("skeleton.solve_stages.driver.several_rings_is_node_7s_only_refusal",
             check_several_rings_is_node_7s_only_refusal);
    add_test("skeleton.solve_stages.driver.step_count_alone_reaches_the_limit",
             check_the_step_count_alone_reaches_the_limit);
    add_test("skeleton.solve_stages.driver.one_bisector_child",
             check_a_child_of_one_bisector_fails_and_the_others_go_on);
    add_test("skeleton.solve_stages.driver.layer_splits_only_its_own_segments",
             check_a_layer_splits_only_its_own_segments);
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

// The hole's bisectors linked as two rings of two beside the outer ring of four.
void check_several_rings_are_refused_with_nothing_else_changed()
{
    solver_state state = make_linked_holed_state();
    link_rings(state, make_hole_of_two_rings());
    solver_state const before = state;
    std::vector<step_input> const inputs{make_step_input({8, 9, 10, 11, 12, 13, 14, 15})};
    step_output const output = skeleton_solver::detail::advance_steps(state, inputs);
    EXPECT_EQ(output.failures, (std::vector<step_failure_kind>{step_failure_kind::several_rings}));
    EXPECT_EQ(list_failure_sources(output.failure_sources),
              (std::vector<std::vector<int>>{{8, 9, 10, 11, 12, 13, 14, 15}}));
    EXPECT_TRUE(output.child_steps.empty());
    EXPECT_TRUE(state.step_members.empty());
    expect_same_graph(state.graph, before.graph);
    EXPECT_EQ(state.accepted, before.accepted);
    EXPECT_TRUE(state.memo.events.empty());
    for (int number = 8; number < 16; ++number)
    {
        EXPECT_EQ(number_links(state, edge_id{number}), number_links(before, edge_id{number}));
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
    step_output const forward_output = skeleton_solver::detail::advance_steps(forward, in_order);
    EXPECT_EQ(forward_output.failures,
              (std::vector<step_failure_kind>{step_failure_kind::no_pair_event, step_failure_kind::several_rings}));
    EXPECT_EQ(list_failure_sources(forward_output.failure_sources), (std::vector<std::vector<int>>{{4, 5}, {6, 7}}));
    EXPECT_TRUE(forward.step_members.empty());
    solver_state backward = make_unclosed_pair_state();
    std::vector<step_input> const reversed{two_rings, pair};
    step_output const backward_output = skeleton_solver::detail::advance_steps(backward, reversed);
    EXPECT_EQ(backward_output.failures,
              (std::vector<step_failure_kind>{step_failure_kind::several_rings, step_failure_kind::no_pair_event}));
    EXPECT_EQ(list_failure_sources(backward_output.failure_sources), (std::vector<std::vector<int>>{{6, 7}, {4, 5}}));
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

void check_several_rings_is_node_7s_only_refusal()
{
    step_failure_kind const first_node_8_kind = step_failure_kind::no_event_across_rings;
    EXPECT_EQ(skeleton_solver::detail::find_refusal_diagnostic(step_failure_kind::count), std::nullopt);
    for (int index = 0; index < static_cast<int>(first_node_8_kind); ++index)
    {
        auto const kind = static_cast<step_failure_kind>(index);
        std::optional<skeleton_solver::diagnostic_kind> const expected =
            kind == step_failure_kind::several_rings
                ? std::optional{skeleton_solver::diagnostic_kind::multi_ring_step_refused}
                : std::nullopt;
        EXPECT_EQ(skeleton_solver::detail::find_refusal_diagnostic(kind), expected) << "kind " << index;
    }
}

// The square's four interior edges stay below a limit of five, which only the fifth step then reaches.
void check_the_step_count_alone_reaches_the_limit()
{
    solver_state const state = make_initialised_state(make_square_boundary());
    step_output const taken{.child_steps = {make_step_input({4, 5, 6, 7})},
                            .failures = {step_failure_kind::no_pair_event},
                            .failure_sources = {failure_source{make_edge_ids({8, 9})}}};
    step_output below = taken;
    skeleton_solver::detail::apply_step_limit(state.graph, 4, step_limit{5}, below);
    EXPECT_EQ(list_step_inputs(below.child_steps), (std::vector<std::vector<int>>{{4, 5, 6, 7}}));
    EXPECT_EQ(below.failures, taken.failures);
    EXPECT_EQ(list_failure_sources(below.failure_sources), (std::vector<std::vector<int>>{{8, 9}}));
    step_output reached = taken;
    skeleton_solver::detail::apply_step_limit(state.graph, 5, step_limit{5}, reached);
    EXPECT_TRUE(reached.child_steps.empty());
    EXPECT_EQ(reached.failures, (std::vector<step_failure_kind>{step_failure_kind::no_pair_event,
                                                                step_failure_kind::step_limit_reached}));
    EXPECT_EQ(list_failure_sources(reached.failure_sources), (std::vector<std::vector<int>>{{8, 9}, {}}));
    step_output finished{.child_steps = {}, .failures = {}, .failure_sources = {}};
    skeleton_solver::detail::apply_step_limit(state.graph, 5, step_limit{5}, finished);
    EXPECT_TRUE(finished.failures.empty());
}

// The split bears 8 and 9, the lone child's bisector among them, and the failure's source holds both (SSC.D671).
void check_a_child_of_one_bisector_fails_and_the_others_go_on()
{
    solver_state state = make_lone_child_state();
    std::vector<step_input> const inputs{make_step_input({4, 5, 6, 7})};
    step_output const output = skeleton_solver::detail::advance_steps(state, inputs);
    EXPECT_EQ(output.failures, (std::vector<step_failure_kind>{step_failure_kind::one_bisector_child}));
    EXPECT_EQ(list_failure_sources(output.failure_sources), (std::vector<std::vector<int>>{{4, 5, 6, 7, 8, 9}}));
    EXPECT_EQ(list_step_inputs(output.child_steps), (std::vector<std::vector<int>>{{5, 6, 9}}));
}

// Wall 6 has one segment, from bisector 13: the reflex bisector strikes it only where 13 is of the step.
void check_a_layer_splits_only_its_own_segments()
{
    vector2 const struck = point(4, 0.24025307335204218);
    solver_state whole = make_initialised_state(make_notched_boundary());
    std::vector<step_input> const every_member{make_step_input({7, 8, 9, 10, 11, 12, 13})};
    EXPECT_TRUE(skeleton_solver::detail::advance_steps(whole, every_member).failures.empty());
    EXPECT_EQ(count_nodes_near(whole, struck), 1U);

    solver_state outside = make_initialised_state(make_notched_boundary());
    link_ring(outside, {7, 8, 9, 10, 11, 12});
    std::vector<step_input> const without_the_end{make_step_input({7, 8, 9, 10, 11, 12})};
    step_output const output = skeleton_solver::detail::advance_steps(outside, without_the_end);
    EXPECT_TRUE(output.failures.empty());
    EXPECT_EQ(list_step_inputs(output.child_steps), (std::vector<std::vector<int>>{{7, 10, 14, 15}}));
    EXPECT_EQ(count_nodes_near(outside, struck), 0U);
}

std::size_t count_nodes_near(solver_state const& state, vector2 at)
{
    // The position is a ray intersection, so it carries the rounding of a few operations on coordinates below 10.
    constexpr double tolerance = 1e-12;
    return static_cast<std::size_t>(std::ranges::count_if(state.graph.nodes, [at](skeleton_solver::node const& node) {
        return std::fabs(node.position.x - at.x) <= tolerance && std::fabs(node.position.y - at.y) <= tolerance;
    }));
}
}
