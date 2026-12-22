#include "layer_links.h"
#include "solve_stages_checks.h"
#include "solve_stages_layer_link_states.h"
#include "solve_stages_link_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "test_registry.h"
#include "vertex_event.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <map>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::node_id;
using skeleton_solver::detail::birth_token;
using skeleton_solver::detail::layer_links;
using skeleton_solver::detail::merge_arrivals;
using skeleton_solver::detail::merge_gap;
using skeleton_solver::detail::merge_run;
using skeleton_solver::detail::ring_arrivals;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::wavefront_ring;

void check_bear_gaps_in_order_retires_nothing();
void check_bear_merge_collapse_links_before_it_retires();
void check_bear_merge_two_runs_link_every_gap_before_any_retires();
void check_bear_merge_ring_of_two();
void check_bear_merge_whole_ring_of_two_bears_nothing();
void check_bear_merge_whole_ring_of_four_bears_nothing();
[[nodiscard]] std::vector<int> list_birth_numbers(std::vector<birth_token> const& tokens);
[[nodiscard]] ring_arrivals make_ring_arrivals(std::vector<int> const& ring, std::vector<int> const& arrivals);
void expect_birth_source(layer_links const& layer, birth_token birth, node_id source);
void expect_retired(solver_state const& state, std::vector<int> const& ids);
void expect_whole_ring_bears_nothing(solver_state& state, ring_arrivals const& met);

void add_merge_bear_rows()
{
    add_test("skeleton.solve_stages.merges.bear_gaps.each_gap_in_order_and_nothing_retires",
             check_bear_gaps_in_order_retires_nothing);
    add_test("skeleton.solve_stages.merges.bear_merge.collapse_links_before_it_retires",
             check_bear_merge_collapse_links_before_it_retires);
    add_test("skeleton.solve_stages.merges.bear_merge.two_runs_link_every_gap_before_any_retires",
             check_bear_merge_two_runs_link_every_gap_before_any_retires);
    add_test("skeleton.solve_stages.merges.bear_merge.ring_of_two", check_bear_merge_ring_of_two);
    add_test("skeleton.solve_stages.merges.bear_merge.whole_ring_of_two_bears_nothing",
             check_bear_merge_whole_ring_of_two_bears_nothing);
    add_test("skeleton.solve_stages.merges.bear_merge.whole_ring_of_four_bears_nothing",
             check_bear_merge_whole_ring_of_four_bears_nothing);
}

// bearGaps: the gaps of the runs 4 and 6 are borne in their order, and the participants keep their links.
void check_bear_gaps_in_order_retires_nothing()
{
    solver_state state = make_linked_square_state();
    layer_links layer;
    std::vector<merge_run> const runs{merge_run{make_edge_ids({4})}, merge_run{make_edge_ids({6})}};
    std::vector<merge_gap> const gaps = skeleton_solver::detail::make_merge_gaps(state.graph, runs);
    std::vector<birth_token> const born = skeleton_solver::detail::bear_gaps(state, layer, gaps, node_id{2});
    EXPECT_EQ(list_birth_numbers(born), (std::vector<int>{0, 1}));
    ASSERT_EQ(layer.births.size(), 2U);
    expect_birth_parents(layer, birth_token{0}, clockwise_parent_number{0}, widdershins_parent_number{1});
    expect_birth_parents(layer, birth_token{1}, clockwise_parent_number{2}, widdershins_parent_number{3});
    expect_birth_source(layer, birth_token{0}, node_id{2});
    expect_birth_source(layer, birth_token{1}, node_id{2});
    expect_birth_links(layer, birth_token{0}, clockwise_number{5}, widdershins_number{5});
    expect_birth_links(layer, birth_token{1}, clockwise_number{7}, widdershins_number{7});
    expect_links(state, edge_id{4}, clockwise_number{5}, widdershins_number{7});
    expect_links(state, edge_id{6}, clockwise_number{7}, widdershins_number{5});
    expect_links(state, edge_id{5}, clockwise_number{to_token_number(0)}, widdershins_number{to_token_number(0)});
    expect_links(state, edge_id{7}, clockwise_number{to_token_number(1)}, widdershins_number{to_token_number(1)});
    EXPECT_EQ(list_successors(layer.clockwise_successors.value), (std::map<int, int>{{4, 0}, {6, 1}}));
    EXPECT_EQ(list_successors(layer.widdershins_successors.value), (std::map<int, int>{{4, 1}, {6, 0}}));
}

// 59: the gap reads the arrivals' neighbours before they retire, so it is the collapse of 4 and 5 that links 6 and 7.
void check_bear_merge_collapse_links_before_it_retires()
{
    solver_state state = make_linked_square_state();
    layer_links layer;
    std::vector<birth_token> const born =
        skeleton_solver::detail::bear_merge(state, layer, make_ring_arrivals({4, 5, 6, 7}, {5, 4}), node_id{1});
    EXPECT_EQ(list_birth_numbers(born), (std::vector<int>{0}));
    expect_birth_parents(layer, birth_token{0}, clockwise_parent_number{1}, widdershins_parent_number{3});
    expect_birth_source(layer, birth_token{0}, node_id{1});
    expect_birth_links(layer, birth_token{0}, clockwise_number{6}, widdershins_number{7});
    expect_retired(state, {4, 5});
    expect_links(state, edge_id{7}, clockwise_number{to_token_number(0)}, widdershins_number{6});
    expect_links(state, edge_id{6}, clockwise_number{7}, widdershins_number{to_token_number(0)});
}

// 59: two runs on a ring of four; both gaps are linked from the ring as it stood, then 4 and 6 retire.
void check_bear_merge_two_runs_link_every_gap_before_any_retires()
{
    solver_state state = make_linked_square_state();
    layer_links layer;
    std::vector<birth_token> const born =
        skeleton_solver::detail::bear_merge(state, layer, make_ring_arrivals({4, 5, 6, 7}, {6, 4}), node_id{2});
    EXPECT_EQ(list_birth_numbers(born), (std::vector<int>{0, 1}));
    expect_birth_parents(layer, birth_token{0}, clockwise_parent_number{0}, widdershins_parent_number{1});
    expect_birth_parents(layer, birth_token{1}, clockwise_parent_number{2}, widdershins_parent_number{3});
    expect_birth_links(layer, birth_token{0}, clockwise_number{5}, widdershins_number{5});
    expect_birth_links(layer, birth_token{1}, clockwise_number{7}, widdershins_number{7});
    expect_retired(state, {4, 6});
    expect_links(state, edge_id{5}, clockwise_number{to_token_number(0)}, widdershins_number{to_token_number(0)});
    expect_links(state, edge_id{7}, clockwise_number{to_token_number(1)}, widdershins_number{to_token_number(1)});
}

// 59: on a ring of two the gap's bisector stands between the other bisector and itself, as read before 4 retires.
void check_bear_merge_ring_of_two()
{
    solver_state state = make_linked_square_state();
    link_ring(state, {4, 5});
    layer_links layer;
    std::vector<birth_token> const born =
        skeleton_solver::detail::bear_merge(state, layer, make_ring_arrivals({4, 5}, {4}), node_id{0});
    EXPECT_EQ(list_birth_numbers(born), (std::vector<int>{0}));
    expect_birth_parents(layer, birth_token{0}, clockwise_parent_number{0}, widdershins_parent_number{3});
    expect_birth_links(layer, birth_token{0}, clockwise_number{5}, widdershins_number{5});
    expect_retired(state, {4});
    expect_links(state, edge_id{5}, clockwise_number{to_token_number(0)}, widdershins_number{to_token_number(0)});
}

// One run that is the whole ring closes the sub-polygon: nothing is born and the arrivals retire.
void check_bear_merge_whole_ring_of_two_bears_nothing()
{
    solver_state state = make_linked_square_state();
    link_ring(state, {4, 5});
    expect_whole_ring_bears_nothing(state, make_ring_arrivals({4, 5}, {5, 4}));
}

void check_bear_merge_whole_ring_of_four_bears_nothing()
{
    solver_state state = make_linked_square_state();
    expect_whole_ring_bears_nothing(state, make_ring_arrivals({4, 5, 6, 7}, {7, 4, 6, 5}));
}

void expect_whole_ring_bears_nothing(solver_state& state, ring_arrivals const& met)
{
    layer_links layer;
    std::vector<birth_token> const born = skeleton_solver::detail::bear_merge(state, layer, met, node_id{0});
    EXPECT_TRUE(born.empty());
    expect_layer_empty(layer);
    std::vector<int> retired;
    for (edge_id const arrival : met.arrivals.value)
    {
        retired.push_back(arrival.value);
    }
    expect_retired(state, retired);
}

std::vector<int> list_birth_numbers(std::vector<birth_token> const& tokens)
{
    std::vector<int> numbers;
    for (birth_token const token : tokens)
    {
        numbers.push_back(token.value);
    }
    return numbers;
}

ring_arrivals make_ring_arrivals(std::vector<int> const& ring, std::vector<int> const& arrivals)
{
    return ring_arrivals{.ring = wavefront_ring{make_edge_ids(ring)},
                         .arrivals = merge_arrivals{make_edge_ids(arrivals)}};
}

void expect_birth_source(layer_links const& layer, birth_token birth, node_id source)
{
    ASSERT_LT(static_cast<std::size_t>(birth.value), layer.births.size()) << "birth " << birth.value;
    EXPECT_EQ(layer.births[static_cast<std::size_t>(birth.value)].born.source.value, source.value)
        << "source of birth " << birth.value;
}

void expect_retired(solver_state const& state, std::vector<int> const& ids)
{
    for (int const id : ids)
    {
        expect_links(state, edge_id{id}, clockwise_number{-1}, widdershins_number{-1});
    }
}
}
