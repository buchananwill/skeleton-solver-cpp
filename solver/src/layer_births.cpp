#include "fp_guard.h"

#include "layer_births.h"

#include "bisection.h"
#include "edge_queries.h"
#include "layer_link_slots.h"
#include "layer_links.h"
#include "skeleton_solver/element_ids.h"
#include "solver_state.h"
#include "stable_sort.h"
#include "step_failure.h"
#include "wavefront_member.h"

#include <algorithm>
#include <iterator>
#include <map>
#include <set>
#include <span>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver::detail
{
// The tokens of a layer's births, by the kind of event that bore them.
struct borne_kinds
{
    std::vector<birth_token> partitions;
    std::vector<birth_token> collapses;
};

using arc_by_token = std::map<int, int>;

[[nodiscard]] borne_kinds split_borne(std::span<std::vector<birth_token> const> borne);
[[nodiscard]] bool is_listed(std::span<birth_token const> listed, birth_token token);
[[nodiscard]] std::vector<birth_token> find_unborn(std::span<birth_token const> tokens,
                                                   std::span<birth_token const> closed);
[[nodiscard]] arc_by_token measure_arcs(solver_state const& state, layer_links const& layer,
                                        std::span<birth_token const> tokens);
[[nodiscard]] bool precedes_by_arc(layer_links const& layer, arc_by_token const& arcs, birth_token first,
                                   birth_token second);
[[nodiscard]] std::vector<birth_token> find_repeated_births(layer_links const& layer,
                                                            std::span<birth_token const> sorted);
[[nodiscard]] std::vector<birth_token> select_partition_births(solver_state const& state, layer_links const& layer,
                                                               std::span<birth_token const> tokens);
[[nodiscard]] std::vector<edge_id> find_unaccepted(solver_state const& state, std::span<edge_id const> members);
[[nodiscard]] step_result<std::vector<edge_id>> bear_listed(solver_state& state, layer_links& layer,
                                                            std::span<birth_token const> tokens);

step_result<layer_births> bear_births(solver_state& state, layer_links& layer, std::span<edge_id const> members,
                                      std::span<std::vector<birth_token> const> borne)
{
    borne_kinds const kinds = split_borne(borne);
    std::vector<birth_token> const closed = find_births_closed_at_one_node(state, layer);
    std::vector<birth_token> const kept = select_partition_births(state, layer, find_unborn(kinds.partitions, closed));
    std::vector<edge_id> outgoing = find_unaccepted(state, members);
    step_result<std::vector<edge_id>> const partitions = bear_listed(state, layer, kept);
    if (std::holds_alternative<step_failure_kind>(partitions))
    {
        return std::get<step_failure_kind>(partitions);
    }
    auto const& partition_ids = std::get<std::vector<edge_id>>(partitions);
    outgoing.insert(outgoing.end(), partition_ids.begin(), partition_ids.end());
    step_result<std::vector<edge_id>> const collapses = bear_listed(state, layer, find_unborn(kinds.collapses, closed));
    if (std::holds_alternative<step_failure_kind>(collapses))
    {
        return std::get<step_failure_kind>(collapses);
    }
    auto const& collapse_ids = std::get<std::vector<edge_id>>(collapses);
    outgoing.insert(outgoing.end(), collapse_ids.begin(), collapse_ids.end());
    settle_layer(state, layer);
    return layer_births{.outgoing = std::move(outgoing), .partitions = partition_birth_ids{partition_ids}};
}

borne_kinds split_borne(std::span<std::vector<birth_token> const> borne)
{
    borne_kinds kinds;
    for (std::vector<birth_token> const& event_births : borne)
    {
        std::vector<birth_token>& kind = event_births.size() > 1 ? kinds.partitions : kinds.collapses;
        kind.insert(kind.end(), event_births.begin(), event_births.end());
    }
    return kinds;
}

bool is_listed(std::span<birth_token const> listed, birth_token token)
{
    return std::ranges::find(listed, token) != listed.end();
}

std::vector<birth_token> find_unborn(std::span<birth_token const> tokens, std::span<birth_token const> closed)
{
    std::vector<birth_token> unborn;
    std::ranges::copy_if(tokens, std::back_inserter(unborn),
                         [closed](birth_token token) { return !is_listed(closed, token); });
    return unborn;
}

arc_by_token measure_arcs(solver_state const& state, layer_links const& layer, std::span<birth_token const> tokens)
{
    arc_by_token arcs;
    for (birth_token const token : tokens)
    {
        arcs.insert_or_assign(token.value, measure_partition_arc(state, layer, token));
    }
    return arcs;
}

// The arc, then the clockwise parent.
bool precedes_by_arc(layer_links const& layer, arc_by_token const& arcs, birth_token first, birth_token second)
{
    int const first_arc = arcs.at(first.value);
    int const second_arc = arcs.at(second.value);
    if (first_arc != second_arc)
    {
        return first_arc < second_arc;
    }
    return layer.births[to_birth_slot(first)].born.clockwise_parent.value.value
           < layer.births[to_birth_slot(second)].born.clockwise_parent.value.value;
}

// Births of one start are re-reports of one split only where they share its node, so the later of two with one start
// and one source repeats the earlier.
std::vector<birth_token> find_repeated_births(layer_links const& layer, std::span<birth_token const> sorted)
{
    std::map<int, std::set<int>> sources_by_start;
    std::vector<birth_token> repeated;
    for (birth_token const token : sorted)
    {
        bisection const& born = layer.births[to_birth_slot(token)].born;
        std::set<int>& sources = sources_by_start[born.clockwise_parent.value.value];
        if (!sources.insert(born.source.value).second)
        {
            repeated.push_back(token);
        }
    }
    return repeated;
}

// selectPartitionEvents: a re-report goes only where the links agree it is one.
std::vector<birth_token> select_partition_births(solver_state const& state, layer_links const& layer,
                                                 std::span<birth_token const> tokens)
{
    arc_by_token const arcs = measure_arcs(state, layer, tokens);
    std::vector<birth_token> sorted{tokens.begin(), tokens.end()};
    sort_stably(std::span<birth_token>{sorted}, [&layer, &arcs](birth_token first, birth_token second) {
        return precedes_by_arc(layer, arcs, first, second);
    });
    std::vector<birth_token> const repeated = find_repeated_births(layer, sorted);
    if (repeated.empty())
    {
        return sorted;
    }
    std::vector<birth_token> const droppable = find_droppable_births(state, layer, repeated);
    std::erase_if(sorted, [&repeated, &droppable](birth_token token) {
        return is_listed(repeated, token) && is_listed(droppable, token);
    });
    return sorted;
}

std::vector<edge_id> find_unaccepted(solver_state const& state, std::span<edge_id const> members)
{
    std::vector<edge_id> unaccepted;
    std::ranges::copy_if(members, std::back_inserter(unaccepted),
                         [&state](edge_id member) { return !is_accepted(state, member); });
    return unaccepted;
}

// Each birth is linked where its event left it, the moment it has an id.
step_result<std::vector<edge_id>> bear_listed(solver_state& state, layer_links& layer,
                                              std::span<birth_token const> tokens)
{
    std::vector<edge_id> ids;
    for (birth_token const token : tokens)
    {
        bisection const born = layer.births[to_birth_slot(token)].born;
        step_result<edge_id> const bisector = bear_bisector(state, born);
        if (std::holds_alternative<step_failure_kind>(bisector))
        {
            return std::get<step_failure_kind>(bisector);
        }
        edge_id const id = std::get<edge_id>(bisector);
        link_birth(state, layer, token, id);
        ids.push_back(id);
    }
    return ids;
}
}

#include "fp_guard_end.h"
