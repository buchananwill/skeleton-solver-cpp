#include "fp_guard.h"

#include "layer_births.h"

#include "bisection.h"
#include "edge_queries.h"
#include "exterior_graph.h"
#include "layer_link_slots.h"
#include "layer_links.h"
#include "membership.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/strong_value.h"
#include "solver_state.h"
#include "stable_sort.h"
#include "step_failure.h"
#include "wavefront_member.h"

#include <algorithm>
#include <iterator>
#include <map>
#include <optional>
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

using closed_births = strong_value<struct closed_births_tag, std::vector<birth_token>>;
using arc_by_token = std::map<int, int>;

[[nodiscard]] borne_kinds split_borne(std::span<std::vector<birth_token> const> borne);
[[nodiscard]] std::vector<birth_token> find_unborn(std::span<birth_token const> tokens, closed_births const& closed);
[[nodiscard]] bool is_wall_in_a_loop(solver_state const& state, edge_id parent);
[[nodiscard]] bool has_walls_for_parents(solver_state const& state, bisection const& born);
[[nodiscard]] bool are_born_on_walls(solver_state const& state, layer_links const& layer,
                                     std::span<birth_token const> tokens);
[[nodiscard]] arc_by_token measure_arcs(solver_state const& state, layer_links const& layer,
                                        std::span<birth_token const> tokens);
[[nodiscard]] bool precedes_by_arc(layer_links const& layer, arc_by_token const& arcs, birth_token first,
                                   birth_token second);
[[nodiscard]] std::vector<birth_token> find_repeated_births(layer_links const& layer,
                                                            std::span<birth_token const> sorted);
[[nodiscard]] std::vector<birth_token> select_partition_births(solver_state const& state, layer_links const& layer,
                                                               std::span<birth_token const> tokens);
[[nodiscard]] std::vector<edge_id> find_unaccepted(solver_state const& state, std::span<edge_id const> members);
[[nodiscard]] std::optional<step_failure_kind>
bear_listed(solver_state& state, layer_links& layer, std::span<birth_token const> tokens, std::vector<edge_id>& ids);

step_result<layer_births> bear_births(solver_state& state, layer_links& layer, std::span<edge_id const> members,
                                      std::span<std::vector<birth_token> const> borne)
{
    borne_kinds const kinds = split_borne(borne);
    closed_births const closed{find_births_closed_at_one_node(state, layer)};
    std::vector<birth_token> const partition_tokens = find_unborn(kinds.partitions, closed);
    std::vector<birth_token> const collapse_tokens = find_unborn(kinds.collapses, closed);
    bool const are_walled =
        are_born_on_walls(state, layer, partition_tokens) && are_born_on_walls(state, layer, collapse_tokens);
    if (!are_walled)
    {
        return step_failure_kind::broken_wavefront_link;
    }
    std::vector<edge_id> outgoing = find_unaccepted(state, members);
    std::vector<birth_token> const kept = select_partition_births(state, layer, partition_tokens);
    std::vector<edge_id> partition_ids;
    std::optional<step_failure_kind> const partition_failure = bear_listed(state, layer, kept, partition_ids);
    if (partition_failure.has_value())
    {
        return *partition_failure;
    }
    outgoing.insert(outgoing.end(), partition_ids.begin(), partition_ids.end());
    std::optional<step_failure_kind> const collapse_failure = bear_listed(state, layer, collapse_tokens, outgoing);
    if (collapse_failure.has_value())
    {
        return *collapse_failure;
    }
    settle_layer(state, layer);
    return layer_births{.outgoing = std::move(outgoing), .partitions = partition_birth_ids{std::move(partition_ids)}};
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

std::vector<birth_token> find_unborn(std::span<birth_token const> tokens, closed_births const& closed)
{
    std::vector<birth_token> unborn;
    std::ranges::copy_if(tokens, std::back_inserter(unborn),
                         [&closed](birth_token token) { return !contains_value(closed.value, token); });
    return unborn;
}

// A parent that no loop holds is no wall, and upstream refuses to place it.
bool is_wall_in_a_loop(solver_state const& state, edge_id parent)
{
    return find_checked_loop(state.graph, to_exterior_id(parent)).has_value();
}

bool has_walls_for_parents(solver_state const& state, bisection const& born)
{
    return is_wall_in_a_loop(state, born.clockwise_parent.value)
           && is_wall_in_a_loop(state, born.widdershins_parent.value);
}

// A token that names no birth of the layer, or a birth with a parent that is no wall, is a broken link: the births are
// read and measured only after this holds of every one.
bool are_born_on_walls(solver_state const& state, layer_links const& layer, std::span<birth_token const> tokens)
{
    return std::ranges::all_of(tokens, [&state, &layer](birth_token token) {
        return is_known_token(layer, token) && has_walls_for_parents(state, read_born(layer, token));
    });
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
    return read_born(layer, first).clockwise_parent.value.value < read_born(layer, second).clockwise_parent.value.value;
}

// Births of one start are re-reports of one split only where they share its node, so the later of two with one start
// and one source repeats the earlier.
std::vector<birth_token> find_repeated_births(layer_links const& layer, std::span<birth_token const> sorted)
{
    std::map<int, std::set<int>> sources_by_start;
    std::vector<birth_token> repeated;
    for (birth_token const token : sorted)
    {
        bisection const& born = read_born(layer, token);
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
    std::vector<birth_token> const droppable = find_droppable_births(state, layer, find_repeated_births(layer, sorted));
    std::erase_if(sorted, [&droppable](birth_token token) { return contains_value(droppable, token); });
    return sorted;
}

std::vector<edge_id> find_unaccepted(solver_state const& state, std::span<edge_id const> members)
{
    std::vector<edge_id> unaccepted;
    std::ranges::copy_if(members, std::back_inserter(unaccepted),
                         [&state](edge_id member) { return !is_accepted(state, member); });
    return unaccepted;
}

// Each birth is linked where its event left it, the moment it has an id, and its id is appended to `ids`.
std::optional<step_failure_kind> bear_listed(solver_state& state, layer_links& layer,
                                             std::span<birth_token const> tokens, std::vector<edge_id>& ids)
{
    for (birth_token const token : tokens)
    {
        step_result<edge_id> const bisector = bear_bisector(state, read_born(layer, token));
        if (std::holds_alternative<step_failure_kind>(bisector))
        {
            return std::get<step_failure_kind>(bisector);
        }
        edge_id const id = std::get<edge_id>(bisector);
        link_birth(state, layer, token, id);
        ids.push_back(id);
    }
    return std::nullopt;
}
}

#include "fp_guard_end.h"
