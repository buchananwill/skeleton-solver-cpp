#include "fp_guard.h"

#include "skeleton_faces.h"

#include "direction_angle.h"
#include "edge_queries.h"
#include "fusion_probe_definition.h"
#include "geometry_fusion_probe.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/geometry_error.h"
#include "skeleton_solver/graph.h"
#include "stable_sort.h"
#include "tolerance_constants.h"
#include "vector_math.h"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <map>
#include <optional>
#include <set>
#include <span>
#include <utility>
#include <vector>

// strip-decomposition.ts: traceFace, faceIncidence, otherEnd, nextByAngle, buildAdjacency and traceFaceByGeometry.
namespace skeleton_solver::detail
{
SKELETON_SOLVER_DEFINE_FUSION_PROBE(skeleton_faces_avoids_fusion)

// An edge of a walk seen from one of its ends: `far_end` is otherEnd of that end.
struct face_edge
{
    edge_id id;
    node_id far_end;
};

// faceIncidence's map: by node id, the face's edges that touch it, in interior-edge order.
using face_incidence = std::map<int, std::vector<face_edge>>;

struct face_neighbour
{
    node_id node;
    direction_angle angle;
};

// buildAdjacency's map: by node id, its neighbours in the order of their angles.
using face_adjacency = std::map<int, std::vector<face_neighbour>>;

struct face_adjacency_draft
{
    face_adjacency linked;
    std::set<std::pair<int, int>> connected; // by (lower, higher) node id
};

[[nodiscard]] face_incidence find_face_incidence(graph const& solved, exterior_id wall);
void add_face_edge(graph const& solved, edge_id id, face_incidence& incidence);
[[nodiscard]] std::optional<node_id> find_bounding_target(edge recorded);
template <typename Element>
[[nodiscard]] std::span<Element const> find_at_node(std::map<int, std::vector<Element>> const& listed, node_id at);
[[nodiscard]] face_edge choose_next_edge(graph const& solved, node_id at, face_edge back,
                                         std::span<face_edge const> touching);
[[nodiscard]] face_edge choose_by_angle(graph const& solved, node_id at, face_edge back,
                                        std::span<face_edge const> candidates);
[[nodiscard]] double raise_turn(double turn);
[[nodiscard]] direction_angle measure_direction(graph const& solved, node_id from, node_id to);
[[nodiscard]] face_trace trace_face_by_geometry(graph const& solved, node_id start, node_id second, std::size_t limit);
[[nodiscard]] face_adjacency build_adjacency(graph const& solved);
void record_edge(graph const& solved, edge_id id, face_adjacency_draft& draft);
void connect_nodes(graph const& solved, node_id source, node_id target, face_adjacency_draft& draft);
void link_nodes(graph const& solved, node_id from, node_id to, face_adjacency& linked);
[[nodiscard]] std::optional<node_id> find_next_neighbour(std::span<face_neighbour const> neighbours, node_id previous);

// Parentage orders the walk, and an angle settles only a node where several of the face's own edges leave.
face_trace trace_face(graph const& solved, exterior_id wall)
{
    edge const& exterior = get_edge(solved, to_edge_id(wall));
    node_id const start = exterior.source;
    node_id const second = *exterior.target;
    std::size_t const limit = (solved.nodes.size() * 2) + 8;
    face_incidence const incidence = find_face_incidence(solved, wall);
    std::vector<node_id> face{start};
    node_id current = second;
    face_edge back{.id = to_edge_id(wall), .far_end = start};
    while (current != start)
    {
        face.push_back(current);
        face_edge const next = choose_next_edge(solved, current, back, find_at_node(incidence, current));
        back = face_edge{.id = next.id, .far_end = current};
        current = next.far_end;
        if (face.size() > limit)
        {
            return trace_face_by_geometry(solved, start, second, limit);
        }
    }
    return face;
}

face_incidence find_face_incidence(graph const& solved, exterior_id wall)
{
    face_incidence incidence;
    for (auto const& interior : solved.interior_edges)
    {
        bool const names_wall = to_exterior_id(interior.clockwise_parent.value) == wall
                                || to_exterior_id(interior.widdershins_parent.value) == wall;
        if (names_wall)
        {
            add_face_edge(solved, interior.edge_id, incidence);
        }
    }
    return incidence;
}

void add_face_edge(graph const& solved, edge_id id, face_incidence& incidence)
{
    edge const& recorded = get_edge(solved, id);
    std::optional<node_id> const target = find_bounding_target(recorded);
    if (!target)
    {
        return;
    }
    incidence[recorded.source.value].push_back(face_edge{.id = id, .far_end = *target});
    incidence[target->value].push_back(face_edge{.id = id, .far_end = recorded.source});
}

// None for an edge without a target, which bounds nothing, or a self-loop, which the degenerate closure retires and
// which bounds no area.
std::optional<node_id> find_bounding_target(edge recorded)
{
    bool const is_self_loop = recorded.target == recorded.source;
    if (is_self_loop)
    {
        return std::nullopt;
    }
    return recorded.target;
}

// What `listed` holds at `at`, or nothing, as `?? []` and an absent key give upstream.
template <typename Element>
std::span<Element const> find_at_node(std::map<int, std::vector<Element>> const& listed, node_id at)
{
    auto const found = listed.find(at.value);
    if (found == listed.end())
    {
        return {};
    }
    return found->second;
}

// A node with no other face edge is a bridge end, and the walk turns back along the edge it arrived on.
face_edge choose_next_edge(graph const& solved, node_id at, face_edge back, std::span<face_edge const> touching)
{
    std::vector<face_edge> candidates;
    std::ranges::copy_if(touching, std::back_inserter(candidates),
                         [back](face_edge const& candidate) { return candidate.id != back.id; });
    if (candidates.size() == 1)
    {
        return candidates.front();
    }
    if (candidates.empty())
    {
        return back;
    }
    return choose_by_angle(solved, at, back, candidates);
}

// The smallest counter-clockwise turn from the arrival, by strict `<`, so the first of equal turns stays.
face_edge choose_by_angle(graph const& solved, node_id at, face_edge back, std::span<face_edge const> candidates)
{
    double const arrival = measure_direction(solved, at, back.far_end).value;
    face_edge best = candidates.front();
    double best_turn = positive_infinity;
    for (auto const& candidate : candidates)
    {
        double const turn = raise_turn(measure_direction(solved, at, candidate.far_end).value - arrival);
        if (turn < best_turn)
        {
            best_turn = turn;
            best = candidate;
        }
    }
    return best;
}

// Both angles lie in [-pi, pi], so the raise runs at most twice, and a NaN turn never enters it.
double raise_turn(double turn)
{
    while (turn <= 0)
    {
        turn += 2 * pi;
    }
    return turn;
}

direction_angle measure_direction(graph const& solved, node_id from, node_id to)
{
    return compute_direction_angle(subtract(get_node(solved, to).position, get_node(solved, from).position));
}

// The fallback, walking the face to the right of the wall by geometry alone: at each node the neighbour after the
// arrival, counter-clockwise.
face_trace trace_face_by_geometry(graph const& solved, node_id start, node_id second, std::size_t limit)
{
    face_adjacency const linked = build_adjacency(solved);
    std::vector<node_id> face{start};
    node_id previous = start;
    node_id current = second;
    while (current != start)
    {
        face.push_back(current);
        std::optional<node_id> const next = find_next_neighbour(find_at_node(linked, current), previous);
        if (!next)
        {
            return geometry_error_kind::untraceable_face;
        }
        previous = current;
        current = *next;
        if (face.size() > limit)
        {
            return geometry_error_kind::untraceable_face;
        }
    }
    return face;
}

// The exterior edges, then the interior edges, each pair of nodes once.
face_adjacency build_adjacency(graph const& solved)
{
    face_adjacency_draft draft;
    for (int id = 0; id < solved.num_exterior_nodes; ++id)
    {
        record_edge(solved, edge_id{id}, draft);
    }
    for (auto const& interior : solved.interior_edges)
    {
        record_edge(solved, interior.edge_id, draft);
    }
    for (auto& entry : draft.linked)
    {
        sort_stably(std::span<face_neighbour>{entry.second},
                    [](face_neighbour const& first, face_neighbour const& second) {
                        return (first.angle.value - second.angle.value) < 0;
                    });
    }
    return std::move(draft.linked);
}

void record_edge(graph const& solved, edge_id id, face_adjacency_draft& draft)
{
    edge const& recorded = get_edge(solved, id);
    std::optional<node_id> const target = find_bounding_target(recorded);
    if (!target)
    {
        return;
    }
    connect_nodes(solved, recorded.source, *target, draft);
}

void connect_nodes(graph const& solved, node_id source, node_id target, face_adjacency_draft& draft)
{
    std::pair<int, int> const key =
        source.value < target.value ? std::pair{source.value, target.value} : std::pair{target.value, source.value};
    bool const is_new_pair = draft.connected.insert(key).second;
    if (!is_new_pair)
    {
        return;
    }
    link_nodes(solved, source, target, draft.linked);
    link_nodes(solved, target, source, draft.linked);
}

void link_nodes(graph const& solved, node_id from, node_id to, face_adjacency& linked)
{
    linked[from.value].push_back(face_neighbour{.node = to, .angle = measure_direction(solved, from, to)});
}

// None where the node has no neighbour, or does not list the one the walk arrived from.
std::optional<node_id> find_next_neighbour(std::span<face_neighbour const> neighbours, node_id previous)
{
    auto const arrival =
        std::ranges::find_if(neighbours, [previous](face_neighbour const& listed) { return listed.node == previous; });
    if (arrival == neighbours.end())
    {
        return std::nullopt;
    }
    auto const arrival_index = static_cast<std::size_t>(std::ranges::distance(neighbours.begin(), arrival));
    return neighbours[(arrival_index + 1) % neighbours.size()].node;
}
}

#include "fp_guard_end.h"
