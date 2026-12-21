#include "edge_queries.h"
#include "solve_stages_link_states.h"
#include "solver_state.h"
#include "step_driver.h"
#include "suites.h"
#include "test_registry.h"
#include "wavefront_invariants.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <functional>
#include <string>
#include <vector>

namespace skeleton_solver_tests
{
namespace detail
{
using skeleton_solver::edge_id;
using skeleton_solver::detail::get_interior_edge;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_input;
using skeleton_solver::detail::to_slot;

using inputs_by_number = std::vector<std::vector<int>>;

// A breach of W1 to W4 planted in the linked square, the step inputs to check it against and the findings it causes.
struct breach_row
{
    std::string name;
    std::function<void(solver_state&)> change;
    inputs_by_number inputs;
    std::vector<std::string> expected;
};

[[nodiscard]] std::vector<step_input> make_inputs(inputs_by_number const& numbers);
[[nodiscard]] std::vector<breach_row> make_breach_rows();
[[nodiscard]] std::string join_breaches(std::vector<std::string> const& found);
void check_sound_square();
void check_breach_row(breach_row const& row);
}

void add_wavefront_invariants_tests()
{
    add_test("skeleton.wavefront_invariants.sound_square_has_no_breach", detail::check_sound_square);
    for (detail::breach_row const& row : detail::make_breach_rows())
    {
        add_test("skeleton.wavefront_invariants.breach_" + row.name, [row] { detail::check_breach_row(row); });
    }
}

namespace detail
{
std::vector<step_input> make_inputs(inputs_by_number const& numbers)
{
    std::vector<step_input> inputs;
    for (std::vector<int> const& members : numbers)
    {
        step_input input;
        for (int const number : members)
        {
            input.members.push_back(edge_id{number});
        }
        inputs.push_back(input);
    }
    return inputs;
}

std::vector<breach_row> make_breach_rows()
{
    return {
        {.name = "retired_but_linked",
         .change = [](solver_state& state) { state.accepted[to_slot(edge_id{4})] = true; },
         .inputs = {{5, 6, 7}},
         .expected = {"W1: e4 is not live but holds neighbours"}},
        {.name = "clockwise_neighbour_not_live",
         .change = [](solver_state& state) { set_clockwise_edge(state, edge_id{4}, edge_id{1}); },
         .inputs = {{4, 5, 6, 7}},
         .expected = {"W1: live e4 has clockwise neighbour e1, which is not live"}},
        {.name = "widdershins_neighbour_absent",
         .change =
             [](solver_state& state) { set_links(state, edge_id{4}, clockwise_number{5}, widdershins_number{-1}); },
         .inputs = {{4, 5, 6, 7}},
         .expected = {"W1: live e4 has widdershins neighbour none, which is not live"}},
        {.name = "clockwise_neighbour_not_reciprocal",
         .change =
             [](solver_state& state) { set_links(state, edge_id{5}, clockwise_number{6}, widdershins_number{7}); },
         .inputs = {{4, 5, 6, 7}},
         .expected = {"W1: e4's clockwise neighbour e5 has widdershins neighbour e7"}},
        {.name = "widdershins_neighbour_not_reciprocal",
         .change =
             [](solver_state& state) { set_links(state, edge_id{7}, clockwise_number{5}, widdershins_number{6}); },
         .inputs = {{4, 5, 6, 7}},
         .expected = {"W1: e4's widdershins neighbour e7 has clockwise neighbour e5"}},
        {.name = "parents_disagree",
         .change =
             [](solver_state& state) {
                 get_interior_edge(state.graph, edge_id{4}).clockwise_parent =
                     skeleton_solver::clockwise_parent_id{edge_id{3}};
             },
         .inputs = {{4, 5, 6, 7}},
         .expected = {"W2: e4's clockwise parent e3 is not the widdershins parent e0 of its clockwise neighbour e5"}},
        {.name = "input_holds_a_dead_edge",
         .change = [](solver_state&) {},
         .inputs = {{4, 5, 6, 7, 1}},
         .expected = {"W3: step input 0 holds e1, which is not live"}},
        {.name = "edge_in_two_inputs",
         .change = [](solver_state&) {},
         .inputs = {{4, 5}, {5, 6, 7}},
         .expected = {"W3: e5 stands in step inputs 0 and 1"}},
        {.name = "neighbour_in_another_input",
         .change = [](solver_state&) {},
         .inputs = {{4, 6}, {5, 7}},
         .expected = {"W3: step input 0 holds e4 but not its clockwise neighbour e5"}},
        {.name = "live_edge_in_no_input",
         .change = [](solver_state&) {},
         .inputs = {{4, 5, 6}},
         .expected = {"W3: live e7 stands in no step input"}},
        {.name = "segment_off_its_end",
         .change =
             [](solver_state& state) {
                 get_interior_edge(state.graph, edge_id{5}).widdershins_parent =
                     skeleton_solver::widdershins_parent_id{edge_id{2}};
             },
         .inputs = {{4, 5, 6, 7}},
         .expected = {"W4: segment (e4, e5) of edge 0 does not end on a bisector whose widdershins parent is the edge",
                      "W4: e5 has widdershins parent 2 but ends no segment of it"}},
    };
}

std::string join_breaches(std::vector<std::string> const& found)
{
    std::string joined;
    for (std::string const& breach : found)
    {
        joined += "\n  " + breach;
    }
    return joined;
}

void check_sound_square()
{
    solver_state const state = make_linked_square_state();
    std::vector<step_input> const inputs = make_inputs({{4, 5, 6, 7}});
    std::vector<std::string> const found = find_wavefront_breaches(state, inputs);
    EXPECT_TRUE(found.empty()) << join_breaches(found);
}

void check_breach_row(breach_row const& row)
{
    solver_state state = make_linked_square_state();
    row.change(state);
    std::vector<step_input> const inputs = make_inputs(row.inputs);
    std::vector<std::string> const found = find_wavefront_breaches(state, inputs);
    for (std::string const& start : row.expected)
    {
        auto const is_start = [&start](std::string const& breach) { return breach.starts_with(start); };
        EXPECT_TRUE(std::ranges::any_of(found, is_start)) << "no breach starts with: " << start << join_breaches(found);
    }
}
}
}
