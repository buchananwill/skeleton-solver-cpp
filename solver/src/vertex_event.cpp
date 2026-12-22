#include "fp_guard.h"

#include "vertex_event.h"

#include "bisection.h"
#include "edge_queries.h"
#include "layer_links.h"
#include "ring.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "solver_state.h"
#include "wavefront_links.h"
#include "wavefront_member.h"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <iterator>
#include <span>
#include <utility>
#include <vector>

namespace skeleton_solver::detail
{
[[nodiscard]] std::vector<bool> flag_members(wavefront_ring const& ring, std::span<edge_id const> members);
[[nodiscard]] merge_run read_run(wavefront_ring const& ring, std::vector<bool> const& is_member, std::size_t start);
[[nodiscard]] merge_gap make_merge_gap(graph const& solved, std::span<merge_run const> runs, std::size_t index);
[[nodiscard]] bool is_ring_consumed(std::span<merge_run const> runs, wavefront_ring const& ring);

std::vector<merge_run> find_contiguous_runs(wavefront_ring const& ring, std::span<edge_id const> members)
{
    std::vector<bool> const is_member = flag_members(ring, members);
    if (std::ranges::all_of(is_member, std::identity{}))
    {
        return {merge_run{ring.value}};
    }
    ring_size const count{ring.value.size()};
    std::vector<merge_run> runs;
    for (std::size_t index = 0; index < count.value; ++index)
    {
        bool const is_run_start = is_member[index] && !is_member[get_previous_index(index, count)];
        if (is_run_start)
        {
            runs.push_back(read_run(ring, is_member, index));
        }
    }
    return runs;
}

std::vector<merge_gap> make_merge_gaps(graph const& solved, std::span<merge_run const> runs)
{
    std::vector<merge_gap> gaps;
    for (std::size_t index = 0; index < runs.size(); ++index)
    {
        gaps.push_back(make_merge_gap(solved, runs, index));
    }
    return gaps;
}

std::vector<birth_token> bear_gaps(solver_state& state, layer_links& layer, std::span<merge_gap const> gaps,
                                   node_id source)
{
    std::vector<birth_token> born;
    for (merge_gap const gap : gaps)
    {
        bisection const params{
            .clockwise_parent = gap.clockwise_wall, .widdershins_parent = gap.widdershins_wall, .source = source};
        born.push_back(link_merge_gap(state, layer, gap, params));
    }
    return born;
}

std::vector<birth_token> bear_merge(solver_state& state, layer_links& layer, ring_arrivals const& met, node_id source)
{
    std::vector<merge_run> const runs = find_contiguous_runs(met.ring, met.arrivals.value);
    std::vector<birth_token> born = is_ring_consumed(runs, met.ring)
                                        ? std::vector<birth_token>{}
                                        : bear_gaps(state, layer, make_merge_gaps(state.graph, runs), source);
    retire_bisectors(state, met.arrivals.value);
    return born;
}

std::vector<bool> flag_members(wavefront_ring const& ring, std::span<edge_id const> members)
{
    std::vector<bool> flags;
    std::ranges::transform(ring.value, std::back_inserter(flags),
                           [members](edge_id edge) { return std::ranges::find(members, edge) != members.end(); });
    return flags;
}

merge_run read_run(wavefront_ring const& ring, std::vector<bool> const& is_member, std::size_t start)
{
    ring_size const count{ring.value.size()};
    std::vector<edge_id> run;
    for (std::size_t cursor = start; is_member[cursor]; cursor = get_next_index(cursor, count))
    {
        run.push_back(ring.value[cursor]);
    }
    return merge_run{std::move(run)};
}

merge_gap make_merge_gap(graph const& solved, std::span<merge_run const> runs, std::size_t index)
{
    edge_id const last = runs[index].value.back();
    edge_id const first = runs[get_next_index(index, ring_size{runs.size()})].value.front();
    return merge_gap{.last_arrival = last_arrival_id{last},
                     .first_departure = first_departure_id{first},
                     .clockwise_wall = get_interior_edge(solved, last).clockwise_parent,
                     .widdershins_wall = get_interior_edge(solved, first).widdershins_parent};
}

// No run, or one run that is the whole ring: the sub-polygon closes here.
bool is_ring_consumed(std::span<merge_run const> runs, wavefront_ring const& ring)
{
    return runs.empty() || (runs.size() == 1 && runs.front().value.size() == ring.value.size());
}
}

#include "fp_guard_end.h"
