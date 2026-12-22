#include "trace_boundary_comparison.h"

#include "edge_queries.h"
#include "same_bits.h"
#include "solver_state.h"
#include "step_input.h"
#include "wavefront_link_types.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <optional>
#include <skeleton_solver_oracle/trace.h>
#include <span>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::interior_edge;
using skeleton_solver::offset_time;
using skeleton_solver::detail::birth_token;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_input;
using skeleton_solver::detail::wavefront_links;
using skeleton_solver::detail::wavefront_member;

void compare_text(std::vector<std::string>& differences, std::string_view place, std::string const& actual,
                  std::string const& expected);
void compare_number(std::vector<std::string>& differences, std::string_view place, double actual, double expected);
[[nodiscard]] std::string describe_inputs(std::vector<std::vector<edge_id>> const& inputs);
[[nodiscard]] std::string describe_link(std::optional<wavefront_member> const& link);
[[nodiscard]] std::optional<wavefront_member> find_expected_member(std::optional<edge_id> neighbour);
void add_input_differences(std::vector<std::string>& differences, std::span<step_input const> inputs,
                           std::vector<std::vector<edge_id>> const& expected);
void add_position_differences(std::vector<std::string>& differences, solver_state const& state,
                              skeleton_solver_oracle::boundary const& expected);
void add_max_offset_differences(std::vector<std::string>& differences, solver_state const& state,
                                skeleton_solver_oracle::boundary const& expected);
void add_accepted_differences(std::vector<std::string>& differences, solver_state const& state,
                              std::vector<bool> const& expected);
void add_link_differences(std::vector<std::string>& differences, solver_state const& state,
                          skeleton_solver_oracle::boundary const& expected);

std::vector<std::string> find_boundary_differences(solver_state const& state, std::span<step_input const> inputs,
                                                   skeleton_solver_oracle::boundary const& expected)
{
    std::vector<std::string> differences;
    add_input_differences(differences, inputs, expected.inputs);
    add_position_differences(differences, state, expected);
    add_max_offset_differences(differences, state, expected);
    add_accepted_differences(differences, state, expected.accepted);
    add_link_differences(differences, state, expected);
    return differences;
}

void compare_text(std::vector<std::string>& differences, std::string_view place, std::string const& actual,
                  std::string const& expected)
{
    if (actual != expected)
    {
        differences.push_back(std::string{place} + ": " + actual + ", not " + expected);
    }
}

void compare_number(std::vector<std::string>& differences, std::string_view place, double actual, double expected)
{
    testing::AssertionResult const same = have_same_number("actual", "expected", actual, expected);
    if (!same)
    {
        differences.push_back(std::string{place} + ": " + same.message());
    }
}

std::string describe_inputs(std::vector<std::vector<edge_id>> const& inputs)
{
    std::string described;
    for (std::vector<edge_id> const& members : inputs)
    {
        described += "[";
        for (edge_id const member : members)
        {
            described += " " + std::to_string(member.value);
        }
        described += " ]";
    }
    return described;
}

std::string describe_link(std::optional<wavefront_member> const& link)
{
    if (!link)
    {
        return "none";
    }
    if (std::holds_alternative<birth_token>(*link))
    {
        return "token " + std::to_string(std::get<birth_token>(*link).value);
    }
    return "edge " + std::to_string(std::get<edge_id>(*link).value);
}

std::optional<wavefront_member> find_expected_member(std::optional<edge_id> neighbour)
{
    return neighbour ? std::optional<wavefront_member>{*neighbour} : std::nullopt;
}

void add_input_differences(std::vector<std::string>& differences, std::span<step_input const> inputs,
                           std::vector<std::vector<edge_id>> const& expected)
{
    std::vector<std::vector<edge_id>> actual;
    std::ranges::transform(inputs, std::back_inserter(actual), &step_input::members);
    compare_text(differences, "inputs", describe_inputs(actual), describe_inputs(expected));
}

void add_position_differences(std::vector<std::string>& differences, solver_state const& state,
                              skeleton_solver_oracle::boundary const& expected)
{
    std::size_t const count = state.graph.nodes.size();
    compare_text(differences, "position count", std::to_string(count), std::to_string(expected.positions.size()));
    for (std::size_t at = 0; at < (std::min)(count, expected.positions.size()); ++at)
    {
        std::string const place = "position " + std::to_string(at);
        compare_number(differences, place + " x", state.graph.nodes[at].position.x, expected.positions[at].x);
        compare_number(differences, place + " y", state.graph.nodes[at].position.y, expected.positions[at].y);
    }
}

void add_max_offset_differences(std::vector<std::string>& differences, solver_state const& state,
                                skeleton_solver_oracle::boundary const& expected)
{
    std::vector<interior_edge> const& interiors = state.graph.interior_edges;
    compare_text(differences, "max_offset count", std::to_string(interiors.size()),
                 std::to_string(expected.max_offsets.size()));
    for (std::size_t at = 0; at < (std::min)(interiors.size(), expected.max_offsets.size()); ++at)
    {
        std::string const place = "max_offset " + std::to_string(interiors[at].edge_id.value);
        std::optional<offset_time> const actual = interiors[at].max_offset;
        std::optional<offset_time> const recorded = expected.max_offsets[at];
        compare_text(differences, place, actual ? "present" : "absent", recorded ? "present" : "absent");
        if (actual && recorded)
        {
            compare_number(differences, place, actual->value, recorded->value);
        }
    }
}

// A trace's flags end at upstream's last accepted edge or beyond it, and an edge past them is not accepted.
void add_accepted_differences(std::vector<std::string>& differences, solver_state const& state,
                              std::vector<bool> const& expected)
{
    if (expected.size() > state.accepted.size())
    {
        compare_text(differences, "accepted count", std::to_string(state.accepted.size()),
                     std::to_string(expected.size()));
    }
    for (std::size_t at = 0; at < state.accepted.size(); ++at)
    {
        bool const is_recorded = at < expected.size() && expected[at];
        compare_text(differences, "accepted " + std::to_string(at), state.accepted[at] ? "yes" : "no",
                     is_recorded ? "yes" : "no");
    }
}

void add_link_differences(std::vector<std::string>& differences, solver_state const& state,
                          skeleton_solver_oracle::boundary const& expected)
{
    std::vector<interior_edge> const& interiors = state.graph.interior_edges;
    compare_text(differences, "link count", std::to_string(interiors.size()), std::to_string(expected.links.size()));
    for (std::size_t at = 0; at < (std::min)(interiors.size(), expected.links.size()); ++at)
    {
        edge_id const id = interiors[at].edge_id;
        wavefront_links const& slots = state.wavefront[skeleton_solver::detail::to_slot(id)];
        auto const& recorded = expected.links[at];
        std::optional<edge_id> const clockwise =
            recorded.clockwise ? std::optional<edge_id>{recorded.clockwise->value} : std::nullopt;
        std::optional<edge_id> const widdershins =
            recorded.widdershins ? std::optional<edge_id>{recorded.widdershins->value} : std::nullopt;
        std::string const place = "link " + std::to_string(id.value);
        compare_text(differences, place + " clockwise", describe_link(slots.clockwise.value),
                     describe_link(find_expected_member(clockwise)));
        compare_text(differences, place + " widdershins", describe_link(slots.widdershins.value),
                     describe_link(find_expected_member(widdershins)));
    }
}
}
