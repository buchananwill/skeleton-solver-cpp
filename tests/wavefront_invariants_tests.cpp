#include "edge_queries.h"
#include "finding_lines.h"
#include "solve_stages_builders.h"
#include "solve_stages_checks.h"
#include "solve_stages_link_states.h"
#include "solver_state.h"
#include "step_driver.h"
#include "step_failure.h"
#include "step_input.h"
#include "suites.h"
#include "test_registry.h"
#include "wavefront_invariants.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <functional>
#include <iterator>
#include <string>
#include <vector>

namespace skeleton_solver_tests
{
namespace detail
{
using skeleton_solver::edge_id;
using skeleton_solver::detail::failure_source;
using skeleton_solver::detail::get_interior_edge;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_failure_kind;
using skeleton_solver::detail::step_input;
using skeleton_solver::detail::to_slot;

using inputs_by_number = std::vector<std::vector<int>>;

// A step taken before the boundary, as the driver reports it: its failures, and each one's input by its members.
struct reported_step
{
    std::vector<step_failure_kind> failures;
    inputs_by_number sources;
};

// A breach of W1 to W4 planted in the linked square, the step inputs to check it against, the steps taken before the
// boundary and the findings it causes.
struct breach_row
{
    std::string name;
    std::function<void(solver_state&)> change;
    inputs_by_number inputs;
    std::vector<std::string> expected;
    std::vector<reported_step> earlier_steps{};
};

[[nodiscard]] std::vector<step_input> make_inputs(inputs_by_number const& numbers);
[[nodiscard]] std::vector<failure_source> make_sources(inputs_by_number const& numbers);
[[nodiscard]] std::vector<breach_row> make_breach_rows();
void leave_unchanged(solver_state& state);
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
    std::ranges::transform(numbers, std::back_inserter(inputs), make_step_input);
    return inputs;
}

std::vector<failure_source> make_sources(inputs_by_number const& numbers)
{
    std::vector<failure_source> sources;
    std::ranges::transform(numbers, std::back_inserter(sources),
                           [](std::vector<int> const& members) { return failure_source{make_edge_ids(members)}; });
    return sources;
}

std::vector<breach_row> make_breach_rows()
{
    return {
        {.name = "retired_but_linked",
         .change = [](solver_state& state) { state.accepted[to_slot(edge_id{4})] = true; },
         .inputs = {{5, 6, 7}},
         .expected =
             {"W1: e4 is not live but holds neighbours (cw e5, ws e7)",
              "W1: live e5 has widdershins neighbour e4, which is not live",
              "W1: live e7 has clockwise neighbour e4, which is not live",
              "W4: e5 has widdershins parent 0 but ends no segment of it",
              "W4: segment (e7, e4) of edge 3 does not end on a bisector whose widdershins parent is the edge"}},
        {.name = "clockwise_neighbour_not_live",
         .change = [](solver_state& state) { set_clockwise_edge(state, edge_id{4}, edge_id{1}); },
         .inputs = {{4, 5, 6, 7}},
         .expected = {"W1: live e4 has clockwise neighbour e1, which is not live",
                      "W1: e5's widdershins neighbour e4 has clockwise neighbour e1",
                      "W4: segment (e4, e1) of edge 0 does not end on a bisector whose widdershins parent is the edge",
                      "W4: e5 has widdershins parent 0 but ends no segment of it"}},
        {.name = "widdershins_neighbour_absent",
         .change =
             [](solver_state& state) { set_links(state, edge_id{4}, clockwise_number{5}, widdershins_number{-1}); },
         .inputs = {{4, 5, 6, 7}},
         .expected = {"W1: live e4 has widdershins neighbour none, which is not live",
                      "W1: e7's clockwise neighbour e4 has widdershins neighbour none"}},
        {.name = "clockwise_neighbour_not_reciprocal",
         .change =
             [](solver_state& state) { set_links(state, edge_id{5}, clockwise_number{6}, widdershins_number{7}); },
         .inputs = {{4, 5, 6, 7}},
         .expected = {"W1: e4's clockwise neighbour e5 has widdershins neighbour e7",
                      "W1: e5's widdershins neighbour e7 has clockwise neighbour e4"}},
        {.name = "widdershins_neighbour_not_reciprocal",
         .change =
             [](solver_state& state) { set_links(state, edge_id{7}, clockwise_number{5}, widdershins_number{6}); },
         .inputs = {{4, 5, 6, 7}},
         .expected = {"W1: e4's widdershins neighbour e7 has clockwise neighbour e5",
                      "W1: e7's clockwise neighbour e5 has widdershins neighbour e4",
                      "W2: e7's clockwise parent 3 is not the widdershins parent 0 of its clockwise neighbour e5",
                      "W4: segment (e7, e5) of edge 3 does not end on a bisector whose widdershins parent is the edge",
                      "W4: e4 has widdershins parent 3 but ends no segment of it"}},
        {.name = "parents_disagree",
         .change =
             [](solver_state& state) {
                 get_interior_edge(state.graph, edge_id{4}).clockwise_parent =
                     skeleton_solver::clockwise_parent_id{edge_id{3}};
             },
         .inputs = {{4, 5, 6, 7}},
         .expected =
             {"W2: e4's clockwise parent 3 is not the widdershins parent 0 of its clockwise neighbour e5",
              "W4: e5 has widdershins parent 0 but ends no segment of it",
              "W4: segment (e4, e5) of edge 3 does not end on a bisector whose widdershins parent is the edge"}},
        {.name = "edge_without_a_slot",
         .change = [](solver_state& state) { state.wavefront.resize(to_slot(edge_id{7})); },
         .inputs = {{4, 5, 6, 7}},
         .expected =
             {"W1: e4's widdershins neighbour e7 has clockwise neighbour none",
              "W1: e6's clockwise neighbour e7 has widdershins neighbour none",
              "W1: live e7 has clockwise neighbour none, which is not live",
              "W1: live e7 has widdershins neighbour none, which is not live",
              "W4: segment (e7, none) of edge 3 does not end on a bisector whose widdershins parent is the edge",
              "W4: e4 has widdershins parent 3 but ends no segment of it"}},
        {.name = "input_holds_a_dead_edge",
         .change = leave_unchanged,
         .inputs = {{4, 5, 6, 7, 1}},
         .expected = {"W3: step input 0 holds e1, which is not live"}},
        {.name = "edge_in_two_inputs",
         .change = leave_unchanged,
         .inputs = {{4, 5}, {5, 6, 7}},
         .expected = {"W3: e5 stands in step inputs 0 and 1",
                      "W3: step input 0 holds e4 but not its clockwise neighbour e5",
                      "W3: step input 0 holds e5 but not its clockwise neighbour e6",
                      "W3: step input 1 holds e7 but not its clockwise neighbour e4"}},
        {.name = "neighbour_in_another_input",
         .change = leave_unchanged,
         .inputs = {{4, 6}, {5, 7}},
         .expected = {"W3: step input 0 holds e4 but not its clockwise neighbour e5",
                      "W3: step input 0 holds e6 but not its clockwise neighbour e7",
                      "W3: step input 1 holds e5 but not its clockwise neighbour e6",
                      "W3: step input 1 holds e7 but not its clockwise neighbour e4"}},
        {.name = "live_edge_in_no_input",
         .change = leave_unchanged,
         .inputs = {{4, 5, 6}},
         .expected = {"W3: step input 0 holds e6 but not its clockwise neighbour e7",
                      "W3: live e7 stands in no step input"}},
        {.name = "live_edge_in_no_input_after_named_refusal",
         .change = leave_unchanged,
         .inputs = {{4, 5, 6}},
         .expected = {"W3: step input 0 holds e6 but not its clockwise neighbour e7"},
         .earlier_steps = {{.failures = {step_failure_kind::ring_crosses_itself}, .sources = {{7}}}}},
        {.name = "live_edge_in_no_input_after_unnamed_failure",
         .change = leave_unchanged,
         .inputs = {{4, 5, 6}},
         .expected = {"W3: step input 0 holds e6 but not its clockwise neighbour e7",
                      "W3: live e7 stands in no step input"},
         .earlier_steps = {{.failures = {step_failure_kind::broken_wavefront_link}, .sources = {{7}}}}},
        {.name = "live_edge_lost_beside_named_refusal",
         .change = leave_unchanged,
         .inputs = {{4, 5}},
         .expected = {"W3: step input 0 holds e5 but not its clockwise neighbour e6",
                      "W3: live e7 stands in no step input"},
         .earlier_steps = {{.failures = {step_failure_kind::ring_crosses_itself}, .sources = {{6}}}}},
        {.name = "live_edge_in_no_input_after_named_refusal_and_unnamed_failure",
         .change = leave_unchanged,
         .inputs = {{4, 5}},
         .expected = {"W3: step input 0 holds e5 but not its clockwise neighbour e6",
                      "W3: live e7 stands in no step input"},
         .earlier_steps = {{.failures = {step_failure_kind::ring_crosses_itself,
                                         step_failure_kind::broken_wavefront_link},
                            .sources = {{6}, {7}}}}},
        {.name = "refused_edge_in_no_input_at_a_later_boundary",
         .change = leave_unchanged,
         .inputs = {{4, 5, 6}},
         .expected = {"W3: step input 0 holds e6 but not its clockwise neighbour e7"},
         .earlier_steps = {{.failures = {step_failure_kind::ring_crosses_itself}, .sources = {{7}}},
                           {.failures = {}, .sources = {}}}},
        {.name = "widdershins_neighbour_not_reciprocal_after_named_refusal",
         .change =
             [](solver_state& state) { set_links(state, edge_id{7}, clockwise_number{5}, widdershins_number{6}); },
         .inputs = {{4, 5, 6, 7}},
         .expected = {"W1: e4's widdershins neighbour e7 has clockwise neighbour e5",
                      "W1: e7's clockwise neighbour e5 has widdershins neighbour e4",
                      "W2: e7's clockwise parent 3 is not the widdershins parent 0 of its clockwise neighbour e5",
                      "W4: segment (e7, e5) of edge 3 does not end on a bisector whose widdershins parent is the edge",
                      "W4: e4 has widdershins parent 3 but ends no segment of it"},
         .earlier_steps = {{.failures = {step_failure_kind::ring_crosses_itself}, .sources = {{7}}}}},
        {.name = "segment_off_its_end",
         .change =
             [](solver_state& state) {
                 get_interior_edge(state.graph, edge_id{5}).widdershins_parent =
                     skeleton_solver::widdershins_parent_id{edge_id{2}};
             },
         .inputs = {{4, 5, 6, 7}},
         .expected = {"W2: e4's clockwise parent 0 is not the widdershins parent 2 of its clockwise neighbour e5",
                      "W4: segment (e4, e5) of edge 0 does not end on a bisector whose widdershins parent is the edge",
                      "W4: e5 has widdershins parent 2 but ends no segment of it"}},
        {.name = "two_segments_on_one_bisector",
         .change =
             [](solver_state& state) {
                 get_interior_edge(state.graph, edge_id{6}).clockwise_parent =
                     skeleton_solver::clockwise_parent_id{edge_id{0}};
                 set_clockwise_edge(state, edge_id{6}, edge_id{5});
             },
         .inputs = {{4, 5, 6, 7}},
         .expected = {"W1: e6's clockwise neighbour e5 has widdershins neighbour e4",
                      "W1: e7's widdershins neighbour e6 has clockwise neighbour e5",
                      "W4: two segments of edge 0 end on e5",
                      "W4: e7 has widdershins parent 2 but ends no segment of it"}},
    };
}

void leave_unchanged(solver_state& /*state*/) {}

void check_sound_square()
{
    solver_state const state = make_linked_square_state();
    std::vector<step_input> const inputs = make_inputs({{4, 5, 6, 7}});
    std::vector<std::string> const found = find_wavefront_breaches(state, inputs, {});
    EXPECT_TRUE(found.empty()) << join_findings(found);
}

void check_breach_row(breach_row const& row)
{
    solver_state state = make_linked_square_state();
    row.change(state);
    std::vector<step_input> const inputs = make_inputs(row.inputs);
    std::vector<edge_id> refused;
    for (reported_step const& step : row.earlier_steps)
    {
        add_refused_edges(step.failures, make_sources(step.sources), refused);
    }
    EXPECT_EQ(find_wavefront_breaches(state, inputs, refused), row.expected);
}
}
}
