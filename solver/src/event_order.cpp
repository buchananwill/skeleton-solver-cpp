#include "fp_guard.h"

#include "event_order.h"

#include "arrivals.h"
#include "collision_event.h"
#include "edge_queries.h"
#include "fusion_probe.h"
#include "fusion_probe_definition.h"
#include "geometry_roles.h"
#include "hypotenuse.h"
#include "ray.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/vector2.h"
#include "solver_state.h"
#include "stable_sort.h"
#include "vector_math.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <numeric>
#include <optional>
#include <span>
#include <vector>

namespace skeleton_solver::detail
{
// Every sort below orders event indices, as the events themselves are told apart by their place in the given list.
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
    int column;
    int row;
};

struct bisector_distance
{
    edge_id bisector;
    double distance;
};

struct pairwise_tie
{
    std::span<collision_event const> events;
    std::span<place const> places;
};

template <typename Item, typename Linked>
[[nodiscard]] std::vector<std::vector<Item>> cut_into_runs(std::span<Item const> sorted, Linked const& is_linked)
{
    std::vector<std::vector<Item>> runs;
    for (std::size_t index = 0; index < sorted.size(); ++index)
    {
        if (index == 0 || !is_linked(sorted[index - 1], sorted[index]))
        {
            runs.emplace_back();
        }
        runs.back().push_back(sorted[index]);
    }
    return runs;
}

[[nodiscard]] std::vector<collision_event> select_events(std::span<collision_event const> events,
                                                         std::span<std::size_t const> indices);
[[nodiscard]] bool precedes_by_arrival(collision_event const& first, collision_event const& second); // byArrival
[[nodiscard]] std::vector<std::vector<std::size_t>> find_moments(std::span<collision_event const> events);
[[nodiscard]] bool precedes_by_key(keyed_event first, keyed_event second);
[[nodiscard]] std::vector<std::vector<keyed_event>> find_linked_runs(std::vector<keyed_event> items, double floor);
[[nodiscard]] std::vector<keyed_event> read_x_keys(std::span<collision_event const> events);
[[nodiscard]] std::vector<keyed_event> read_y_keys(std::span<collision_event const> events,
                                                   std::span<keyed_event const> members);
void write_column(std::vector<place>& places, int column, std::span<std::vector<keyed_event> const> rows);
[[nodiscard]] std::vector<place> find_places(std::span<collision_event const> events, double floor); // inPlaceOrder
[[nodiscard]] int break_tie(pairwise_tie const& tie, std::size_t first, std::size_t second); // byPriorityThenPlace
[[nodiscard]] bool precedes_in_order(pairwise_tie const& tie, moment_entry first, moment_entry second);
[[nodiscard]] std::vector<moment_entry> flatten_moments(std::span<std::vector<std::size_t> const> moments);
[[nodiscard]] double find_distance_along_ray(graph const& solved, vector2 point, edge_id bisector);
[[nodiscard]] std::optional<double> find_distance_on(std::span<bisector_distance const> read, edge_id bisector);
[[nodiscard]] std::vector<bisector_distance> read_bisector_distances(solver_state const& state,
                                                                     collision_event const& event);
[[nodiscard]] bool must_precede(std::span<bisector_distance const> first, std::span<bisector_distance const> second,
                                double floor); // nearerAlongSharedBisector's relation
[[nodiscard]] std::vector<std::size_t> find_blocked_by(std::span<std::size_t const> group,
                                                       std::span<std::vector<bisector_distance> const> distances,
                                                       std::size_t first, double floor);
[[nodiscard]] std::vector<std::vector<std::size_t>>
find_blocks(std::span<std::size_t const> group, std::span<std::vector<bisector_distance> const> distances,
            double floor);
[[nodiscard]] std::size_t find_next_unblocked(std::span<int const> blocked_by, std::vector<bool> const& placed);
[[nodiscard]] std::vector<std::size_t>
order_by_precedence_in_group(std::span<std::size_t const> group,
                             std::span<std::vector<bisector_distance> const> distances,
                             double floor); // inPrecedenceOrder
[[nodiscard]] std::vector<std::size_t> list_events(std::span<moment_entry const> entries);
[[nodiscard]] std::vector<std::size_t> order_by_precedence(std::span<moment_entry const> ordered,
                                                           std::span<std::vector<bisector_distance> const> distances,
                                                           double floor);

SKELETON_SOLVER_DEFINE_FUSION_PROBE(event_order_avoids_fusion)

int compare_edge_ids(colliding_edges first, colliding_edges second)
{
    if (first.instigator.value.value != second.instigator.value.value)
    {
        return first.instigator.value.value - second.instigator.value.value;
    }
    if (first.target.value.value != second.target.value.value)
    {
        return first.target.value.value - second.target.value.value;
    }
    return 0;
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
    double const floor = state.tolerances.floor.value;
    std::vector<place> const places = find_places(events, floor);
    std::vector<std::vector<bisector_distance>> distances;
    for (collision_event const& event : events)
    {
        distances.push_back(read_bisector_distances(state, event));
    }
    std::vector<moment_entry> ordered = flatten_moments(find_moments(events));
    pairwise_tie const tie{.events = events, .places = places};
    sort_stably(std::span<moment_entry>{ordered},
                [&tie](moment_entry first, moment_entry second) { return precedes_in_order(tie, first, second); });
    return select_events(events, order_by_precedence(ordered, distances, floor));
}

std::vector<collision_event> select_events(std::span<collision_event const> events,
                                           std::span<std::size_t const> indices)
{
    std::vector<collision_event> selected;
    for (std::size_t const index : indices)
    {
        selected.push_back(events[index]);
    }
    return selected;
}

bool precedes_by_arrival(collision_event const& first, collision_event const& second)
{
    return compare_arrivals(first.arrival, second.arrival, simultaneity_window_length{0.0}) == arrival_order::earlier;
}

std::vector<std::vector<std::size_t>> find_moments(std::span<collision_event const> events)
{
    std::vector<std::size_t> order(events.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    sort_stably(std::span<std::size_t>{order}, [events](std::size_t first, std::size_t second) {
        return precedes_by_arrival(events[first], events[second]);
    });
    return cut_into_runs(std::span<std::size_t const>{order}, [events](std::size_t previous, std::size_t next) {
        return do_arrivals_share_moment(events[previous].arrival, events[next].arrival);
    });
}

bool precedes_by_key(keyed_event first, keyed_event second)
{
    return first.key - second.key < 0;
}

std::vector<std::vector<keyed_event>> find_linked_runs(std::vector<keyed_event> items, double floor)
{
    sort_stably(std::span<keyed_event>{items}, precedes_by_key);
    return cut_into_runs(std::span<keyed_event const>{items}, [floor](keyed_event previous, keyed_event next) {
        return !(next.key - previous.key > floor);
    });
}

std::vector<keyed_event> read_x_keys(std::span<collision_event const> events)
{
    std::vector<keyed_event> keys;
    for (std::size_t index = 0; index < events.size(); ++index)
    {
        keys.push_back(keyed_event{.event = index, .key = events[index].position.x});
    }
    return keys;
}

std::vector<keyed_event> read_y_keys(std::span<collision_event const> events, std::span<keyed_event const> members)
{
    std::vector<keyed_event> keys;
    for (keyed_event const member : members)
    {
        keys.push_back(keyed_event{.event = member.event, .key = events[member.event].position.y});
    }
    return keys;
}

void write_column(std::vector<place>& places, int column, std::span<std::vector<keyed_event> const> rows)
{
    for (std::size_t row = 0; row < rows.size(); ++row)
    {
        for (keyed_event const member : rows[row])
        {
            places[member.event] = place{.column = column, .row = static_cast<int>(row)};
        }
    }
}

std::vector<place> find_places(std::span<collision_event const> events, double floor)
{
    std::vector<place> places(events.size());
    std::vector<std::vector<keyed_event>> const columns = find_linked_runs(read_x_keys(events), floor);
    for (std::size_t column = 0; column < columns.size(); ++column)
    {
        write_column(places, static_cast<int>(column), find_linked_runs(read_y_keys(events, columns[column]), floor));
    }
    return places;
}

int break_tie(pairwise_tie const& tie, std::size_t first, std::size_t second)
{
    collision_event const& first_event = tie.events[first];
    collision_event const& second_event = tie.events[second];
    int const priority = static_cast<int>(first_event.type) - static_cast<int>(second_event.type);
    if (priority != 0)
    {
        return priority;
    }
    place const first_place = tie.places[first];
    place const second_place = tie.places[second];
    int const by_place = first_place.column != second_place.column ? first_place.column - second_place.column
                                                                   : first_place.row - second_place.row;
    if (by_place != 0)
    {
        return by_place;
    }
    return compare_edge_ids(first_event.edges, second_event.edges);
}

bool precedes_in_order(pairwise_tie const& tie, moment_entry first, moment_entry second)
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

double find_distance_along_ray(graph const& solved, vector2 point, edge_id bisector)
{
    ray const along = make_edge_ray(solved, bisector);
    vector2 const basis = along.basis.value;
    return dot(basis, subtract(point, along.source.value)) / compute_hypotenuse(basis.x, basis.y);
}

std::optional<double> find_distance_on(std::span<bisector_distance const> read, edge_id bisector)
{
    for (bisector_distance const& held : read)
    {
        if (held.bisector == bisector)
        {
            return held.distance;
        }
    }
    return std::nullopt;
}

std::vector<bisector_distance> read_bisector_distances(solver_state const& state, collision_event const& event)
{
    std::array<edge_id, 2> const meeting{event.edges.instigator.value, event.edges.target.value};
    std::vector<bisector_distance> read;
    for (edge_id const edge : meeting)
    {
        bool const is_bisector = edge.value >= state.graph.num_exterior_nodes;
        if (is_bisector && !find_distance_on(read, edge).has_value())
        {
            read.push_back(bisector_distance{.bisector = edge,
                                             .distance = find_distance_along_ray(state.graph, event.position, edge)});
        }
    }
    return read;
}

bool must_precede(std::span<bisector_distance const> first, std::span<bisector_distance const> second, double floor)
{
    for (bisector_distance const& held : first)
    {
        std::optional<double> const other = find_distance_on(second, held.bisector);
        if (other.has_value() && *other - held.distance > floor)
        {
            return true;
        }
    }
    return false;
}

std::vector<std::size_t> find_blocked_by(std::span<std::size_t const> group,
                                         std::span<std::vector<bisector_distance> const> distances, std::size_t first,
                                         double floor)
{
    std::vector<std::size_t> blocked;
    for (std::size_t second = 0; second < group.size(); ++second)
    {
        if (first != second && must_precede(distances[group[first]], distances[group[second]], floor))
        {
            blocked.push_back(second);
        }
    }
    return blocked;
}

std::vector<std::vector<std::size_t>>
find_blocks(std::span<std::size_t const> group, std::span<std::vector<bisector_distance> const> distances, double floor)
{
    std::vector<std::vector<std::size_t>> blocks;
    for (std::size_t first = 0; first < group.size(); ++first)
    {
        blocks.push_back(find_blocked_by(group, distances, first, floor));
    }
    return blocks;
}

std::size_t find_next_unblocked(std::span<int const> blocked_by, std::vector<bool> const& placed)
{
    for (std::size_t index = 0; index < placed.size(); ++index)
    {
        if (!placed[index] && blocked_by[index] == 0)
        {
            return index;
        }
    }
    return static_cast<std::size_t>(std::ranges::find(placed, false) - placed.begin());
}

std::vector<std::size_t> order_by_precedence_in_group(std::span<std::size_t const> group,
                                                      std::span<std::vector<bisector_distance> const> distances,
                                                      double floor)
{
    std::vector<std::vector<std::size_t>> const blocks = find_blocks(group, distances, floor);
    std::vector<int> blocked_by(group.size(), 0);
    for (std::vector<std::size_t> const& blocked : blocks)
    {
        for (std::size_t const index : blocked)
        {
            ++blocked_by[index];
        }
    }
    std::vector<bool> placed(group.size(), false);
    std::vector<std::size_t> ordered;
    while (ordered.size() < group.size())
    {
        std::size_t const next = find_next_unblocked(blocked_by, placed);
        placed[next] = true;
        ordered.push_back(group[next]);
        for (std::size_t const index : blocks[next])
        {
            --blocked_by[index];
        }
    }
    return ordered;
}

std::vector<std::size_t> list_events(std::span<moment_entry const> entries)
{
    std::vector<std::size_t> listed;
    for (moment_entry const entry : entries)
    {
        listed.push_back(entry.event);
    }
    return listed;
}

std::vector<std::size_t> order_by_precedence(std::span<moment_entry const> ordered,
                                             std::span<std::vector<bisector_distance> const> distances, double floor)
{
    std::vector<std::size_t> result;
    std::size_t start = 0;
    for (std::size_t end = 1; end <= ordered.size(); ++end)
    {
        bool const is_moment_end = end == ordered.size() || ordered[end].moment != ordered[start].moment;
        if (is_moment_end)
        {
            std::vector<std::size_t> const placed =
                order_by_precedence_in_group(list_events(ordered.subspan(start, end - start)), distances, floor);
            result.insert(result.end(), placed.begin(), placed.end());
            start = end;
        }
    }
    return result;
}
}

#include "fp_guard_end.h"
