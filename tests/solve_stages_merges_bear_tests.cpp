#include "layer_links.h"
#include "merge_types.h"
#include "solve_stages_layer_link_states.h"
#include "solve_stages_link_states.h"
#include "solve_stages_merge_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "test_registry.h"
#include "vertex_event.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <map>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::node_id;
using skeleton_solver::detail::birth_token;
using skeleton_solver::detail::layer_links;
using skeleton_solver::detail::merge_gap;
using skeleton_solver::detail::merge_run;
using skeleton_solver::detail::ring_arrivals;
using skeleton_solver::detail::solver_state;

void check_bear_gaps_in_order_retires_nothing();
void check_bear_merge_collapse_bears_the_gap_and_retires_nothing();
void check_bear_merge_whole_ring_of_two_bears_nothing();
void check_bear_merge_whole_ring_of_four_bears_nothing();
void check_bear_merge_no_arrival_in_the_ring_bears_nothing();
void check_bear_merge_empty_ring_bears_nothing();
[[nodiscard]] std::vector<int> list_birth_numbers(std::vector<birth_token> const& tokens);
void expect_birth_source(layer_links const& layer, birth_token birth, node_id source);
void expect_nothing_bears(solver_state& state, ring_arrivals const& met);

void add_merge_bear_rows()
{
    add_test("skeleton.solve_stages.merges.bear_gaps.each_gap_in_order_and_nothing_retires",
             check_bear_gaps_in_order_retires_nothing);
    add_test("skeleton.solve_stages.merges.bear_merge.collapse_bears_the_gap_and_retires_nothing",
             check_bear_merge_collapse_bears_the_gap_and_retires_nothing);
    add_test("skeleton.solve_stages.merges.bear_merge.whole_ring_of_two_bears_nothing",
             check_bear_merge_whole_ring_of_two_bears_nothing);
    add_test("skeleton.solve_stages.merges.bear_merge.whole_ring_of_four_bears_nothing",
             check_bear_merge_whole_ring_of_four_bears_nothing);
    add_test("skeleton.solve_stages.merges.bear_merge.no_arrival_in_the_ring_bears_nothing",
             check_bear_merge_no_arrival_in_the_ring_bears_nothing);
    add_test("skeleton.solve_stages.merges.bear_merge.empty_ring_bears_nothing",
             check_bear_merge_empty_ring_bears_nothing);
}

// bearGaps: the gaps of the runs 4 and 6 are borne in their order, and the participants keep their links.
void check_bear_gaps_in_order_retires_nothing()
{
    solver_state state = make_linked_square_state();
    layer_links layer;
    std::vector<merge_run> const runs = make_runs({run_numbers{{4}}, run_numbers{{6}}});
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

// bisectionsForMerge links the gap and retires nothing: 4 and 5 keep the links they had, which `bear_whole_merge`
// retires after it.
void check_bear_merge_collapse_bears_the_gap_and_retires_nothing()
{
    solver_state state = make_linked_square_state();
    layer_links layer;
    std::vector<birth_token> const born = skeleton_solver::detail::bear_merge(
        state, layer, make_ring_arrivals(ring_numbers{{4, 5, 6, 7}}, arrival_numbers{{5, 4}}), node_id{1});
    EXPECT_EQ(list_birth_numbers(born), (std::vector<int>{0}));
    expect_birth_parents(layer, birth_token{0}, clockwise_parent_number{1}, widdershins_parent_number{3});
    expect_birth_source(layer, birth_token{0}, node_id{1});
    expect_birth_links(layer, birth_token{0}, clockwise_number{6}, widdershins_number{7});
    expect_links(state, edge_id{4}, clockwise_number{5}, widdershins_number{7});
    expect_links(state, edge_id{5}, clockwise_number{6}, widdershins_number{4});
    expect_links(state, edge_id{7}, clockwise_number{to_token_number(0)}, widdershins_number{6});
    expect_links(state, edge_id{6}, clockwise_number{7}, widdershins_number{to_token_number(0)});
}

// One run that is the whole ring closes the sub-polygon: nothing is born.
void check_bear_merge_whole_ring_of_two_bears_nothing()
{
    solver_state state = make_linked_square_state();
    link_ring(state, {4, 5});
    expect_nothing_bears(state, make_ring_arrivals(ring_numbers{{4, 5}}, arrival_numbers{{5, 4}}));
    expect_live(state, {4, 5});
}

void check_bear_merge_whole_ring_of_four_bears_nothing()
{
    solver_state state = make_linked_square_state();
    expect_nothing_bears(state, make_ring_arrivals(ring_numbers{{4, 5, 6, 7}}, arrival_numbers{{7, 4, 6, 5}}));
    expect_live(state, {4, 5, 6, 7});
}

// No run at all, as where an arrival is no member of the ring, is no gap.
void check_bear_merge_no_arrival_in_the_ring_bears_nothing()
{
    solver_state state = make_linked_square_state();
    expect_nothing_bears(state, make_ring_arrivals(ring_numbers{{4, 5, 6, 7}}, arrival_numbers{{9}}));
    expect_live(state, {4, 5, 6, 7});
}

// An empty ring has one empty run, from which no gap may be read.
void check_bear_merge_empty_ring_bears_nothing()
{
    solver_state state = make_linked_square_state();
    expect_nothing_bears(state, make_ring_arrivals(ring_numbers{}, arrival_numbers{{4}}));
    expect_live(state, {4, 5, 6, 7});
}

void expect_nothing_bears(solver_state& state, ring_arrivals const& met)
{
    layer_links layer;
    std::vector<birth_token> const born = skeleton_solver::detail::bear_merge(state, layer, met, node_id{0});
    EXPECT_TRUE(born.empty());
    expect_layer_empty(layer);
}

std::vector<int> list_birth_numbers(std::vector<birth_token> const& tokens)
{
    std::vector<int> numbers;
    numbers.reserve(tokens.size());
    std::ranges::transform(tokens, std::back_inserter(numbers), [](birth_token token) { return token.value; });
    return numbers;
}

void expect_birth_source(layer_links const& layer, birth_token birth, node_id source)
{
    ASSERT_LT(static_cast<std::size_t>(birth.value), layer.births.size()) << "birth " << birth.value;
    EXPECT_EQ(layer.births[static_cast<std::size_t>(birth.value)].born.source.value, source.value)
        << "source of birth " << birth.value;
}
}
