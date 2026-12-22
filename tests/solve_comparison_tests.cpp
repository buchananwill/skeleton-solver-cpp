#include "case_solve.h"
#include "corpus_read.h"
#include "default_floor.h"
#include "solve_comparison.h"
#include "solve_invariants.h"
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
#include <skeleton_solver_oracle/value_comparison.h>
#include <string>
#include <string_view>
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
using skeleton_solver_oracle::detail::difference_place;

inline constexpr std::string_view pentagon_stem = "cases/single/pentagon_house";

struct recorded_case
{
    skeleton_solver_oracle::case_record record;
    skeleton_solver_oracle::trace trace;
};

struct boundary_row
{
    std::string name;
    std::optional<difference_place> place; // the one line's start
    std::function<void(solver_state&, skeleton_solver_oracle::boundary&)> change;
};

struct trace_row
{
    std::string name;
    difference_place place; // the first line's start
    std::function<void(recorded_case&)> change;
};

[[nodiscard]] std::optional<recorded_case> read_recorded_case(std::string_view stem);
void check_recorded_case(std::string_view stem);
[[nodiscard]] std::vector<edge_id> make_hand_members();
[[nodiscard]] skeleton_solver_oracle::boundary make_hand_boundary();
void check_boundary_row(boundary_row const& row);
void check_trace_row(trace_row const& row);
[[nodiscard]] std::vector<boundary_row> make_boundary_rows();
[[nodiscard]] std::vector<trace_row> make_trace_rows();
}

void add_solve_comparison_tests()
{
    add_test("skeleton.solve_comparison.matches_record.pentagon_house",
             [] { detail::check_recorded_case(detail::pentagon_stem); });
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
std::optional<recorded_case> read_recorded_case(std::string_view stem)
{
    std::optional<skeleton_solver_oracle::case_record> record =
        read_parsed(std::string{stem} + ".case", skeleton_solver_oracle::read_case);
    std::optional<skeleton_solver_oracle::trace> trace =
        read_parsed(std::string{stem} + ".trace", skeleton_solver_oracle::read_trace);
    bool const is_unread = !record || !trace;
    if (is_unread)
    {
        return std::nullopt;
    }
    return recorded_case{.record = std::move(*record), .trace = std::move(*trace)};
}

void check_recorded_case(std::string_view stem)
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

std::vector<edge_id> make_hand_members()
{
    return make_edge_ids({4, 5});
}

// The square's state with the bisectors 4 and 5, which have no offset bound, acceptance or link.
skeleton_solver_oracle::boundary make_hand_boundary()
{
    return skeleton_solver_oracle::boundary{.inputs = {make_hand_members()},
                                            .positions = make_square_outline(),
                                            .max_offsets = {std::nullopt, std::nullopt},
                                            .accepted = {},
                                            .links = {{}, {}}};
}

void check_boundary_row(boundary_row const& row)
{
    solver_state state = make_square_state_with_bisectors(2);
    std::vector<step_input> const inputs{step_input{.members = make_hand_members()}};
    skeleton_solver_oracle::boundary expected = make_hand_boundary();
    row.change(state, expected);
    std::vector<std::string> const found = find_boundary_differences(state, inputs, expected);
    if (!row.place)
    {
        EXPECT_EQ(found, std::vector<std::string>{});
        return;
    }
    ASSERT_EQ(found.size(), 1U) << testing::PrintToString(found);
    EXPECT_TRUE(found.front().starts_with(row.place->value)) << found.front();
}

std::vector<boundary_row> make_boundary_rows()
{
    using boundary = skeleton_solver_oracle::boundary;
    return {
        {.name = "same_state_has_no_line", .place = std::nullopt, .change = [](solver_state&, boundary&) {}},
        {.name = "moved_node",
         .place = difference_place{"position 2 x: "},
         .change = [](solver_state& state, boundary&) { state.graph.nodes[2].position.x += 1; }},
        {.name = "negative_zero_is_not_zero",
         .place = difference_place{"position 0 x: "},
         .change = [](solver_state& state, boundary&) { state.graph.nodes[0].position.x = -0.0; }},
        {.name = "position_count",
         .place = difference_place{"position count: actual 4, expected 3"},
         .change = [](solver_state&, boundary& expected) { expected.positions.pop_back(); }},
        {.name = "offset_bound_appears",
         .place = difference_place{"max_offset 5: actual 1, expected -"},
         .change = [](solver_state& state, boundary&) { state.graph.interior_edges[1].max_offset = offset_time{1}; }},
        {.name = "max_offset_count",
         .place = difference_place{"max_offset count: actual 2, expected 1"},
         .change = [](solver_state&, boundary& expected) { expected.max_offsets.pop_back(); }},
        {.name = "accepted_past_the_flags",
         .place = difference_place{"accepted 3: actual yes, expected no"},
         .change = [](solver_state& state, boundary&) { state.accepted[3] = true; }},
        {.name = "accepted_count",
         .place = difference_place{"accepted count: "},
         .change = [](solver_state& state,
                      boundary& expected) { expected.accepted.assign(state.accepted.size() + 1, false); }},
        {.name = "linked_slot",
         .place = difference_place{"link 4 clockwise: actual edge 5, expected none"},
         .change = [](solver_state& state,
                      boundary&) { state.wavefront[4].clockwise.value = wavefront_member{edge_id{5}}; }},
        {.name = "token_in_a_slot",
         .place = difference_place{"link 5 widdershins: actual token 0, expected none"},
         .change = [](solver_state& state,
                      boundary&) { state.wavefront[5].widdershins.value = wavefront_member{birth_token{0}}; }},
        {.name = "link_count",
         .place = difference_place{"link count: actual 2, expected 1"},
         .change = [](solver_state&, boundary& expected) { expected.links.pop_back(); }},
    };
}

void check_trace_row(trace_row const& row)
{
    std::optional<recorded_case> recorded = read_recorded_case(pentagon_stem);
    if (!recorded)
    {
        return;
    }
    row.change(*recorded);
    skeleton_solver::stepped_solve_outcome const solved = solve_case(recorded->record.input);
    if (std::holds_alternative<skeleton_solver::stepped_solve_result>(solved))
    {
        EXPECT_EQ(find_unsoundness(std::get<skeleton_solver::stepped_solve_result>(solved).result, default_floor),
                  std::vector<std::string>{});
    }
    std::vector<std::string> const found = find_trace_differences(recorded->record.input, recorded->trace);
    ASSERT_FALSE(found.empty());
    EXPECT_TRUE(found.front().starts_with(row.place.value)) << found.front();
}

// pentagon_house's trace has five walls and three boundaries.
std::vector<trace_row> make_trace_rows()
{
    return {
        {.name = "boundary_missing",
         .place = difference_place{"boundary count: actual 3, expected 2"},
         .change = [](recorded_case& recorded) { recorded.trace.boundaries.pop_back(); }},
        {.name = "boundary_extra",
         .place = difference_place{"boundary count: actual 3, expected 4"},
         .change =
             [](recorded_case& recorded) {
                 recorded.trace.boundaries.push_back(
                     skeleton_solver_oracle::boundary{recorded.trace.boundaries.back()});
             }},
        {.name = "exterior_count",
         .place = difference_place{"exterior count: actual 5, expected 6"},
         .change = [](recorded_case& recorded) { recorded.trace.num_exterior_edges = 6; }},
        {.name = "line_names_its_boundary",
         .place = difference_place{"boundary 1: inputs: "},
         .change = [](recorded_case& recorded) { recorded.trace.boundaries.at(1).inputs.push_back({}); }},
        {.name = "refused_input",
         .place = difference_place{"the solve was refused"},
         .change = [](recorded_case& recorded) { recorded.record.input.loops.front().vertices.resize(2); }},
    };
}
}
}
