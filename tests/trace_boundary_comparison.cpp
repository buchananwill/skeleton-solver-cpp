#include "trace_boundary_comparison.h"

#include "edge_queries.h"
#include "solver_state.h"
#include "step_input.h"
#include "wavefront_link_types.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/strong_value.h>
#include <skeleton_solver/vector2.h>

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <optional>
#include <skeleton_solver_oracle/trace.h>
#include <skeleton_solver_oracle/value_comparison.h>
#include <span>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::interior_edge;
using skeleton_solver::vector2;
using skeleton_solver::detail::birth_token;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_input;
using skeleton_solver::detail::wavefront_links;
using skeleton_solver::detail::wavefront_member;
using skeleton_solver_oracle::detail::compare_each;
using skeleton_solver_oracle::detail::compare_points;
using skeleton_solver_oracle::detail::compare_value;
using skeleton_solver_oracle::detail::difference_place;
using skeleton_solver_oracle::detail::record_difference;

[[nodiscard]] std::string describe_inputs(std::vector<std::vector<edge_id>> const& inputs);
[[nodiscard]] std::string describe_link(std::optional<wavefront_member> link);
template <typename Tag>
[[nodiscard]] std::optional<wavefront_member>
to_member(std::optional<skeleton_solver::strong_value<Tag, edge_id>> neighbour);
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

std::string describe_link(std::optional<wavefront_member> link)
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

template <typename Tag>
std::optional<wavefront_member> to_member(std::optional<skeleton_solver::strong_value<Tag, edge_id>> neighbour)
{
    return neighbour ? std::optional<wavefront_member>{neighbour->value} : std::nullopt;
}

void add_input_differences(std::vector<std::string>& differences, std::span<step_input const> inputs,
                           std::vector<std::vector<edge_id>> const& expected)
{
    std::vector<std::vector<edge_id>> actual;
    std::ranges::transform(inputs, std::back_inserter(actual), &step_input::members);
    if (actual != expected)
    {
        record_difference(differences, difference_place{"inputs"}, describe_inputs(actual), describe_inputs(expected));
    }
}

void add_position_differences(std::vector<std::string>& differences, solver_state const& state,
                              skeleton_solver_oracle::boundary const& expected)
{
    std::vector<vector2> actual;
    std::ranges::transform(state.graph.nodes, std::back_inserter(actual), &skeleton_solver::node::position);
    compare_each<compare_points>(differences, difference_place{"position"}, actual, expected.positions);
}

void add_max_offset_differences(std::vector<std::string>& differences, solver_state const& state,
                                skeleton_solver_oracle::boundary const& expected)
{
    std::vector<interior_edge> const& interiors = state.graph.interior_edges;
    compare_value(differences, difference_place{"max_offset count"}, interiors.size(), expected.max_offsets.size());
    for (std::size_t at = 0; at < (std::min)(interiors.size(), expected.max_offsets.size()); ++at)
    {
        compare_value(differences, difference_place{"max_offset " + std::to_string(interiors[at].edge_id.value)},
                      interiors[at].max_offset, expected.max_offsets[at]);
    }
}

// A trace's flags end at upstream's last accepted edge or beyond it, and an edge past them is not accepted.
void add_accepted_differences(std::vector<std::string>& differences, solver_state const& state,
                              std::vector<bool> const& expected)
{
    if (expected.size() > state.accepted.size())
    {
        record_difference(differences, difference_place{"accepted count"}, std::to_string(state.accepted.size()),
                          std::to_string(expected.size()));
    }
    for (std::size_t at = 0; at < state.accepted.size(); ++at)
    {
        bool const is_accepted = state.accepted[at];
        bool const is_recorded = at < expected.size() && expected[at];
        if (is_accepted != is_recorded)
        {
            record_difference(differences, difference_place{"accepted " + std::to_string(at)},
                              is_accepted ? "yes" : "no", is_recorded ? "yes" : "no");
        }
    }
}

void add_link_differences(std::vector<std::string>& differences, solver_state const& state,
                          skeleton_solver_oracle::boundary const& expected)
{
    std::vector<interior_edge> const& interiors = state.graph.interior_edges;
    compare_value(differences, difference_place{"link count"}, interiors.size(), expected.links.size());
    for (std::size_t at = 0; at < (std::min)(interiors.size(), expected.links.size()); ++at)
    {
        edge_id const id = interiors[at].edge_id;
        wavefront_links const& slots = state.wavefront[skeleton_solver::detail::to_slot(id)];
        skeleton_solver_oracle::wavefront_link const& recorded = expected.links[at];
        std::optional<wavefront_member> const clockwise = to_member(recorded.clockwise);
        if (slots.clockwise.value != clockwise)
        {
            record_difference(differences, difference_place{"link " + std::to_string(id.value) + " clockwise"},
                              describe_link(slots.clockwise.value), describe_link(clockwise));
        }
        std::optional<wavefront_member> const widdershins = to_member(recorded.widdershins);
        if (slots.widdershins.value != widdershins)
        {
            record_difference(differences, difference_place{"link " + std::to_string(id.value) + " widdershins"},
                              describe_link(slots.widdershins.value), describe_link(widdershins));
        }
    }
}
}
