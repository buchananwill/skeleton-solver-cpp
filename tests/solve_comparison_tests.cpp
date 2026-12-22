#include "case_solve.h"
#include "corpus_read.h"
#include "solve_comparison.h"
#include "solve_invariants.h"
#include "solve_stages_causality_row.h"
#include "solve_stages_checks.h"
#include "solver_state.h"
#include "step_input.h"
#include "suites.h"
#include "test_registry.h"
#include "trace_boundary_comparison.h"
#include "wavefront_link_types.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/stepped_solve_result.h>

#include <gtest/gtest.h>

#include <functional>
#include <optional>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/outcome_comparison.h>
#include <skeleton_solver_oracle/trace.h>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver_tests
{
namespace detail
{
using skeleton_solver::edge_id;
using skeleton_solver::offset_time;
using skeleton_solver::detail::birth_token;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_input;
using skeleton_solver::detail::wavefront_member;

struct recorded_case
{
    skeleton_solver_oracle::case_record record;
    skeleton_solver_oracle::trace trace;
};

struct boundary_row
{
    std::string name;
    std::string place; // the one line's start; empty: no line
    std::function<void(solver_state&)> change;
};

struct trace_row
{
    std::string name;
    std::string place; // the first line's start
    std::function<void(skeleton_solver_oracle::trace&)> change;
};

[[nodiscard]] std::optional<recorded_case> read_recorded_case(std::string const& stem);
void check_recorded_case(std::string const& stem);
[[nodiscard]] skeleton_solver_oracle::boundary make_hand_boundary();
void check_boundary_row(boundary_row const& row);
void check_trace_row(trace_row const& row);
[[nodiscard]] std::vector<boundary_row> make_boundary_rows();
[[nodiscard]] std::vector<trace_row> make_trace_rows();
}

void add_solve_comparison_tests()
{
    add_test("skeleton.solve_comparison.matches_record.pentagon_house",
             [] { detail::check_recorded_case("cases/single/pentagon_house"); });
    add_test("skeleton.solve_comparison.matches_record.square_alternating_edge_weights",
             [] { detail::check_recorded_case("cases/weighted/weighted_square_alternating_edge_weights"); });
    for (detail::boundary_row const& row : detail::make_boundary_rows())
    {
        add_test("skeleton.solve_comparison.boundary." + row.name, [row] { detail::check_boundary_row(row); });
    }
    for (detail::trace_row const& row : detail::make_trace_rows())
    {
        add_test("skeleton.solve_comparison.trace." + row.name, [row] { detail::check_trace_row(row); });
    }
}

namespace detail
{
std::optional<recorded_case> read_recorded_case(std::string const& stem)
{
    std::optional<skeleton_solver_oracle::case_record> record =
        read_parsed(stem + ".case", skeleton_solver_oracle::read_case);
    std::optional<skeleton_solver_oracle::trace> trace =
        read_parsed(stem + ".trace", skeleton_solver_oracle::read_trace);
    if (!record || !trace)
    {
        return std::nullopt;
    }
    return recorded_case{.record = std::move(*record), .trace = std::move(*trace)};
}

void check_recorded_case(std::string const& stem)
{
    std::optional<recorded_case> const recorded = read_recorded_case(stem);
    if (!recorded)
    {
        return;
    }
    skeleton_solver::stepped_solve_outcome const solved = solve_case(recorded->record.input);
    EXPECT_EQ(skeleton_solver_oracle::find_outcome_differences(solved, recorded->record), std::vector<std::string>{});
    ASSERT_TRUE(std::holds_alternative<skeleton_solver::stepped_solve_result>(solved));
    EXPECT_EQ(find_unsoundness(std::get<skeleton_solver::stepped_solve_result>(solved).result, default_floor),
              std::vector<std::string>{});
    EXPECT_EQ(find_trace_differences(recorded->record.input, recorded->trace), std::vector<std::string>{});
}

// The square's state with the bisectors 4 and 5, which have no offset bound, acceptance or link.
skeleton_solver_oracle::boundary make_hand_boundary()
{
    return skeleton_solver_oracle::boundary{.inputs = {make_edge_ids({4, 5})},
                                            .positions = make_square_outline(),
                                            .max_offsets = {std::nullopt, std::nullopt},
                                            .accepted = {},
                                            .links = {{}, {}}};
}

void check_boundary_row(boundary_row const& row)
{
    solver_state state = make_square_state_with_bisectors(2);
    std::vector<step_input> const inputs{step_input{.members = make_edge_ids({4, 5})}};
    row.change(state);
    std::vector<std::string> const found = find_boundary_differences(state, inputs, make_hand_boundary());
    if (row.place.empty())
    {
        EXPECT_EQ(found, std::vector<std::string>{});
        return;
    }
    ASSERT_EQ(found.size(), 1U) << testing::PrintToString(found);
    EXPECT_TRUE(found.front().starts_with(row.place)) << found.front();
}

std::vector<boundary_row> make_boundary_rows()
{
    return {
        {.name = "same_state_has_no_line", .place = "", .change = [](solver_state&) {}},
        {.name = "moved_node",
         .place = "position 2 x: ",
         .change = [](solver_state& state) { state.graph.nodes[2].position.x += 1; }},
        {.name = "negative_zero_is_not_zero",
         .place = "position 0 x: ",
         .change = [](solver_state& state) { state.graph.nodes[0].position.x = -0.0; }},
        {.name = "offset_bound_appears",
         .place = "max_offset 5: present, not absent",
         .change = [](solver_state& state) { state.graph.interior_edges[1].max_offset = offset_time{1}; }},
        {.name = "accepted_past_the_flags",
         .place = "accepted 3: yes, not no",
         .change = [](solver_state& state) { state.accepted[3] = true; }},
        {.name = "linked_slot",
         .place = "link 4 clockwise: edge 5, not none",
         .change = [](solver_state& state) { state.wavefront[4].clockwise.value = wavefront_member{edge_id{5}}; }},
        {.name = "token_in_a_slot",
         .place = "link 5 widdershins: token 0, not none",
         .change =
             [](solver_state& state) { state.wavefront[5].widdershins.value = wavefront_member{birth_token{0}}; }},
    };
}

void check_trace_row(trace_row const& row)
{
    std::optional<recorded_case> recorded = read_recorded_case("cases/single/pentagon_house");
    if (!recorded)
    {
        return;
    }
    row.change(recorded->trace);
    std::vector<std::string> const found = find_trace_differences(recorded->record.input, recorded->trace);
    ASSERT_FALSE(found.empty());
    EXPECT_TRUE(found.front().starts_with(row.place)) << found.front();
}

// pentagon_house's trace has five walls and three boundaries.
std::vector<trace_row> make_trace_rows()
{
    return {
        {.name = "boundary_missing",
         .place = "boundary count: 3, not 2",
         .change = [](skeleton_solver_oracle::trace& expected) { expected.boundaries.pop_back(); }},
        {.name = "boundary_extra",
         .place = "boundary count: 3, not 4",
         .change =
             [](skeleton_solver_oracle::trace& expected) {
                 expected.boundaries.push_back(skeleton_solver_oracle::boundary{expected.boundaries.back()});
             }},
        {.name = "exterior_count",
         .place = "exterior count: 5, not 6",
         .change = [](skeleton_solver_oracle::trace& expected) { expected.num_exterior_edges = 6; }},
        {.name = "line_names_its_boundary",
         .place = "boundary 1: inputs: ",
         .change = [](skeleton_solver_oracle::trace& expected) { expected.boundaries.at(1).inputs.push_back({}); }},
    };
}
}
}
