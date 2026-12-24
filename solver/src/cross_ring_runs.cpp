#include "fp_guard.h"

#include "cross_ring_runs.h"

#include "membership.h"
#include "merge_types.h"
#include "skeleton_solver/element_ids.h"
#include "vertex_event.h"
#include "wavefront_member.h"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <iterator>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace skeleton_solver::detail
{
[[nodiscard]] std::vector<edge_id> list_members(std::span<edge_id const> merge_edges);
[[nodiscard]] bool is_ring_touched(wavefront_ring const& ring, std::span<edge_id const> members);
[[nodiscard]] std::size_t count_placed(std::span<std::reference_wrapper<wavefront_ring const> const> touched,
                                       std::span<edge_id const> members);
[[nodiscard]] std::optional<merge_run> find_partial_run(wavefront_ring const& ring, std::span<edge_id const> members);

std::optional<cross_ring_runs> find_cross_ring_runs(std::span<wavefront_ring const> rings,
                                                    std::span<edge_id const> merge_edges)
{
    std::vector<edge_id> const members = list_members(merge_edges);
    std::vector<std::reference_wrapper<wavefront_ring const>> touched;
    std::ranges::copy_if(rings, std::back_inserter(touched),
                         [&members](wavefront_ring const& ring) { return is_ring_touched(ring, members); });
    bool const is_every_member_on_two_rings = touched.size() == 2 && count_placed(touched, members) == members.size();
    if (!is_every_member_on_two_rings)
    {
        return std::nullopt;
    }
    std::optional<merge_run> first = find_partial_run(touched[0].get(), members);
    std::optional<merge_run> second = find_partial_run(touched[1].get(), members);
    bool const is_one_partial_run_on_each = first.has_value() && second.has_value();
    if (!is_one_partial_run_on_each)
    {
        return std::nullopt;
    }
    return cross_ring_runs{std::move(*first), std::move(*second)};
}

// Upstream reads the merge's edges as a Set, so a repeated edge is one member, kept where it first appears.
std::vector<edge_id> list_members(std::span<edge_id const> merge_edges)
{
    std::vector<edge_id> members;
    for (edge_id const edge : merge_edges)
    {
        append_if_absent(members, edge);
    }
    return members;
}

bool is_ring_touched(wavefront_ring const& ring, std::span<edge_id const> members)
{
    return std::ranges::any_of(ring.value, is_member_of<edge_id>{.members = members});
}

std::size_t count_placed(std::span<std::reference_wrapper<wavefront_ring const> const> touched,
                         std::span<edge_id const> members)
{
    std::size_t placed = 0;
    for (wavefront_ring const& ring : touched)
    {
        placed +=
            static_cast<std::size_t>(std::ranges::count_if(ring.value, is_member_of<edge_id>{.members = members}));
    }
    return placed;
}

std::optional<merge_run> find_partial_run(wavefront_ring const& ring, std::span<edge_id const> members)
{
    std::vector<merge_run> runs = find_contiguous_runs(ring, members);
    bool const is_one_partial_run = runs.size() == 1 && runs.front().value.size() != ring.value.size();
    if (!is_one_partial_run)
    {
        return std::nullopt;
    }
    return std::move(runs.front());
}
}

#include "fp_guard_end.h"
