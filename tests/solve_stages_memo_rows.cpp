#include "collision.h"
#include "collision_event.h"
#include "edge_queries.h"
#include "solve_stages_checks.h"
#include "solve_stages_hand_events.h"
#include "solve_stages_link_states.h"
#include "solve_stages_pricing_checks.h"
#include "solve_stages_pricing_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "step_failure.h"
#include "test_registry.h"

#include <skeleton_solver/element_ids.h>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::detail::collide_interior_edges;
using skeleton_solver::detail::collision_type;
using skeleton_solver::detail::find_or_compute_collision;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_failure_kind;

using memo_count = std::optional<std::size_t>;

struct acceptance_row
{
    std::string name;
    int accepted_edge;
};

[[nodiscard]] memo_count count_memoised(solver_state const& state, hand_instigator instigator, hand_target target);
void check_keys_follow_the_call_order();
void check_a_neighbour_made_later_does_not_change_the_event();
void check_acceptance_is_asked_afresh(acceptance_row const& row);
void check_an_empty_answer_is_memoised();
void check_a_wall_target_of_a_calm_instigator_is_memoised_empty();
void check_a_reflex_instigator_is_never_memoised();
void check_a_refused_strike_of_a_reflex_instigator_is_not_memoised();
void check_a_failure_is_not_memoised();

void add_memo_rows()
{
    add_test("skeleton.solve_stages.memo.keys_follow_the_call_order", check_keys_follow_the_call_order);
    add_test("skeleton.solve_stages.memo.an_event_stays_non_adjacent_after_its_two_became_neighbours",
             check_a_neighbour_made_later_does_not_change_the_event);
    std::vector<acceptance_row> const rows{{.name = "the_target", .accepted_edge = 5},
                                           {.name = "the_instigator", .accepted_edge = 4}};
    for (acceptance_row const& row : rows)
    {
        add_test("skeleton.solve_stages.memo.acceptance_of_" + row.name + "_is_asked_afresh",
                 [row] { check_acceptance_is_asked_afresh(row); });
    }
    add_test("skeleton.solve_stages.memo.an_empty_answer_is_memoised", check_an_empty_answer_is_memoised);
    add_test("skeleton.solve_stages.memo.a_wall_target_of_a_calm_instigator_is_memoised_empty",
             check_a_wall_target_of_a_calm_instigator_is_memoised_empty);
    add_test("skeleton.solve_stages.memo.a_reflex_instigator_is_never_memoised",
             check_a_reflex_instigator_is_never_memoised);
    add_test("skeleton.solve_stages.memo.a_refused_strike_of_a_reflex_instigator_is_not_memoised",
             check_a_refused_strike_of_a_reflex_instigator_is_not_memoised);
    add_test("skeleton.solve_stages.memo.a_failure_is_not_memoised", check_a_failure_is_not_memoised);
}

// How many events the memo holds for the key, or none where it holds no entry for it.
memo_count count_memoised(solver_state const& state, hand_instigator instigator, hand_target target)
{
    std::array<int, 2> const key{instigator.value, target.value};
    if (!state.memo.events.contains(key))
    {
        return std::nullopt;
    }
    return state.memo.events.at(key).size();
}

// Events 29: the key is the instigator and the target in call order, so the reverse call is another entry.
void check_keys_follow_the_call_order()
{
    solver_state state = make_crossing_state();
    expect_types(find_or_compute_collision(state, make_edge_pair(hand_instigator{4}, hand_target{5})),
                 {collision_type::interior_non_adjacent});
    EXPECT_EQ(count_memoised(state, hand_instigator{4}, hand_target{5}), memo_count{std::size_t{1}});
    EXPECT_EQ(count_memoised(state, hand_instigator{5}, hand_target{4}), std::nullopt);
    expect_types(find_or_compute_collision(state, make_edge_pair(hand_instigator{5}, hand_target{4})),
                 {collision_type::interior_non_adjacent});
    EXPECT_EQ(count_memoised(state, hand_instigator{5}, hand_target{4}), memo_count{std::size_t{1}});
    EXPECT_EQ(state.memo.events.size(), 2U);
}

// Events 29: the event keeps the type priced then, while the reverse call, a key of its own, prices it afresh.
void check_a_neighbour_made_later_does_not_change_the_event()
{
    solver_state state = make_crossing_state();
    expect_types(find_or_compute_collision(state, make_edge_pair(hand_instigator{4}, hand_target{5})),
                 {collision_type::interior_non_adjacent});
    set_clockwise_edge(state, edge_id{4}, edge_id{5});
    expect_types(find_or_compute_collision(state, make_edge_pair(hand_instigator{4}, hand_target{5})),
                 {collision_type::interior_non_adjacent});
    expect_types(collide_interior_edges(state, make_edge_pair(hand_instigator{4}, hand_target{5})),
                 {collision_type::interior_pair});
    expect_types(find_or_compute_collision(state, make_edge_pair(hand_instigator{5}, hand_target{4})),
                 {collision_type::interior_pair});
}

// Events 30: acceptance of either edge is asked ahead of every lookup, so the held entry is not returned.
// No call reaches the pricing's own check behind it (CT.R15, Notes/core/ISSUE-acceptance-returns-unreachable.md).
void check_acceptance_is_asked_afresh(acceptance_row const& row)
{
    solver_state state = make_crossing_state();
    expect_types(find_or_compute_collision(state, make_edge_pair(hand_instigator{4}, hand_target{5})),
                 {collision_type::interior_non_adjacent});
    state.accepted[static_cast<std::size_t>(row.accepted_edge)] = true;
    expect_no_events(find_or_compute_collision(state, make_edge_pair(hand_instigator{4}, hand_target{5})));
    EXPECT_EQ(count_memoised(state, hand_instigator{4}, hand_target{5}), memo_count{std::size_t{1}});
}

// Events 31: an empty answer is held, so turning the second ray back towards the first does not show.
void check_an_empty_answer_is_memoised()
{
    solver_state state = make_diverging_state();
    expect_no_events(find_or_compute_collision(state, make_edge_pair(hand_instigator{4}, hand_target{5})));
    EXPECT_EQ(count_memoised(state, hand_instigator{4}, hand_target{5}), memo_count{std::size_t{0}});
    skeleton_solver::detail::get_edge(state.graph, edge_id{5}).basis = point(0.5, -0.5);
    expect_no_events(find_or_compute_collision(state, make_edge_pair(hand_instigator{4}, hand_target{5})));
    expect_types(collide_interior_edges(state, make_edge_pair(hand_instigator{4}, hand_target{5})),
                 {collision_type::interior_non_adjacent});
}

// A wall is no bisector: a bisector that is not reflex has no event against it, and that is held too.
void check_a_wall_target_of_a_calm_instigator_is_memoised_empty()
{
    solver_state state = make_crossing_state();
    expect_no_events(find_or_compute_collision(state, make_edge_pair(hand_instigator{4}, hand_target{1})));
    EXPECT_EQ(count_memoised(state, hand_instigator{4}, hand_target{1}), memo_count{std::size_t{0}});
}

// Events 30: with wall 2 accepted the next call differs, as it prices the splits afresh, and nothing is held.
void check_a_reflex_instigator_is_never_memoised()
{
    solver_state state = make_double_strike_state();
    expect_types(find_or_compute_collision(state, make_edge_pair(hand_instigator{4}, hand_target{6})),
                 {collision_type::interior_against_exterior, collision_type::interior_against_exterior,
                  collision_type::phantom_divergent_offset});
    EXPECT_TRUE(state.memo.events.empty());
    state.accepted[2] = true;
    expect_types(find_or_compute_collision(state, make_edge_pair(hand_instigator{4}, hand_target{6})),
                 {collision_type::interior_against_exterior, collision_type::phantom_divergent_offset});
    EXPECT_TRUE(state.memo.events.empty());
}

// A reflex instigator whose ray cannot reach wall 1's line prices no strike, and it is not held either: the basis
// (0.5, -0.5) keeps it reflex against wall 3 and sends it away from wall 1.
void check_a_refused_strike_of_a_reflex_instigator_is_not_memoised()
{
    solver_state state = make_double_strike_state();
    skeleton_solver::detail::get_edge(state.graph, edge_id{4}).basis = point(0.5, -0.5);
    expect_no_events(find_or_compute_collision(state, make_edge_pair(hand_instigator{4}, hand_target{1})));
    EXPECT_TRUE(state.memo.events.empty());
}

// Events 31: nothing is held after a failure; no row can tell that rule from "a reflex instigator is never held", as
// only a reflex instigator can fail (CT.R15, Notes/core/ISSUE-failure-not-memoised-untestable.md).
void check_a_failure_is_not_memoised()
{
    solver_state state = make_broken_double_strike_state();
    expect_failure(find_or_compute_collision(state, make_edge_pair(hand_instigator{4}, hand_target{6})),
                   step_failure_kind::broken_wavefront_link);
    EXPECT_TRUE(state.memo.events.empty());
}
}
