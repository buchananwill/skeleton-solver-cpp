#include "wavefront_invariants.h"

#include "edge_queries.h"
#include "exterior_graph.h"
#include "finding_lines.h"
#include "membership.h"
#include "solver_state.h"
#include "step_driver.h"
#include "step_failure.h"
#include "step_input.h"
#include "stored_links.h"
#include "wavefront_link_types.h"
#include "wavefront_links.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <map>
#include <optional>
#include <set>
#include <span>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_tests
{
namespace detail
{
using skeleton_solver::edge_id;
using skeleton_solver::exterior_id;
using skeleton_solver::interior_edge;
using skeleton_solver::detail::contains_value;
using skeleton_solver::detail::find_linked_segments;
using skeleton_solver::detail::get_interior_edge;
using skeleton_solver::detail::is_link_to;
using skeleton_solver::detail::is_live_bisector;
using skeleton_solver::detail::linked_segment;
using skeleton_solver::detail::read_stored_link;
using skeleton_solver::detail::ring_direction;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_input;
using skeleton_solver::detail::to_edge_id;
using skeleton_solver::detail::wavefront_member;

using neighbour_link = std::optional<wavefront_member>;
using input_places = std::map<int, std::size_t>; // an edge id, to the step input that last held it

struct placed_member
{
    std::size_t input{};
    edge_id id;
};

[[nodiscard]] std::optional<edge_id> find_live_neighbour(solver_state const& state, neighbour_link held);
[[nodiscard]] std::vector<placed_member> place_members(std::span<step_input const> inputs);
void add_neighbour_breaches(solver_state const& state, interior_edge const& bisector, std::vector<std::string>& found);
void add_link_breaches(solver_state const& state, edge_id id, ring_direction side, std::vector<std::string>& found);
void add_parent_breaches(solver_state const& state, interior_edge const& bisector, std::vector<std::string>& found);
[[nodiscard]] std::string spell_side(ring_direction side);
[[nodiscard]] input_places place_and_check_members(solver_state const& state, std::vector<placed_member> const& placed,
                                                   std::vector<std::string>& found);
void add_clockwise_input_breaches(solver_state const& state, std::vector<placed_member> const& placed,
                                  input_places const& places, std::vector<std::string>& found);
void add_unplaced_breaches(solver_state const& state, input_places const& places, std::span<edge_id const> refused,
                           std::vector<std::string>& found);
void add_wall_segment_breaches(solver_state const& state, exterior_id wall, std::vector<std::string>& found);
}

void add_refused_members(std::span<skeleton_solver::detail::step_failure_kind const> failures,
                         std::span<skeleton_solver::detail::failure_source const> sources,
                         std::vector<skeleton_solver::edge_id>& refused)
{
    ASSERT_EQ(failures.size(), sources.size()) << "a source for each failure";
    for (std::size_t index = 0; index < failures.size(); ++index)
    {
        if (skeleton_solver::detail::find_refusal_diagnostic(failures[index]))
        {
            refused.insert(refused.end(), sources[index].members.begin(), sources[index].members.end());
        }
    }
}

std::vector<std::string> find_wavefront_breaches(skeleton_solver::detail::solver_state const& state,
                                                 std::span<skeleton_solver::detail::step_input const> inputs,
                                                 std::span<skeleton_solver::edge_id const> refused)
{
    std::vector<std::string> found;
    for (skeleton_solver::interior_edge const& bisector : state.graph.interior_edges)
    {
        detail::add_neighbour_breaches(state, bisector, found);
    }
    std::vector<detail::placed_member> const placed = detail::place_members(inputs);
    detail::input_places const places = detail::place_and_check_members(state, placed, found);
    detail::add_clockwise_input_breaches(state, placed, places, found);
    detail::add_unplaced_breaches(state, places, refused, found);
    for (int wall = 0; wall < state.graph.num_exterior_nodes; ++wall)
    {
        detail::add_wall_segment_breaches(state, skeleton_solver::exterior_id{wall}, found);
    }
    return found;
}

namespace detail
{
std::optional<edge_id> find_live_neighbour(solver_state const& state, neighbour_link held)
{
    if (held && std::holds_alternative<edge_id>(*held) && is_live_bisector(state, std::get<edge_id>(*held)))
    {
        return std::get<edge_id>(*held);
    }
    return std::nullopt;
}

std::vector<placed_member> place_members(std::span<step_input const> inputs)
{
    std::vector<placed_member> placed;
    for (std::size_t input = 0; input < inputs.size(); ++input)
    {
        for (edge_id const id : inputs[input].members)
        {
            placed.push_back(placed_member{.input = input, .id = id});
        }
    }
    return placed;
}

void add_neighbour_breaches(solver_state const& state, interior_edge const& bisector, std::vector<std::string>& found)
{
    edge_id const id = bisector.edge_id;
    if (is_live_bisector(state, id))
    {
        add_link_breaches(state, id, ring_direction::clockwise, found);
        add_parent_breaches(state, bisector, found);
        add_link_breaches(state, id, ring_direction::widdershins, found);
        return;
    }
    neighbour_link const clockwise = read_stored_link(state, id, ring_direction::clockwise);
    neighbour_link const widdershins = read_stored_link(state, id, ring_direction::widdershins);
    if (clockwise || widdershins)
    {
        found.push_back("W1: " + spell_edge(id) + " is not live but holds neighbours (cw " + spell_link(clockwise)
                        + ", ws " + spell_link(widdershins) + ")");
    }
}

void add_link_breaches(solver_state const& state, edge_id id, ring_direction side, std::vector<std::string>& found)
{
    ring_direction const opposite =
        side == ring_direction::clockwise ? ring_direction::widdershins : ring_direction::clockwise;
    neighbour_link const held = read_stored_link(state, id, side);
    std::optional<edge_id> const neighbour = find_live_neighbour(state, held);
    if (!neighbour)
    {
        found.push_back("W1: live " + spell_edge(id) + " has " + spell_side(side) + " neighbour " + spell_link(held)
                        + ", which is not live");
        return;
    }
    neighbour_link const back = read_stored_link(state, *neighbour, opposite);
    if (!is_link_to(back, id))
    {
        found.push_back("W1: " + spell_edge(id) + "'s " + spell_side(side) + " neighbour " + spell_edge(*neighbour)
                        + " has " + spell_side(opposite) + " neighbour " + spell_link(back));
    }
}

void add_parent_breaches(solver_state const& state, interior_edge const& bisector, std::vector<std::string>& found)
{
    std::optional<edge_id> const neighbour =
        find_live_neighbour(state, read_stored_link(state, bisector.edge_id, ring_direction::clockwise));
    if (!neighbour)
    {
        return;
    }
    edge_id const own = bisector.clockwise_parent.value;
    edge_id const across = get_interior_edge(state.graph, *neighbour).widdershins_parent.value;
    if (own != across)
    {
        found.push_back("W2: " + spell_edge(bisector.edge_id) + "'s clockwise parent " + std::to_string(own.value)
                        + " is not the widdershins parent " + std::to_string(across.value)
                        + " of its clockwise neighbour " + spell_edge(*neighbour));
    }
}

std::string spell_side(ring_direction side)
{
    return side == ring_direction::clockwise ? "clockwise" : "widdershins";
}

input_places place_and_check_members(solver_state const& state, std::vector<placed_member> const& placed,
                                     std::vector<std::string>& found)
{
    input_places places;
    for (placed_member const& member : placed)
    {
        if (!is_live_bisector(state, member.id))
        {
            found.push_back("W3: step input " + std::to_string(member.input) + " holds " + spell_edge(member.id)
                            + ", which is not live");
        }
        auto const other = places.find(member.id.value);
        if (other != places.end())
        {
            found.push_back("W3: " + spell_edge(member.id) + " stands in step inputs " + std::to_string(other->second)
                            + " and " + std::to_string(member.input));
        }
        places[member.id.value] = member.input;
    }
    return places;
}

void add_clockwise_input_breaches(solver_state const& state, std::vector<placed_member> const& placed,
                                  input_places const& places, std::vector<std::string>& found)
{
    for (placed_member const& member : placed)
    {
        std::optional<edge_id> const neighbour =
            find_live_neighbour(state, read_stored_link(state, member.id, ring_direction::clockwise));
        bool const is_apart = neighbour && is_live_bisector(state, member.id)
                              && (!places.contains(neighbour->value) || places.at(neighbour->value) != member.input);
        if (is_apart)
        {
            found.push_back("W3: step input " + std::to_string(member.input) + " holds " + spell_edge(member.id)
                            + " but not its clockwise neighbour " + spell_edge(*neighbour));
        }
    }
}

void add_unplaced_breaches(solver_state const& state, input_places const& places, std::span<edge_id const> refused,
                           std::vector<std::string>& found)
{
    for (interior_edge const& bisector : state.graph.interior_edges)
    {
        bool const is_unplaced = is_live_bisector(state, bisector.edge_id) && !places.contains(bisector.edge_id.value)
                                 && !contains_value(refused, bisector.edge_id);
        if (is_unplaced)
        {
            found.push_back("W3: live " + spell_edge(bisector.edge_id) + " stands in no step input");
        }
    }
}

void add_wall_segment_breaches(solver_state const& state, exterior_id wall, std::vector<std::string>& found)
{
    std::set<int> ends;
    for (interior_edge const& bisector : state.graph.interior_edges)
    {
        if (is_live_bisector(state, bisector.edge_id) && bisector.widdershins_parent.value == to_edge_id(wall))
        {
            ends.insert(bisector.edge_id.value);
        }
    }
    std::set<int> reached;
    for (linked_segment const& segment : find_linked_segments(state, wall))
    {
        neighbour_link const to = segment.to.value;
        bool const is_end = to && std::holds_alternative<edge_id>(*to) && ends.contains(std::get<edge_id>(*to).value);
        if (!is_end)
        {
            found.push_back("W4: segment (" + spell_edge(segment.from.value) + ", " + spell_link(to) + ") of edge "
                            + std::to_string(wall.value)
                            + " does not end on a bisector whose widdershins parent is the edge");
            continue;
        }
        if (!reached.insert(std::get<edge_id>(*to).value).second)
        {
            found.push_back("W4: two segments of edge " + std::to_string(wall.value) + " end on " + spell_link(to));
        }
    }
    for (int const end : ends)
    {
        if (!reached.contains(end))
        {
            found.push_back("W4: " + spell_edge(edge_id{end}) + " has widdershins parent " + std::to_string(wall.value)
                            + " but ends no segment of it");
        }
    }
}
}
}
