#include "fp_guard.h"

#include "event_order.h"

#include "arrivals.h"
#include "collision_event.h"
#include "event_precedence.h"
#include "fusion_probe.h"
#include "fusion_probe_definition.h"
#include "skeleton_solver/floor_lengths.h"
#include "skeleton_solver/strong_value.h"
#include "skeleton_solver/vector2.h"
#include "solver_state.h"
#include "stable_sort.h"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <span>
#include <vector>

namespace skeleton_solver::detail
{
using place_column = strong_value<struct place_column_tag, int>;
using place_row = strong_value<struct place_row_tag, int>;

enum class plane_axis { x, y };

// Events are carried by their index in the given list, which stands for upstream's object identity.
struct moment_entry
{
    std::size_t event;
    int moment;
};

struct keyed_event
{
    std::size_t event;
    double key;
};

struct place
{
    place_column column;
    place_row row;
};

struct pairwise_tie
{
    std::span<collision_event const> events;
    std::span<place const> places;
};

template <typename Item, typename Linked>
[[nodiscard]] std::vector<std::vector<Item>> cut_into_runs(std::span<Item const> sorted,
                                                           Linked const& is_linked); // singleLinkageRuns
template <typename Entry>
[[nodiscard]] std::vector<std::size_t> list_events(std::vector<Entry> const& entries);
[[nodiscard]] std::vector<collision_event> select_events(std::span<collision_event const> events,
                                                         std::span<std::size_t const> indices);
[[nodiscard]] std::vector<std::vector<std::size_t>>
find_moments(std::span<collision_event const> events); // arrivalMoments
[[nodiscard]] bool precedes_by_key(keyed_event first, keyed_event second);
[[nodiscard]] std::vector<keyed_event> read_keys(std::span<collision_event const> events,
                                                 std::span<std::size_t const> members, plane_axis axis);
[[nodiscard]] std::vector<std::vector<std::size_t>> find_linked_runs(std::span<collision_event const> events,
                                                                     std::span<std::size_t const> members,
                                                                     plane_axis axis,
                                                                     perceptual_floor_length floor); // linkedRuns
void write_column(std::vector<place>& places, place_column column, std::span<std::vector<std::size_t> const> rows);
[[nodiscard]] std::vector<place> map_event_places(std::span<collision_event const> events,
                                                  perceptual_floor_length floor);     // inPlaceOrder
[[nodiscard]] int compare_priority(collision_event first, collision_event second);    // comparePriority
[[nodiscard]] int break_tie(pairwise_tie tie, std::size_t first, std::size_t second); // byPriorityThenPlace
[[nodiscard]] bool precedes_in_order(pairwise_tie tie, moment_entry first, moment_entry second);
[[nodiscard]] std::vector<moment_entry> flatten_moments(std::span<std::vector<std::size_t> const> moments);
[[nodiscard]] std::vector<std::size_t> order_by_precedence(std::span<moment_entry const> ordered,
                                                           std::span<std::vector<bisector_distance> const> distances,
                                                           perceptual_floor_length floor);

SKELETON_SOLVER_DEFINE_FUSION_PROBE(event_order_avoids_fusion)

int compare_edge_ids(colliding_edges first, colliding_edges second)
{
    if (first.instigator.value.value != second.instigator.value.value)
    {
        return first.instigator.value.value - second.instigator.value.value;
    }
    return first.target.value.value - second.target.value.value;
}

std::vector<collision_event> find_earliest_moment(std::span<collision_event const> events)
{
    std::vector<std::vector<std::size_t>> const moments = find_moments(events);
    if (moments.empty())
    {
        return {};
    }
    return select_events(events, moments.front());
}

std::vector<collision_event> order_pairwise_events(solver_state const& state, std::span<collision_event const> events)
{
    perceptual_floor_length const floor = state.tolerances.floor;
    std::vector<place> const places = map_event_places(events, floor);
    std::vector<std::vector<bisector_distance>> const distances = read_distance_table(state, events);
    std::vector<moment_entry> ordered = flatten_moments(find_moments(events));
    pairwise_tie const tie{.events = events, .places = places};
    sort_stably(std::span<moment_entry>{ordered},
                [tie](moment_entry first, moment_entry second) { return precedes_in_order(tie, first, second); });
    return select_events(events, order_by_precedence(ordered, distances, floor));
}

bool precedes_by_edge_ids(collision_event first, collision_event second)
{
    return compare_edge_ids(first.edges, second.edges) < 0;
}

template <typename Item, typename Linked>
std::vector<std::vector<Item>> cut_into_runs(std::span<Item const> sorted, Linked const& is_linked)
{
    std::vector<std::vector<Item>> runs;
    for (std::size_t index = 0; index < sorted.size(); ++index)
    {
        bool const is_run_start = index == 0 || !is_linked(sorted[index - 1], sorted[index]);
        if (is_run_start)
        {
            runs.emplace_back();
        }
        runs.back().push_back(sorted[index]);
    }
    return runs;
}

template <typename Entry>
std::vector<std::size_t> list_events(std::vector<Entry> const& entries)
{
    std::vector<std::size_t> listed;
    std::ranges::transform(entries, std::back_inserter(listed), &Entry::event);
    return listed;
}

std::vector<collision_event> select_events(std::span<collision_event const> events,
                                           std::span<std::size_t const> indices)
{
    std::vector<collision_event> selected;
    std::ranges::transform(indices, std::back_inserter(selected),
                           [events](std::size_t index) { return events[index]; });
    return selected;
}

std::vector<std::vector<std::size_t>> find_moments(std::span<collision_event const> events)
{
    std::vector<std::size_t> const order =
        sort_indices_stably(events.size(), [events](std::size_t first, std::size_t second) {
            return compare_by_arrival(events[first].arrival, events[second].arrival) == arrival_order::earlier;
        });
    return cut_into_runs(std::span<std::size_t const>{order}, [events](std::size_t previous, std::size_t next) {
        return do_arrivals_share_moment(events[previous].arrival, events[next].arrival);
    });
}

bool precedes_by_key(keyed_event first, keyed_event second)
{
    return first.key - second.key < 0;
}

std::vector<keyed_event> read_keys(std::span<collision_event const> events, std::span<std::size_t const> members,
                                   plane_axis axis)
{
    std::vector<keyed_event> keys;
    for (std::size_t const member : members)
    {
        vector2 const position = events[member].position;
        keys.push_back(keyed_event{.event = member, .key = axis == plane_axis::x ? position.x : position.y});
    }
    return keys;
}

std::vector<std::vector<std::size_t>> find_linked_runs(std::span<collision_event const> events,
                                                       std::span<std::size_t const> members, plane_axis axis,
                                                       perceptual_floor_length floor)
{
    std::vector<keyed_event> keys = read_keys(events, members, axis);
    sort_stably(std::span<keyed_event>{keys}, precedes_by_key);
    auto const is_linked = [floor](keyed_event previous, keyed_event next) {
        // A NaN gap is not apart, so a NaN key links, as upstream's negated comparison does.
        bool const is_apart = next.key - previous.key > floor.value;
        return !is_apart;
    };
    std::vector<std::vector<std::size_t>> runs;
    for (std::vector<keyed_event> const& run : cut_into_runs(std::span<keyed_event const>{keys}, is_linked))
    {
        runs.push_back(list_events(run));
    }
    return runs;
}

void write_column(std::vector<place>& places, place_column column, std::span<std::vector<std::size_t> const> rows)
{
    for (std::size_t row = 0; row < rows.size(); ++row)
    {
        for (std::size_t const member : rows[row])
        {
            places[member] = place{.column = column, .row = place_row{static_cast<int>(row)}};
        }
    }
}

std::vector<place> map_event_places(std::span<collision_event const> events, perceptual_floor_length floor)
{
    std::vector<place> places(events.size());
    std::vector<std::vector<std::size_t>> const columns =
        find_linked_runs(events, list_indices(events.size()), plane_axis::x, floor);
    for (std::size_t column = 0; column < columns.size(); ++column)
    {
        write_column(places, place_column{static_cast<int>(column)},
                     find_linked_runs(events, columns[column], plane_axis::y, floor));
    }
    return places;
}

int compare_priority(collision_event first, collision_event second)
{
    return static_cast<int>(first.type) - static_cast<int>(second.type);
}

int break_tie(pairwise_tie tie, std::size_t first, std::size_t second)
{
    collision_event const& first_event = tie.events[first];
    collision_event const& second_event = tie.events[second];
    int const priority = compare_priority(first_event, second_event);
    if (priority != 0)
    {
        return priority;
    }
    place const first_place = tie.places[first];
    place const second_place = tie.places[second];
    int const by_place = first_place.column == second_place.column
                             ? first_place.row.value - second_place.row.value
                             : first_place.column.value - second_place.column.value;
    if (by_place != 0)
    {
        return by_place;
    }
    return compare_edge_ids(first_event.edges, second_event.edges);
}

bool precedes_in_order(pairwise_tie tie, moment_entry first, moment_entry second)
{
    int const order =
        first.moment != second.moment ? first.moment - second.moment : break_tie(tie, first.event, second.event);
    return order < 0;
}

std::vector<moment_entry> flatten_moments(std::span<std::vector<std::size_t> const> moments)
{
    std::vector<moment_entry> entries;
    for (std::size_t moment = 0; moment < moments.size(); ++moment)
    {
        for (std::size_t const event : moments[moment])
        {
            entries.push_back(moment_entry{.event = event, .moment = static_cast<int>(moment)});
        }
    }
    return entries;
}

std::vector<std::size_t> order_by_precedence(std::span<moment_entry const> ordered,
                                             std::span<std::vector<bisector_distance> const> distances,
                                             perceptual_floor_length floor)
{
    auto const is_same_moment = [](moment_entry previous, moment_entry next) { return previous.moment == next.moment; };
    std::vector<std::size_t> result;
    for (std::vector<moment_entry> const& moment : cut_into_runs(ordered, is_same_moment))
    {
        std::vector<std::size_t> const placed = order_by_precedence_in_group(list_events(moment), distances, floor);
        result.insert(result.end(), placed.begin(), placed.end());
    }
    return result;
}
}

#include "fp_guard_end.h"
