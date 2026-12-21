#include "fp_guard.h"

#include "bisection.h"
#include "edge_queries.h"
#include "exterior_graph.h"
#include "layer_link_slots.h"
#include "layer_links.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "solver_state.h"
#include "wavefront_member.h"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <optional>
#include <set>
#include <span>
#include <vector>

namespace skeleton_solver::detail
{
// A ring of pending births from its first, closed on itself where `is_whole`.
struct pending_ring
{
    std::vector<birth_token> members;
    bool is_whole{};
};

struct parent_walls
{
    clockwise_parent_id clockwise;
    widdershins_parent_id widdershins;
};

[[nodiscard]] std::optional<parent_walls> find_parent_walls(solver_state const& state, layer_links const& layer,
                                                            std::optional<wavefront_member> member);
void list_once(std::vector<birth_token>& listed, birth_token token);
void list_all_once(std::vector<birth_token>& listed, std::span<birth_token const> tokens);
void mark_placed(std::set<int>& placed, std::span<birth_token const> tokens);
[[nodiscard]] pending_ring trace_pending_ring(solver_state const& state, layer_links const& layer, birth_token start);
[[nodiscard]] bool are_born_at_one_node(layer_links const& layer, std::span<birth_token const> members);
[[nodiscard]] std::vector<birth_token> find_candidate_run(solver_state const& state, layer_links const& layer,
                                                          birth_token token, std::span<birth_token const> candidates);
[[nodiscard]] bool may_run_go_unborn(solver_state const& state, layer_links const& layer,
                                     std::span<birth_token const> run);

int measure_partition_arc(solver_state const& state, layer_links const& layer, birth_token token)
{
    if (!is_pending_token(layer, token))
    {
        return 0;
    }
    int arc = 0;
    exterior_id parent = to_exterior_id(layer.births[to_birth_slot(token)].born.clockwise_parent.value);
    for (wavefront_member const& member :
         find_layer_orbit(state, layer, wavefront_member{token}, ring_direction::clockwise))
    {
        std::optional<parent_walls> const next = find_parent_walls(state, layer, member);
        if (!next.has_value())
        {
            break;
        }
        exterior_id const next_clockwise = to_exterior_id(next->clockwise.value);
        arc += count_exterior_steps(state.graph, from_wall_id{parent}, to_wall_id{next_clockwise});
        parent = next_clockwise;
    }
    return arc;
}

std::vector<birth_token> find_births_closed_at_one_node(solver_state const& state, layer_links const& layer)
{
    std::vector<birth_token> closed;
    std::set<int> placed;
    for (std::size_t slot = 0; slot < layer.births.size(); ++slot)
    {
        birth_token const token = to_birth_token(slot);
        if (!is_pending_token(layer, token) || placed.contains(token.value))
        {
            continue;
        }
        pending_ring const ring = trace_pending_ring(state, layer, token);
        if (!ring.is_whole)
        {
            placed.insert(token.value);
            continue;
        }
        mark_placed(placed, ring.members);
        if (are_born_at_one_node(layer, ring.members))
        {
            list_all_once(closed, ring.members);
        }
    }
    return closed;
}

std::vector<birth_token> find_droppable_births(solver_state const& state, layer_links const& layer,
                                               std::span<birth_token const> candidates)
{
    std::vector<birth_token> droppable;
    std::vector<birth_token> pending_candidates;
    for (birth_token const& candidate : candidates)
    {
        list_once(is_pending_token(layer, candidate) ? pending_candidates : droppable, candidate);
    }
    std::set<int> placed;
    for (birth_token const& token : pending_candidates)
    {
        if (placed.contains(token.value))
        {
            continue;
        }
        std::vector<birth_token> const run = find_candidate_run(state, layer, token, pending_candidates);
        mark_placed(placed, run);
        if (may_run_go_unborn(state, layer, run))
        {
            list_all_once(droppable, run);
        }
    }
    return droppable;
}

// parentsOf: nothing for a member that is neither a pending birth nor a live bisector.
std::optional<parent_walls> find_parent_walls(solver_state const& state, layer_links const& layer,
                                              std::optional<wavefront_member> member)
{
    if (!member.has_value())
    {
        return std::nullopt;
    }
    std::optional<birth_token> const held = find_held_token(*member);
    if (held.has_value())
    {
        if (!is_pending_token(layer, *held))
        {
            return std::nullopt;
        }
        bisection const& born = layer.births[to_birth_slot(*held)].born;
        return parent_walls{.clockwise = born.clockwise_parent, .widdershins = born.widdershins_parent};
    }
    edge_id const id = std::get<edge_id>(*member);
    if (!is_live_bisector(state, id))
    {
        return std::nullopt;
    }
    interior_edge const& bisector = get_interior_edge(state.graph, id);
    return parent_walls{.clockwise = bisector.clockwise_parent, .widdershins = bisector.widdershins_parent};
}

// The ring a pending birth stands on, as far as the pending births go: whole where it closes back on `start`.
pending_ring trace_pending_ring(solver_state const& state, layer_links const& layer, birth_token start)
{
    pending_ring ring{.members = {start}, .is_whole = true};
    for (wavefront_member const& member :
         find_layer_orbit(state, layer, wavefront_member{start}, ring_direction::clockwise))
    {
        std::optional<birth_token> const held = find_held_token(member);
        bool const is_pending_member = held.has_value() && is_pending_token(layer, *held);
        if (!is_pending_member)
        {
            ring.is_whole = false;
            break;
        }
        ring.members.push_back(*held);
    }
    std::optional<wavefront_member> const after_last = read_neighbour(
        state, layer,
        neighbour_slot{.holder = wavefront_member{ring.members.back()}, .side = ring_direction::clockwise});
    ring.is_whole = ring.is_whole && after_last == std::optional<wavefront_member>{wavefront_member{start}};
    return ring;
}

bool are_born_at_one_node(layer_links const& layer, std::span<birth_token const> members)
{
    std::set<int> sources;
    for (birth_token const& member : members)
    {
        sources.insert(layer.births[to_birth_slot(member)].born.source.value);
    }
    return sources.size() == 1;
}

// The maximal run of candidates through `token`: widdershins to its first, then clockwise to its last.
std::vector<birth_token> find_candidate_run(solver_state const& state, layer_links const& layer, birth_token token,
                                            std::span<birth_token const> candidates)
{
    auto const is_candidate = [candidates](wavefront_member member) {
        std::optional<birth_token> const held = find_held_token(member);
        return held.has_value() && std::ranges::find(candidates, *held) != candidates.end();
    };
    birth_token first = token;
    for (wavefront_member const& previous :
         find_layer_orbit(state, layer, wavefront_member{token}, ring_direction::widdershins))
    {
        if (!is_candidate(previous))
        {
            break;
        }
        first = std::get<birth_token>(previous);
    }
    std::vector<birth_token> run{first};
    for (wavefront_member const& next :
         find_layer_orbit(state, layer, wavefront_member{first}, ring_direction::clockwise))
    {
        if (!is_candidate(next))
        {
            break;
        }
        run.push_back(std::get<birth_token>(next));
    }
    return run;
}

bool may_run_go_unborn(solver_state const& state, layer_links const& layer, std::span<birth_token const> run)
{
    std::optional<parent_walls> const widdershins = find_parent_walls(
        state, layer,
        read_neighbour(state, layer,
                       neighbour_slot{.holder = wavefront_member{run.front()}, .side = ring_direction::widdershins}));
    std::optional<parent_walls> const clockwise = find_parent_walls(
        state, layer,
        read_neighbour(state, layer,
                       neighbour_slot{.holder = wavefront_member{run.back()}, .side = ring_direction::clockwise}));
    bool const is_neighbour_missing = !widdershins.has_value() || !clockwise.has_value();
    return is_neighbour_missing || widdershins->clockwise.value == clockwise->widdershins.value;
}

void list_all_once(std::vector<birth_token>& listed, std::span<birth_token const> tokens)
{
    for (birth_token const& token : tokens)
    {
        list_once(listed, token);
    }
}

void mark_placed(std::set<int>& placed, std::span<birth_token const> tokens)
{
    std::ranges::transform(tokens, std::inserter(placed, placed.end()), [](birth_token token) { return token.value; });
}

void list_once(std::vector<birth_token>& listed, birth_token token)
{
    if (std::ranges::find(listed, token) == listed.end())
    {
        listed.push_back(token);
    }
}
}

#include "fp_guard_end.h"
