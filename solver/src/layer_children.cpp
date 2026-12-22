#include "fp_guard.h"

#include "layer_children.h"

#include "layer_births.h"
#include "skeleton_solver/element_ids.h"
#include "solver_state.h"
#include "stable_sort.h"
#include "step_input.h"
#include "wavefront_links.h"
#include "wavefront_member.h"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <map>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace skeleton_solver::detail
{
// A group's members in outgoing order, and the place of the earliest partition birth among them.
struct ordered_child
{
    std::vector<edge_id> members;
    std::optional<std::size_t> claim; // absent where no member is a partition birth
};

using place_by_id = std::map<int, std::size_t>;

[[nodiscard]] place_by_id number_ids(std::span<edge_id const> ids);
[[nodiscard]] std::optional<std::size_t> find_id_place(place_by_id const& places, edge_id id);
[[nodiscard]] std::optional<std::size_t> find_earliest_place(place_by_id const& places,
                                                             std::span<edge_id const> members);
[[nodiscard]] std::optional<std::size_t> find_first_place(place_by_id const& places, std::span<edge_id const> members);
[[nodiscard]] bool is_placed_before(std::optional<std::size_t> first, std::optional<std::size_t> second);
[[nodiscard]] ordered_child order_members(place_by_id const& places, place_by_id const& partition_places,
                                          child_group const& group);
[[nodiscard]] bool precedes_by_claim(place_by_id const& places, ordered_child const& first,
                                     ordered_child const& second);

std::vector<step_input> order_child_steps(std::span<child_group const> groups, std::span<edge_id const> outgoing,
                                          partition_birth_ids const& partitions)
{
    place_by_id const places = number_ids(outgoing);
    place_by_id const partition_places = number_ids(partitions.value);
    std::vector<ordered_child> children;
    std::ranges::transform(groups, std::back_inserter(children),
                           [&places, &partition_places](child_group const& group) {
                               return order_members(places, partition_places, group);
                           });
    sort_stably(std::span<ordered_child>{children}, [&places](ordered_child const& first, ordered_child const& second) {
        return precedes_by_claim(places, first, second);
    });
    std::vector<step_input> steps;
    std::ranges::transform(children, std::back_inserter(steps),
                           [](ordered_child const& child) { return step_input{.members = child.members}; });
    return steps;
}

std::vector<step_input> find_children_of_one_ring(solver_state const& state, layer_births const& births)
{
    if (births.partitions.value.empty())
    {
        return std::vector<step_input>{step_input{.members = births.outgoing}};
    }
    std::vector<child_group> groups;
    std::ranges::transform(find_rings_among(state, births.outgoing), std::back_inserter(groups),
                           [](wavefront_ring const& ring) { return child_group{ring.value}; });
    return order_child_steps(groups, births.outgoing, births.partitions);
}

// A Map of ids to places: of an id listed twice, the later place stands.
place_by_id number_ids(std::span<edge_id const> ids)
{
    place_by_id places;
    for (std::size_t index = 0; index < ids.size(); ++index)
    {
        places.insert_or_assign(ids[index].value, index);
    }
    return places;
}

std::optional<std::size_t> find_id_place(place_by_id const& places, edge_id id)
{
    auto const found = places.find(id.value);
    return found == places.end() ? std::nullopt : std::optional<std::size_t>{found->second};
}

std::optional<std::size_t> find_earliest_place(place_by_id const& places, std::span<edge_id const> members)
{
    std::vector<std::size_t> held;
    for (edge_id const member : members)
    {
        std::optional<std::size_t> const place = find_id_place(places, member);
        if (place.has_value())
        {
            held.push_back(*place);
        }
    }
    return held.empty() ? std::nullopt : std::optional<std::size_t>{*std::ranges::min_element(held)};
}

std::optional<std::size_t> find_first_place(place_by_id const& places, std::span<edge_id const> members)
{
    return members.empty() ? std::nullopt : find_id_place(places, members.front());
}

// A place that is missing compares as equal, as the difference with undefined is NaN, which a sort reads as zero.
bool is_placed_before(std::optional<std::size_t> first, std::optional<std::size_t> second)
{
    return first.has_value() && second.has_value() && *first < *second;
}

ordered_child order_members(place_by_id const& places, place_by_id const& partition_places, child_group const& group)
{
    std::vector<edge_id> members = group.value;
    sort_stably(std::span<edge_id>{members}, [&places](edge_id first, edge_id second) {
        return is_placed_before(find_id_place(places, first), find_id_place(places, second));
    });
    return ordered_child{.members = std::move(members), .claim = find_earliest_place(partition_places, group.value)};
}

bool precedes_by_claim(place_by_id const& places, ordered_child const& first, ordered_child const& second)
{
    if (first.claim != second.claim)
    {
        return first.claim.has_value() && (!second.claim.has_value() || *first.claim < *second.claim);
    }
    return is_placed_before(find_first_place(places, first.members), find_first_place(places, second.members));
}
}

#include "fp_guard_end.h"
