#include "fp_guard.h"

#include "flat_rings.h"

#include "edge_queries.h"
#include "fusion_probe.h"
#include "fusion_probe_definition.h"
#include "geometry_roles.h"
#include "loop_crossing.h"
#include "membership.h"
#include "number_semantics.h"
#include "planar_geometry.h"
#include "ring_components.h"
#include "segment.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/floor_lengths.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/vector2.h"
#include "solver_state.h"
#include "stable_sort.h"
#include "step_failure.h"
#include "tolerance_constants.h"
#include "vector_math.h"
#include "wall_time.h"
#include "wavefront_member.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <optional>
#include <span>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver::detail
{
// clusterIntoNodes
struct node_clusters
{
    std::vector<vector2> nodes;
    std::vector<plan_node> node_of; // by ring index
};

// FrontSpan: a piece of a ring's segment between two plan nodes, on the front of `wall`.
struct front_span
{
    plan_node from;
    plan_node to;
    exterior_id wall;
};

// A node that cuts a segment, at its distance along the segment from its start.
struct span_cut
{
    plan_node node;
    double along;
};

struct level_member
{
    edge_id id;
    plan_node node;
};

// A level member and the index in the stretches of the one it runs along, if any.
struct level_run
{
    level_member member;
    std::optional<std::size_t> stretch;
};

// A level member that runs along a stretch, and that stretch's index.
struct located_level
{
    level_member member;
    std::size_t stretch{};
};

// LevelRuns
struct level_runs
{
    std::vector<level_end> level_ends;
    ridge_stretches ridges;
};

[[nodiscard]] std::size_t to_node_index(plan_node node);
[[nodiscard]] bool is_level_member(solver_state const& state, edge_id id); // isLevel
[[nodiscard]] double measure_off_front(solver_state const& state, exterior_id wall, vector2 point,
                                       layer_time time); // offFront
[[nodiscard]] std::optional<std::size_t> find_node_within(std::span<vector2 const> seeds, vector2 position,
                                                          perceptual_floor_length floor);
[[nodiscard]] node_clusters cluster_into_nodes(std::span<vector2 const> positions, perceptual_floor_length floor);
[[nodiscard]] step_result<std::vector<flat_stretch>> find_line_stretches(solver_state const& state,
                                                                         wavefront_ring const& ring,
                                                                         node_clusters const& clusters,
                                                                         layer_time time);
[[nodiscard]] std::vector<front_span> list_front_segments(graph const& solved, wavefront_ring const& ring,
                                                          std::span<plan_node const> node_of);
[[nodiscard]] step_result<std::vector<front_span>> find_front_segments(solver_state const& state,
                                                                       wavefront_ring const& ring,
                                                                       node_clusters const& clusters,
                                                                       layer_time time); // frontSegments
[[nodiscard]] bool is_any_segment_against_wall(solver_state const& state, std::span<front_span const> segments,
                                               std::span<vector2 const> nodes);
[[nodiscard]] bool is_segment_off_front(solver_state const& state, front_span segment, std::span<vector2 const> nodes,
                                        layer_time time);
[[nodiscard]] bool is_any_segment_off_front(solver_state const& state, std::span<front_span const> segments,
                                            std::span<vector2 const> nodes, layer_time time);
[[nodiscard]] std::vector<span_cut> find_span_cuts(front_span segment, std::span<vector2 const> nodes,
                                                   perceptual_floor_length floor);
[[nodiscard]] std::vector<front_span> cut_into_pieces(std::span<front_span const> segments,
                                                      std::span<vector2 const> nodes,
                                                      perceptual_floor_length floor); // piecesOf
[[nodiscard]] bool is_same_node_pair(front_span first, front_span second);
[[nodiscard]] std::vector<std::vector<front_span>> group_by_node_pair(std::span<front_span const> pieces);
[[nodiscard]] bool are_any_walls_not_antiparallel(solver_state const& state,
                                                  std::span<std::vector<front_span> const> pairs);
[[nodiscard]] step_result<std::vector<flat_stretch>> find_stretches(solver_state const& state,
                                                                    std::span<front_span const> pieces); // stretchesOf
[[nodiscard]] bool do_parallel_stretches_overlap(solver_state const& state, segment first, segment second);
[[nodiscard]] bool do_stretches_meet(solver_state const& state, flat_stretch first, flat_stretch second,
                                     std::span<vector2 const> nodes); // stretchesMeet
[[nodiscard]] bool does_stretch_meet_later(solver_state const& state, std::span<flat_stretch const> stretches,
                                           std::size_t index, std::span<vector2 const> nodes);
[[nodiscard]] bool do_any_stretches_meet(solver_state const& state, std::span<flat_stretch const> stretches,
                                         std::span<vector2 const> nodes);
[[nodiscard]] bool is_any_wall_off_line(solver_state const& state, std::span<flat_stretch const> stretches);
[[nodiscard]] bool is_any_node_off_line(solver_state const& state, std::span<flat_stretch const> stretches,
                                        std::span<vector2 const> nodes);
[[nodiscard]] bool is_any_stretch_under_bar(solver_state const& state, std::span<flat_stretch const> stretches,
                                            std::span<vector2 const> nodes);
[[nodiscard]] std::optional<step_failure_kind> find_shape_failure(solver_state const& state,
                                                                  std::span<flat_stretch const> stretches,
                                                                  std::span<vector2 const> nodes); // stretchShape
[[nodiscard]] std::vector<level_member> find_level_members(solver_state const& state, wavefront_ring const& ring,
                                                           std::span<plan_node const> node_of);
[[nodiscard]] bool has_old_level(std::span<level_member const> levels, newborn_ids const& newborn);
[[nodiscard]] std::optional<std::size_t> find_level_stretch(solver_state const& state, level_member member,
                                                            std::span<flat_stretch const> stretches);
[[nodiscard]] std::vector<located_level> list_located_levels(std::span<level_run const> runs);
[[nodiscard]] step_result<level_runs> find_level_runs(solver_state const& state, std::span<level_member const> levels,
                                                      std::span<flat_stretch const> stretches); // levelRuns

SKELETON_SOLVER_DEFINE_FUSION_PROBE(flat_rings_avoids_fusion)

step_result<flat_ring_plan> find_flat_ring_plan(solver_state const& state, wavefront_ring const& ring,
                                                layer_reading const& at, std::span<vector2 const> polygon)
{
    node_clusters clusters = cluster_into_nodes(polygon, state.tolerances.floor);
    step_result<std::vector<flat_stretch>> found = find_line_stretches(state, ring, clusters, at.time);
    if (std::holds_alternative<step_failure_kind>(found))
    {
        return std::get<step_failure_kind>(found);
    }
    std::vector<flat_stretch> stretches = std::get<std::vector<flat_stretch>>(std::move(found));
    std::vector<level_member> const levels = find_level_members(state, ring, clusters.node_of);
    if (has_old_level(levels, at.newborn))
    {
        return step_failure_kind::flat_level_not_newborn;
    }
    // A ring of one node has no stretch, so its level members end where they stand.
    step_result<level_runs> runs =
        clusters.nodes.size() == 1 ? step_result<level_runs>{level_runs{}} : find_level_runs(state, levels, stretches);
    if (std::holds_alternative<step_failure_kind>(runs))
    {
        return std::get<step_failure_kind>(runs);
    }
    level_runs located = std::get<level_runs>(std::move(runs));
    return flat_ring_plan{.ring = ring,
                          .nodes = std::move(clusters.nodes),
                          .node_of = std::move(clusters.node_of),
                          .stretches = std::move(stretches),
                          .level_ends = std::move(located.level_ends),
                          .ridges = std::move(located.ridges)};
}

std::size_t to_node_index(plan_node node)
{
    return static_cast<std::size_t>(node.value);
}

bool is_level_member(solver_state const& state, edge_id id)
{
    interior_edge const& member = get_interior_edge(state.graph, id);
    return are_walls_antiparallel(state, member.clockwise_parent, member.widdershins_parent);
}

double measure_off_front(solver_state const& state, exterior_id wall, vector2 point, layer_time time)
{
    return inward_distance_from_wall(state.graph, wall, point) - get_weight(state.graph, wall) * time.value;
}

std::optional<std::size_t> find_node_within(std::span<vector2 const> seeds, vector2 position,
                                            perceptual_floor_length floor)
{
    for (std::size_t index = 0; index < seeds.size(); ++index)
    {
        if (size_of_vector(subtract(seeds[index], position)) <= floor.value)
        {
            return index;
        }
    }
    return std::nullopt;
}

// Each member joins the first node whose seed lies within the floor of it, in ring order, or seeds a new node.
node_clusters cluster_into_nodes(std::span<vector2 const> positions, perceptual_floor_length floor)
{
    node_clusters clusters;
    for (vector2 const position : positions)
    {
        std::optional<std::size_t> const joined = find_node_within(clusters.nodes, position, floor);
        if (!joined.has_value())
        {
            clusters.nodes.push_back(position);
        }
        clusters.node_of.push_back(plan_node{static_cast<int>(joined.value_or(clusters.nodes.size() - 1))});
    }
    return clusters;
}

// A ring whose members all fall in one node has no segment and no stretch.
step_result<std::vector<flat_stretch>> find_line_stretches(solver_state const& state, wavefront_ring const& ring,
                                                           node_clusters const& clusters, layer_time time)
{
    if (clusters.nodes.size() <= 1)
    {
        return std::vector<flat_stretch>{};
    }
    step_result<std::vector<front_span>> const segments = find_front_segments(state, ring, clusters, time);
    if (std::holds_alternative<step_failure_kind>(segments))
    {
        return std::get<step_failure_kind>(segments);
    }
    std::vector<front_span> const pieces =
        cut_into_pieces(std::get<std::vector<front_span>>(segments), clusters.nodes, state.tolerances.floor);
    step_result<std::vector<flat_stretch>> covered = find_stretches(state, pieces);
    if (std::holds_alternative<step_failure_kind>(covered))
    {
        return covered;
    }
    std::optional<step_failure_kind> const misshapen =
        find_shape_failure(state, std::get<std::vector<flat_stretch>>(covered), clusters.nodes);
    if (misshapen.has_value())
    {
        return *misshapen;
    }
    return covered;
}

// Each segment runs from a member's node to its clockwise neighbour's, on the member's clockwise parent's front.
std::vector<front_span> list_front_segments(graph const& solved, wavefront_ring const& ring,
                                            std::span<plan_node const> node_of)
{
    std::vector<front_span> segments;
    std::size_t const count = ring.value.size();
    for (std::size_t index = 0; index < count; ++index)
    {
        std::size_t const next = (index + 1) % count;
        if (node_of[index] != node_of[next])
        {
            segments.push_back(front_span{
                .from = node_of[index], .to = node_of[next], .wall = get_clockwise_parent(solved, ring.value[index])});
        }
    }
    return segments;
}

// Every segment is tested against its wall's basis before any against its wall's front.
step_result<std::vector<front_span>> find_front_segments(solver_state const& state, wavefront_ring const& ring,
                                                         node_clusters const& clusters, layer_time time)
{
    std::vector<front_span> segments = list_front_segments(state.graph, ring, clusters.node_of);
    if (is_any_segment_against_wall(state, segments, clusters.nodes))
    {
        return step_failure_kind::flat_segment_against_wall;
    }
    if (is_any_segment_off_front(state, segments, clusters.nodes, time))
    {
        return step_failure_kind::flat_segment_off_front;
    }
    return segments;
}

bool is_any_segment_against_wall(solver_state const& state, std::span<front_span const> segments,
                                 std::span<vector2 const> nodes)
{
    for (front_span const segment : segments)
    {
        vector2 const direction = subtract(nodes[to_node_index(segment.to)], nodes[to_node_index(segment.from)]);
        if (!are_directions_same(direction, get_wall_basis(state.graph, segment.wall).value,
                                 state.tolerances.resolution))
        {
            return true;
        }
    }
    return false;
}

// A NaN offset passes, as upstream's written comparison has it.
bool is_segment_off_front(solver_state const& state, front_span segment, std::span<vector2 const> nodes,
                          layer_time time)
{
    for (plan_node const end : std::array<plan_node, 2>{segment.from, segment.to})
    {
        double const off = measure_off_front(state, segment.wall, nodes[to_node_index(end)], time);
        if (std::fabs(off) > state.tolerances.floor.value)
        {
            return true;
        }
    }
    return false;
}

bool is_any_segment_off_front(solver_state const& state, std::span<front_span const> segments,
                              std::span<vector2 const> nodes, layer_time time)
{
    for (front_span const tested : segments)
    {
        if (is_segment_off_front(state, tested, nodes, time))
        {
            return true;
        }
    }
    return false;
}

// The other nodes within the floor of the segment's line and more than the floor from both its ends, along it.
std::vector<span_cut> find_span_cuts(front_span segment, std::span<vector2 const> nodes, perceptual_floor_length floor)
{
    vector2 const start = nodes[to_node_index(segment.from)];
    vector2 const span = subtract(nodes[to_node_index(segment.to)], start);
    double const length = size_of_vector(span);
    std::vector<span_cut> cuts;
    for (std::size_t index = 0; index < nodes.size(); ++index)
    {
        plan_node const node{static_cast<int>(index)};
        double const along = dot(subtract(nodes[index], start), span) / length;
        double const off = std::fabs(cross(span, subtract(nodes[index], start))) / length;
        bool const is_end = node == segment.from || node == segment.to;
        bool const is_cut = !is_end && off <= floor.value && along > floor.value && along < length - floor.value;
        if (is_cut)
        {
            cuts.push_back(span_cut{.node = node, .along = along});
        }
    }
    sort_stably(std::span<span_cut>{cuts},
                [](span_cut const& first, span_cut const& second) { return first.along - second.along < 0; });
    return cuts;
}

std::vector<front_span> cut_into_pieces(std::span<front_span const> segments, std::span<vector2 const> nodes,
                                        perceptual_floor_length floor)
{
    std::vector<front_span> pieces;
    for (front_span const segment : segments)
    {
        plan_node from = segment.from;
        for (span_cut const& cut : find_span_cuts(segment, nodes, floor))
        {
            pieces.push_back(front_span{.from = from, .to = cut.node, .wall = segment.wall});
            from = cut.node;
        }
        pieces.push_back(front_span{.from = from, .to = segment.to, .wall = segment.wall});
    }
    return pieces;
}

// Upstream keys a pair by its lower and higher node.
bool is_same_node_pair(front_span first, front_span second)
{
    bool const is_same_way = first.from == second.from && first.to == second.to;
    bool const is_other_way = first.from == second.to && first.to == second.from;
    return is_same_way || is_other_way;
}

// The pieces on each pair of nodes, the pairs in first-seen order.
std::vector<std::vector<front_span>> group_by_node_pair(std::span<front_span const> pieces)
{
    std::vector<std::vector<front_span>> pairs;
    for (front_span const piece : pieces)
    {
        auto const found = std::ranges::find_if(
            pairs, [piece](std::vector<front_span> const& covers) { return is_same_node_pair(covers.front(), piece); });
        if (found == pairs.end())
        {
            pairs.push_back(std::vector<front_span>{piece});
        }
        else
        {
            found->push_back(piece);
        }
    }
    return pairs;
}

bool are_any_walls_not_antiparallel(solver_state const& state, std::span<std::vector<front_span> const> pairs)
{
    for (std::vector<front_span> const& covers : pairs)
    {
        if (!are_walls_antiparallel(state, clockwise_parent_id{to_edge_id(covers[0].wall)},
                                    widdershins_parent_id{to_edge_id(covers[1].wall)}))
        {
            return true;
        }
    }
    return false;
}

// Each clause is tested over every pair before the next.
step_result<std::vector<flat_stretch>> find_stretches(solver_state const& state, std::span<front_span const> pieces)
{
    std::vector<std::vector<front_span>> const pairs = group_by_node_pair(pieces);
    if (std::ranges::any_of(pairs, [](std::vector<front_span> const& covers) { return covers.size() != 2; }))
    {
        return step_failure_kind::flat_stretch_cover_count;
    }
    if (std::ranges::any_of(pairs,
                            [](std::vector<front_span> const& covers) { return covers[0].from == covers[1].from; }))
    {
        return step_failure_kind::flat_stretch_same_way;
    }
    if (are_any_walls_not_antiparallel(state, pairs))
    {
        return step_failure_kind::flat_stretch_walls_not_antiparallel;
    }
    std::vector<flat_stretch> stretches;
    for (std::vector<front_span> const& covers : pairs)
    {
        stretches.push_back(flat_stretch{.from = covers[0].from,
                                         .to = covers[0].to,
                                         .clockwise_wall = clockwise_parent_id{to_edge_id(covers[0].wall)},
                                         .widdershins_wall = widdershins_parent_id{to_edge_id(covers[1].wall)}});
    }
    return stretches;
}

// Stretches read as parallel meet where they overlap by more than the floor along a common line.
bool do_parallel_stretches_overlap(solver_state const& state, segment first, segment second)
{
    double const floor = state.tolerances.floor.value;
    vector2 const a = first.start.value;
    vector2 const along = subtract(first.end.value, a);
    double const length = size_of_vector(along);
    if (std::fabs(cross(along, subtract(second.start.value, a))) / length > floor)
    {
        return false;
    }
    double const p = dot(subtract(second.start.value, a), along) / length;
    double const q = dot(subtract(second.end.value, a), along) / length;
    return minimum(length, maximum(p, q)) - maximum(0, minimum(p, q)) > floor;
}

// Two stretches whose directions lie within the angular resolution of each other are read as parallel.
bool do_stretches_meet(solver_state const& state, flat_stretch first, flat_stretch second,
                       std::span<vector2 const> nodes)
{
    segment const first_line{.start = segment_start{nodes[to_node_index(first.from)]},
                             .end = segment_end{nodes[to_node_index(first.to)]}};
    segment const second_line{.start = segment_start{nodes[to_node_index(second.from)]},
                              .end = segment_end{nodes[to_node_index(second.to)]}};
    vector2 const along = subtract(first_line.end.value, first_line.start.value);
    vector2 const other = subtract(second_line.end.value, second_line.start.value);
    if (is_sine_below(along, other, state.tolerances.resolution))
    {
        return do_parallel_stretches_overlap(state, first_line, second_line);
    }
    std::optional<segment_intersection> const crossing = intersect_segments(first_line, second_line);
    if (!crossing.has_value())
    {
        return false;
    }
    bool const touches_first_end =
        is_endpoint_touch(crossing->first.value, segment_length{size_of_vector(along)}, state.tolerances.floor);
    bool const touches_second_end =
        is_endpoint_touch(crossing->second.value, segment_length{size_of_vector(other)}, state.tolerances.floor);
    return !(touches_first_end && touches_second_end);
}

bool does_stretch_meet_later(solver_state const& state, std::span<flat_stretch const> stretches, std::size_t index,
                             std::span<vector2 const> nodes)
{
    for (std::size_t later = index + 1; later < stretches.size(); ++later)
    {
        if (do_stretches_meet(state, stretches[index], stretches[later], nodes))
        {
            return true;
        }
    }
    return false;
}

// Pairs in order: each stretch against every later one.
bool do_any_stretches_meet(solver_state const& state, std::span<flat_stretch const> stretches,
                           std::span<vector2 const> nodes)
{
    for (std::size_t index = 0; index < stretches.size(); ++index)
    {
        if (does_stretch_meet_later(state, stretches, index, nodes))
        {
            return true;
        }
    }
    return false;
}

// The first stretch's clockwise wall gives the line.
bool is_any_wall_off_line(solver_state const& state, std::span<flat_stretch const> stretches)
{
    graph const& solved = state.graph;
    vector2 const line_basis = get_wall_basis(solved, to_exterior_id(stretches.front().clockwise_wall.value)).value;
    for (flat_stretch const stretch : stretches)
    {
        vector2 const clockwise = get_wall_basis(solved, to_exterior_id(stretch.clockwise_wall.value)).value;
        vector2 const widdershins = get_wall_basis(solved, to_exterior_id(stretch.widdershins_wall.value)).value;
        bool const is_off = !is_sine_below(clockwise, line_basis, state.tolerances.resolution)
                            || !is_sine_below(widdershins, line_basis, state.tolerances.resolution);
        if (is_off)
        {
            return true;
        }
    }
    return false;
}

bool is_any_node_off_line(solver_state const& state, std::span<flat_stretch const> stretches,
                          std::span<vector2 const> nodes)
{
    flat_stretch const line = stretches.front();
    vector2 const line_start = nodes[to_node_index(line.from)];
    vector2 const line_direction = subtract(nodes[to_node_index(line.to)], line_start);
    for (vector2 const node : nodes)
    {
        double const off =
            std::fabs(cross(line_direction, subtract(node, line_start))) / size_of_vector(line_direction);
        if (off > state.tolerances.floor.value)
        {
            return true;
        }
    }
    return false;
}

// A NaN length is short, as upstream's written comparison has it.
bool is_any_stretch_under_bar(solver_state const& state, std::span<flat_stretch const> stretches,
                              std::span<vector2 const> nodes)
{
    for (flat_stretch const measured : stretches)
    {
        double const length =
            size_of_vector(subtract(nodes[to_node_index(measured.to)], nodes[to_node_index(measured.from)]));
        if (!(length > flat_stretch_bar_floors * state.tolerances.floor.value))
        {
            return true;
        }
    }
    return false;
}

// Every node ends a stretch by construction, so the count alone decides the tree; a tree has a first stretch.
std::optional<step_failure_kind> find_shape_failure(solver_state const& state, std::span<flat_stretch const> stretches,
                                                    std::span<vector2 const> nodes)
{
    if (do_any_stretches_meet(state, stretches, nodes))
    {
        return step_failure_kind::flat_stretches_meet;
    }
    if (stretches.size() != nodes.size() - 1)
    {
        return step_failure_kind::flat_not_a_tree;
    }
    bool const is_wall_off_line = is_any_wall_off_line(state, stretches);
    bool const is_node_off_line = is_any_node_off_line(state, stretches, nodes);
    if (is_wall_off_line || is_node_off_line)
    {
        return step_failure_kind::flat_not_one_line;
    }
    if (is_any_stretch_under_bar(state, stretches, nodes))
    {
        return step_failure_kind::flat_stretch_under_bar;
    }
    return std::nullopt;
}

std::vector<level_member> find_level_members(solver_state const& state, wavefront_ring const& ring,
                                             std::span<plan_node const> node_of)
{
    std::vector<level_member> levels;
    for (std::size_t index = 0; index < ring.value.size(); ++index)
    {
        if (is_level_member(state, ring.value[index]))
        {
            levels.push_back(level_member{.id = ring.value[index], .node = node_of[index]});
        }
    }
    return levels;
}

bool has_old_level(std::span<level_member const> levels, newborn_ids const& newborn)
{
    return std::ranges::any_of(
        levels, [&newborn](level_member const member) { return !contains_value(newborn.value, member.id); });
}

// The first stretch at the member's node whose walls are its parents, its clockwise parent being the wall of the way
// away from its node.
std::optional<std::size_t> find_level_stretch(solver_state const& state, level_member member,
                                              std::span<flat_stretch const> stretches)
{
    interior_edge const& parents = get_interior_edge(state.graph, member.id);
    edge_id const clockwise = parents.clockwise_parent.value;
    edge_id const widdershins = parents.widdershins_parent.value;
    auto const runs_along = [member, clockwise, widdershins](flat_stretch const& candidate) {
        bool const runs_from = candidate.from == member.node && candidate.clockwise_wall.value == clockwise
                               && candidate.widdershins_wall.value == widdershins;
        bool const runs_to = candidate.to == member.node && candidate.widdershins_wall.value == clockwise
                             && candidate.clockwise_wall.value == widdershins;
        return runs_from || runs_to;
    };
    auto const found = std::ranges::find_if(stretches, runs_along);
    if (found == stretches.end())
    {
        return std::nullopt;
    }
    return static_cast<std::size_t>(std::distance(stretches.begin(), found));
}

std::vector<located_level> list_located_levels(std::span<level_run const> runs)
{
    std::vector<located_level> located;
    for (level_run const& run : runs)
    {
        if (run.stretch.has_value())
        {
            located.push_back(located_level{.member = run.member, .stretch = *run.stretch});
        }
    }
    return located;
}

// Each clause is tested over every level member before the next; at most one runs each way along a stretch.
step_result<level_runs> find_level_runs(solver_state const& state, std::span<level_member const> levels,
                                        std::span<flat_stretch const> stretches)
{
    std::vector<level_run> runs;
    for (level_member const member : levels)
    {
        runs.push_back(level_run{.member = member, .stretch = find_level_stretch(state, member, stretches)});
    }
    if (std::ranges::any_of(runs, [](level_run const& run) { return !run.stretch.has_value(); }))
    {
        return step_failure_kind::flat_level_off_stretch;
    }
    std::vector<bool> runs_forward_along(stretches.size(), false);
    std::vector<bool> runs_backward_along(stretches.size(), false);
    std::vector<level_end> level_ends;
    for (located_level const run : list_located_levels(runs))
    {
        std::size_t const index = run.stretch;
        flat_stretch const stretch = stretches[index];
        bool const runs_forward = stretch.from == run.member.node;
        std::vector<bool>& way = runs_forward ? runs_forward_along : runs_backward_along;
        if (way[index])
        {
            return step_failure_kind::flat_level_doubled;
        }
        way[index] = true;
        level_ends.push_back(level_end{.member = run.member.id, .end = runs_forward ? stretch.to : stretch.from});
    }
    std::vector<flat_stretch> ridges;
    for (std::size_t index = 0; index < stretches.size(); ++index)
    {
        if (!runs_forward_along[index] && !runs_backward_along[index])
        {
            ridges.push_back(stretches[index]);
        }
    }
    return level_runs{.level_ends = std::move(level_ends), .ridges = ridge_stretches{std::move(ridges)}};
}
}

#include "fp_guard_end.h"
