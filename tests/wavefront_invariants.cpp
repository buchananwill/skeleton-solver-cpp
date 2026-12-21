#include "wavefront_invariants.h"

#include "edge_queries.h"
#include "solver_state.h"
#include "step_driver.h"
#include "wavefront_link_types.h"
#include "wavefront_links.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>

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
using skeleton_solver::detail::birth_token;
using skeleton_solver::detail::find_linked_segments;
using skeleton_solver::detail::get_interior_edge;
using skeleton_solver::detail::is_live_bisector;
using skeleton_solver::detail::linked_segment;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_input;
using skeleton_solver::detail::to_slot;
using skeleton_solver::detail::wavefront_links;
using skeleton_solver::detail::wavefront_member;

using neighbour_link = std::optional<wavefront_member>;
using input_places = std::map<int, std::size_t>; // an edge id, to the step input that last held it

// A step input's member, and the input.
struct placed_member
{
    std::size_t input{};
    edge_id id;
};

[[nodiscard]] std::string spell_edge(edge_id id);
[[nodiscard]] std::string spell_link(neighbour_link held);
[[nodiscard]] wavefront_links read_links(solver_state const& state, edge_id id);
[[nodiscard]] std::optional<edge_id> find_live_neighbour(solver_state const& state, neighbour_link held);
[[nodiscard]] bool is_link_to_edge(neighbour_link held, edge_id id);
[[nodiscard]] std::vector<placed_member> place_members(std::span<step_input const> inputs);
void add_neighbour_breaches(solver_state const& state, interior_edge const& bisector, std::vector<std::string>& found);
void add_clockwise_breaches(solver_state const& state, interior_edge const& bisector, std::vector<std::string>& found);
void add_widdershins_breaches(solver_state const& state, interior_edge const& bisector,
                              std::vector<std::string>& found);
[[nodiscard]] input_places add_membership_breaches(solver_state const& state, std::vector<placed_member> const& placed,
                                                   std::vector<std::string>& found);
void add_clockwise_input_breaches(solver_state const& state, std::vector<placed_member> const& placed,
                                  input_places const& places, std::vector<std::string>& found);
void add_unplaced_breaches(solver_state const& state, input_places const& places, std::vector<std::string>& found);
void add_wall_segment_breaches(solver_state const& state, exterior_id wall, std::vector<std::string>& found);
}

std::vector<std::string> find_wavefront_breaches(detail::solver_state const& state,
                                                 std::span<detail::step_input const> inputs)
{
    std::vector<std::string> found;
    for (detail::interior_edge const& bisector : state.graph.interior_edges)
    {
        detail::add_neighbour_breaches(state, bisector, found);
    }
    std::vector<detail::placed_member> const placed = detail::place_members(inputs);
    detail::input_places const places = detail::add_membership_breaches(state, placed, found);
    detail::add_clockwise_input_breaches(state, placed, places, found);
    detail::add_unplaced_breaches(state, places, found);
    for (int wall = 0; wall < state.graph.num_exterior_nodes; ++wall)
    {
        detail::add_wall_segment_breaches(state, skeleton_solver::exterior_id{wall}, found);
    }
    return found;
}

namespace detail
{
std::string spell_edge(edge_id id)
{
    return "e" + std::to_string(id.value);
}

std::string spell_link(neighbour_link held)
{
    if (!held)
    {
        return "none";
    }
    if (std::holds_alternative<edge_id>(*held))
    {
        return spell_edge(std::get<edge_id>(*held));
    }
    return "t" + std::to_string(std::get<birth_token>(*held).value);
}

wavefront_links read_links(solver_state const& state, edge_id id)
{
    std::size_t const slot = to_slot(id);
    return slot < state.wavefront.size() ? state.wavefront[slot] : wavefront_links{};
}

std::optional<edge_id> find_live_neighbour(solver_state const& state, neighbour_link held)
{
    if (held && std::holds_alternative<edge_id>(*held) && is_live_bisector(state, std::get<edge_id>(*held)))
    {
        return std::get<edge_id>(*held);
    }
    return std::nullopt;
}

bool is_link_to_edge(neighbour_link held, edge_id id)
{
    return held && *held == wavefront_member{id};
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
    wavefront_links const links = read_links(state, bisector.edge_id);
    if (is_live_bisector(state, bisector.edge_id))
    {
        add_clockwise_breaches(state, bisector, found);
        add_widdershins_breaches(state, bisector, found);
    }
    else if (links.clockwise.value || links.widdershins.value)
    {
        found.push_back("W1: " + spell_edge(bisector.edge_id) + " is not live but holds neighbours (cw "
                        + spell_link(links.clockwise.value) + ", ws " + spell_link(links.widdershins.value) + ")");
    }
}

void add_clockwise_breaches(solver_state const& state, interior_edge const& bisector, std::vector<std::string>& found)
{
    edge_id const id = bisector.edge_id;
    neighbour_link const held = read_links(state, id).clockwise.value;
    std::optional<edge_id> const neighbour = find_live_neighbour(state, held);
    if (!neighbour)
    {
        found.push_back("W1: live " + spell_edge(id) + " has clockwise neighbour " + spell_link(held)
                        + ", which is not live");
        return;
    }
    neighbour_link const back = read_links(state, *neighbour).widdershins.value;
    if (!is_link_to_edge(back, id))
    {
        found.push_back("W1: " + spell_edge(id) + "'s clockwise neighbour " + spell_edge(*neighbour)
                        + " has widdershins neighbour " + spell_link(back));
    }
    interior_edge const& across = get_interior_edge(state.graph, *neighbour);
    if (bisector.clockwise_parent.value != across.widdershins_parent.value)
    {
        found.push_back("W2: " + spell_edge(id) + "'s clockwise parent " + spell_edge(bisector.clockwise_parent.value)
                        + " is not the widdershins parent " + spell_edge(across.widdershins_parent.value)
                        + " of its clockwise neighbour " + spell_edge(*neighbour));
    }
}

void add_widdershins_breaches(solver_state const& state, interior_edge const& bisector, std::vector<std::string>& found)
{
    edge_id const id = bisector.edge_id;
    neighbour_link const held = read_links(state, id).widdershins.value;
    std::optional<edge_id> const neighbour = find_live_neighbour(state, held);
    if (!neighbour)
    {
        found.push_back("W1: live " + spell_edge(id) + " has widdershins neighbour " + spell_link(held)
                        + ", which is not live");
        return;
    }
    neighbour_link const back = read_links(state, *neighbour).clockwise.value;
    if (!is_link_to_edge(back, id))
    {
        found.push_back("W1: " + spell_edge(id) + "'s widdershins neighbour " + spell_edge(*neighbour)
                        + " has clockwise neighbour " + spell_link(back));
    }
}

input_places add_membership_breaches(solver_state const& state, std::vector<placed_member> const& placed,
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
            find_live_neighbour(state, read_links(state, member.id).clockwise.value);
        bool const is_apart = neighbour && is_live_bisector(state, member.id)
                              && (!places.contains(neighbour->value) || places.at(neighbour->value) != member.input);
        if (is_apart)
        {
            found.push_back("W3: step input " + std::to_string(member.input) + " holds " + spell_edge(member.id)
                            + " but not its clockwise neighbour " + spell_edge(*neighbour));
        }
    }
}

void add_unplaced_breaches(solver_state const& state, input_places const& places, std::vector<std::string>& found)
{
    for (interior_edge const& bisector : state.graph.interior_edges)
    {
        if (is_live_bisector(state, bisector.edge_id) && !places.contains(bisector.edge_id.value))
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
        if (is_live_bisector(state, bisector.edge_id) && bisector.widdershins_parent.value.value == wall.value)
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
        }
        else if (reached.contains(std::get<edge_id>(*to).value))
        {
            found.push_back("W4: two segments of edge " + std::to_string(wall.value) + " end on " + spell_link(to));
        }
        if (is_end)
        {
            reached.insert(std::get<edge_id>(*to).value);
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
