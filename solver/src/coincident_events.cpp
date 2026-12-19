#include "fp_guard.h"

#include "coincident_events.h"

#include "arrivals.h"
#include "collision_event.h"
#include "event_order.h"
#include "fusion_probe.h"
#include "fusion_probe_definition.h"
#include "geometry_roles.h"
#include "hypotenuse.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/floor_lengths.h"
#include "skeleton_solver/vector2.h"
#include "stable_sort.h"
#include "step_failure.h"
#include "tolerance_constants.h"
#include "vector_math.h"

#include <algorithm>
#include <cstddef>
#include <numeric>
#include <optional>
#include <span>
#include <vector>

namespace skeleton_solver::detail
{
// One anchored group: the index of its anchor, which is its earliest arrival, and every member, anchor first.
struct anchored_cluster
{
    std::size_t anchor;
    std::vector<std::size_t> members;
};

[[nodiscard]] bool is_one_event(vector2 first, vector2 second, double floor);
[[nodiscard]] int compare_canonically(collision_event const& first,
                                      collision_event const& second); // canonicalEventOrder
[[nodiscard]] std::optional<std::size_t> find_nearest_cluster(std::span<collision_event const> events,
                                                              std::span<anchored_cluster const> clusters,
                                                              std::size_t index, double floor);
[[nodiscard]] std::vector<anchored_cluster> find_anchored_clusters(std::span<collision_event const> events,
                                                                   double floor); // anchoredClusters
[[nodiscard]] std::vector<vector2> read_positions(std::span<collision_event const> events,
                                                  std::span<std::size_t const> members);
[[nodiscard]] vector2 find_centroid(std::span<vector2 const> positions); // centroidOf
[[nodiscard]] double find_squared_distance(vector2 from, vector2 to);    // squaredDistance
[[nodiscard]] bool precedes_lexicographically(vector2 candidate, vector2 incumbent);
[[nodiscard]] vector2 find_medoid(std::span<vector2 const> positions); // medoidPosition
void add_distinct_edge(std::vector<edge_id>& edges, edge_id edge);
[[nodiscard]] std::vector<edge_id> list_distinct_edges(std::span<collision_event const> events,
                                                       std::span<std::size_t const> members);
[[nodiscard]] coincident_merge make_merge(std::span<collision_event const> events, anchored_cluster const& cluster);
[[nodiscard]] bool is_anchor_clear_of_later(std::span<coincident_merge const> merges, std::size_t first, double floor);
[[nodiscard]] bool are_merges_anchored(std::span<coincident_merge const> merges,
                                       double floor); // assertMergesAreAnchored
[[nodiscard]] bool precedes_by_least_edge(coincident_merge const& first, coincident_merge const& second);
[[nodiscard]] bool are_all_same_point(std::span<vector2 const> members, vector2 representative);
void site_cluster(std::vector<vector2>& resolved, std::span<collision_event const> events,
                  anchored_cluster const& cluster);
[[nodiscard]] bool note_unseen_edges(std::vector<edge_id>& seen, std::span<edge_id const> edges);

SKELETON_SOLVER_DEFINE_FUSION_PROBE(coincident_events_avoids_fusion)

step_result<std::vector<coincident_merge>> cluster_merges(std::span<collision_event const> events,
                                                          perceptual_floor_length floor)
{
    std::vector<coincident_merge> merges;
    for (anchored_cluster const& cluster : find_anchored_clusters(events, floor.value))
    {
        merges.push_back(make_merge(events, cluster));
    }
    if (!are_merges_anchored(merges, floor.value))
    {
        return step_failure_kind::unanchored_merge;
    }
    sort_stably(std::span<coincident_merge>{merges}, precedes_by_least_edge);
    return merges;
}

std::vector<vector2> find_sited_positions(std::span<collision_event const> events, perceptual_floor_length floor)
{
    std::vector<vector2> resolved;
    for (collision_event const& event : events)
    {
        resolved.push_back(event.position);
    }
    for (anchored_cluster const& cluster : find_anchored_clusters(events, floor.value))
    {
        site_cluster(resolved, events, cluster);
    }
    return resolved;
}

bool do_merges_share_an_edge(std::span<coincident_merge const> merges)
{
    std::vector<edge_id> seen;
    for (coincident_merge const& merge : merges)
    {
        if (!note_unseen_edges(seen, merge.edges))
        {
            return true;
        }
    }
    return false;
}

bool is_one_event(vector2 first, vector2 second, double floor)
{
    return compute_hypotenuse(first.x - second.x, first.y - second.y) < floor;
}

int compare_canonically(collision_event const& first, collision_event const& second)
{
    arrival_order const by_time = compare_arrivals(first.arrival, second.arrival, simultaneity_window_length{0.0});
    if (by_time != arrival_order::same)
    {
        return by_time == arrival_order::earlier ? -1 : 1;
    }
    int const by_edges = compare_edge_ids(first.edges, second.edges);
    if (by_edges != 0)
    {
        return by_edges;
    }
    if (first.position.x != second.position.x)
    {
        return first.position.x < second.position.x ? -1 : 1;
    }
    if (first.position.y != second.position.y)
    {
        return first.position.y < second.position.y ? -1 : 1;
    }
    return 0;
}

std::optional<std::size_t> find_nearest_cluster(std::span<collision_event const> events,
                                                std::span<anchored_cluster const> clusters, std::size_t index,
                                                double floor)
{
    vector2 const position = events[index].position;
    std::optional<std::size_t> nearest;
    double nearest_distance = positive_infinity;
    for (std::size_t cluster = 0; cluster < clusters.size(); ++cluster)
    {
        vector2 const anchor = events[clusters[cluster].anchor].position;
        double const distance = compute_hypotenuse(anchor.x - position.x, anchor.y - position.y);
        if (is_one_event(anchor, position, floor) && distance < nearest_distance)
        {
            nearest = cluster;
            nearest_distance = distance;
        }
    }
    return nearest;
}

std::vector<anchored_cluster> find_anchored_clusters(std::span<collision_event const> events, double floor)
{
    std::vector<std::size_t> order(events.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    sort_stably(std::span<std::size_t>{order}, [events](std::size_t first, std::size_t second) {
        return compare_canonically(events[first], events[second]) < 0;
    });

    std::vector<anchored_cluster> clusters;
    for (std::size_t const index : order)
    {
        std::optional<std::size_t> const nearest = find_nearest_cluster(events, clusters, index, floor);
        if (nearest.has_value())
        {
            clusters[*nearest].members.push_back(index);
        }
        else
        {
            clusters.push_back(anchored_cluster{.anchor = index, .members = {index}});
        }
    }
    return clusters;
}

std::vector<vector2> read_positions(std::span<collision_event const> events, std::span<std::size_t const> members)
{
    std::vector<vector2> positions;
    for (std::size_t const index : members)
    {
        positions.push_back(events[index].position);
    }
    return positions;
}

vector2 find_centroid(std::span<vector2 const> positions)
{
    double x = 0;
    double y = 0;
    for (vector2 const position : positions)
    {
        x += position.x;
        y += position.y;
    }
    auto const count = static_cast<double>(positions.size());
    return vector2{.x = x / count, .y = y / count};
}

double find_squared_distance(vector2 from, vector2 to)
{
    vector2 const gap = subtract(from, to);
    return dot(gap, gap);
}

bool precedes_lexicographically(vector2 candidate, vector2 incumbent)
{
    return candidate.x < incumbent.x || (candidate.x == incumbent.x && candidate.y < incumbent.y);
}

vector2 find_medoid(std::span<vector2 const> positions)
{
    vector2 const centroid = find_centroid(positions);
    vector2 best = positions[0];
    double best_distance = find_squared_distance(best, centroid);
    for (std::size_t index = 1; index < positions.size(); ++index)
    {
        vector2 const position = positions[index];
        double const distance = find_squared_distance(position, centroid);
        bool const is_nearer = distance < best_distance;
        bool const is_tied_and_first = distance == best_distance && precedes_lexicographically(position, best);
        if (is_nearer || is_tied_and_first)
        {
            best = position;
            best_distance = distance;
        }
    }
    return best;
}

void add_distinct_edge(std::vector<edge_id>& edges, edge_id edge)
{
    if (std::ranges::find(edges, edge) == edges.end())
    {
        edges.push_back(edge);
    }
}

std::vector<edge_id> list_distinct_edges(std::span<collision_event const> events, std::span<std::size_t const> members)
{
    std::vector<edge_id> edges;
    for (std::size_t const index : members)
    {
        add_distinct_edge(edges, events[index].edges.instigator.value);
        add_distinct_edge(edges, events[index].edges.target.value);
    }
    sort_stably(std::span<edge_id>{edges},
                [](edge_id first, edge_id second) { return first.value - second.value < 0; });
    return edges;
}

coincident_merge make_merge(std::span<collision_event const> events, anchored_cluster const& cluster)
{
    return coincident_merge{.position = merge_position{find_medoid(read_positions(events, cluster.members))},
                            .edges = list_distinct_edges(events, cluster.members),
                            .anchor = merge_anchor{events[cluster.anchor].position}};
}

bool is_anchor_clear_of_later(std::span<coincident_merge const> merges, std::size_t first, double floor)
{
    for (std::size_t second = first + 1; second < merges.size(); ++second)
    {
        if (is_one_event(merges[first].anchor.value, merges[second].anchor.value, floor))
        {
            return false;
        }
    }
    return true;
}

bool are_merges_anchored(std::span<coincident_merge const> merges, double floor)
{
    for (std::size_t first = 0; first < merges.size(); ++first)
    {
        if (!is_one_event(merges[first].position.value, merges[first].anchor.value, floor))
        {
            return false;
        }
        if (!is_anchor_clear_of_later(merges, first, floor))
        {
            return false;
        }
    }
    return true;
}

bool precedes_by_least_edge(coincident_merge const& first, coincident_merge const& second)
{
    return first.edges.front().value - second.edges.front().value < 0;
}

bool are_all_same_point(std::span<vector2 const> members, vector2 representative)
{
    for (vector2 const member : members)
    {
        if (!are_same_point(member, representative, arithmetic_same_point_box))
        {
            return false;
        }
    }
    return true;
}

void site_cluster(std::vector<vector2>& resolved, std::span<collision_event const> events,
                  anchored_cluster const& cluster)
{
    if (cluster.members.size() < 2)
    {
        return;
    }
    std::vector<vector2> const positions = read_positions(events, cluster.members);
    vector2 const position = find_medoid(positions);
    if (are_all_same_point(positions, position))
    {
        return;
    }
    for (std::size_t const index : cluster.members)
    {
        resolved[index] = position;
    }
}

bool note_unseen_edges(std::vector<edge_id>& seen, std::span<edge_id const> edges)
{
    for (edge_id const edge : edges)
    {
        if (std::ranges::find(seen, edge) != seen.end())
        {
            return false;
        }
        seen.push_back(edge);
    }
    return true;
}
}

#include "fp_guard_end.h"
