#include "fp_guard.h"

#include "holed_guard.h"

#include "diagnostic_construction.h"
#include "edge_queries.h"
#include "fusion_probe.h"
#include "fusion_probe_definition.h"
#include "geometry_roles.h"
#include "hypotenuse.h"
#include "membership.h"
#include "number_semantics.h"
#include "segment.h"
#include "skeleton_solver/diagnostic.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/floor_lengths.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/vector2.h"
#include "stable_sort.h"
#include "wall_time.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <map>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

namespace skeleton_solver::detail
{
inline constexpr std::string_view holed_self_loop_sentence =
    "An interior edge that is not culled is a self-loop: it has no length, adds no cycle and blocks nothing.";
inline constexpr std::string_view holed_components_sentence =
    "The interior edges that are not culled do not form one connected component.";
inline constexpr std::string_view holed_cycle_rank_sentence =
    "The interior edges that are not culled have a cycle rank other than the hole count.";
inline constexpr std::string_view holed_wall_pairs_sentence =
    "An arc is recorded with different pairs of walls, where an arc separates exactly two faces.";
inline constexpr std::string_view holed_equal_time_sentence =
    "An interior node is not at one time from the walls that meet there, beyond the perceptual floor.";
inline constexpr std::string_view holed_time_order_sentence =
    "An interior edge that is not culled ends earlier than it starts, beyond the perceptual floor.";
inline constexpr std::string_view holed_planarity_sentence =
    "Two arcs cross at a point inside both, each arc's ends beyond the perceptual floor from the other's line.";

using arc_walls = std::array<exterior_id, 2>;             // the lower wall, then the higher
using arc_key = std::array<int, 2>;                       // the arc's ends' ids, the lower first
using node_walls = std::vector<std::vector<exterior_id>>; // by node id, distinct; empty where no interior edge meets

struct guard_arc // Arc
{
    std::array<node_id, 2> ends;  // the lower id, then the higher
    std::vector<arc_walls> walls; // each record's, distinct, in first-seen order
    edge_id lowest_edge;          // the lowest interior edge id recording it
};

struct arc_union // by node id; a node no arc touches stays its own parent and is counted nowhere
{
    std::vector<node_id> parents;
    std::vector<bool> touched;
};

struct arc_line // one of `segments` in planarityViolations, less its length
{
    segment ends;
    vector2 unit; // from `ends.start` towards `ends.end`
};

struct guard_arcs
{
    std::vector<guard_arc> arcs; // in first-seen order
    std::size_t self_loop_count{};
};

template <typename Id>
[[nodiscard]] std::array<Id, 2> order_ids(Id first, Id second);
[[nodiscard]] guard_arcs find_guard_arcs(graph const& solved); // arcsOf
void add_arc_record(guard_arc& arc, interior_edge recorded);
void add_topology_violations(graph const& solved, guard_arcs const& found_arcs, std::vector<diagnostic>& found);
[[nodiscard]] arc_union make_arc_union(std::size_t node_count);
[[nodiscard]] node_id find_arc_root(arc_union& joined, node_id start);
void join_arc_ends(arc_union& joined, std::array<node_id, 2> ends);
[[nodiscard]] node_walls find_walls_at_nodes(graph const& solved); // wallsAtNodes
void add_node_walls(node_walls& walls_at, node_id met, interior_edge recorded);
[[nodiscard]] wall_reading read_wall(graph const& solved, node_id at, exterior_id wall); // arrivalAt
[[nodiscard]] std::vector<wall_reading> read_walls_at(graph const& solved, node_id at,
                                                      std::span<exterior_id const> walls);
[[nodiscard]] bool is_off_equal_time(std::span<wall_reading const> readings, perceptual_floor_length floor);
[[nodiscard]] bool is_later_beyond_floor(wall_reading later, std::span<wall_reading const> readings,
                                         perceptual_floor_length floor);
void add_equal_time_violations(graph const& solved, node_walls const& walls_at, perceptual_floor_length floor,
                               std::vector<diagnostic>& found);
[[nodiscard]] wall_reading read_node_time(graph const& solved, node_walls const& walls_at, node_id at); // timeOf
void add_time_order_violations(graph const& solved, node_walls const& walls_at, perceptual_floor_length floor,
                               std::vector<diagnostic>& found);
[[nodiscard]] std::vector<arc_line> make_arc_lines(graph const& solved, std::span<guard_arc const> arcs,
                                                   perceptual_floor_length floor);
[[nodiscard]] double measure_across(arc_line line, vector2 point);
[[nodiscard]] bool is_separated(std::array<double, 2> across, perceptual_floor_length floor);
[[nodiscard]] bool do_lines_cross(std::array<arc_line, 2> lines, perceptual_floor_length floor);
void add_crossings_of_first(std::span<arc_line const> lines, perceptual_floor_length floor,
                            std::vector<diagnostic>& found);
void add_planarity_violations(graph const& solved, std::span<guard_arc const> arcs, perceptual_floor_length floor,
                              std::vector<diagnostic>& found);
[[nodiscard]] std::size_t to_node_slot(node_id id);

SKELETON_SOLVER_DEFINE_FUSION_PROBE(holed_guard_avoids_fusion)

double measure_gap_on_faster_wall(later_wall_reading later, earlier_wall_reading earlier)
{
    wall_reading const late = later.value;
    wall_reading const early = earlier.value;
    return (late.distance * early.weight.value - early.distance * late.weight.value)
           / minimum(late.weight.value, early.weight.value);
}

std::vector<diagnostic> find_holed_violations(graph const& solved, perceptual_floor_length floor)
{
    guard_arcs const found_arcs = find_guard_arcs(solved);
    node_walls const walls_at = find_walls_at_nodes(solved);
    std::vector<diagnostic> found;
    add_topology_violations(solved, found_arcs, found);
    add_equal_time_violations(solved, walls_at, floor, found);
    add_time_order_violations(solved, walls_at, floor, found);
    add_planarity_violations(solved, found_arcs.arcs, floor, found);
    return found;
}

template <typename Id>
std::array<Id, 2> order_ids(Id first, Id second)
{
    if (second.value < first.value)
    {
        return {second, first};
    }
    return {first, second};
}

std::size_t to_node_slot(node_id id)
{
    return static_cast<std::size_t>(id.value);
}

// An edge with no target is unresolved, which `unresolved_edges` already reports.
guard_arcs find_guard_arcs(graph const& solved)
{
    guard_arcs found{.arcs = {}, .self_loop_count = 0};
    std::map<arc_key, std::size_t> arc_at;
    for (interior_edge const& interior : solved.interior_edges)
    {
        edge const& recorded = get_edge(solved, interior.edge_id);
        bool const is_skipped = interior.culled || !recorded.target;
        if (is_skipped)
        {
            continue;
        }
        if (*recorded.target == recorded.source)
        {
            ++found.self_loop_count;
            continue;
        }
        std::array<node_id, 2> const ends = order_ids(recorded.source, *recorded.target);
        std::size_t const place =
            arc_at.try_emplace(arc_key{ends[0].value, ends[1].value}, found.arcs.size()).first->second;
        if (place == found.arcs.size())
        {
            found.arcs.push_back(guard_arc{.ends = ends, .walls = {}, .lowest_edge = interior.edge_id});
        }
        add_arc_record(found.arcs[place], interior);
    }
    return found;
}

void add_arc_record(guard_arc& arc, interior_edge recorded)
{
    arc_walls const walls =
        order_ids(to_exterior_id(recorded.clockwise_parent.value), to_exterior_id(recorded.widdershins_parent.value));
    if (!contains_value(arc.walls, walls))
    {
        arc.walls.push_back(walls);
    }
    if (recorded.edge_id.value < arc.lowest_edge.value)
    {
        arc.lowest_edge = recorded.edge_id;
    }
}

// The union counts components and cycle rank, which no order of joining changes (decision 45).
void add_topology_violations(graph const& solved, guard_arcs const& found_arcs, std::vector<diagnostic>& found)
{
    for (std::size_t counted = 0; counted < found_arcs.self_loop_count; ++counted)
    {
        found.push_back(make_diagnostic(diagnostic_kind::holed_unculled_self_loop, holed_self_loop_sentence));
    }
    arc_union joined = make_arc_union(solved.nodes.size());
    for (guard_arc const& arc : found_arcs.arcs)
    {
        join_arc_ends(joined, arc.ends);
    }
    std::ptrdiff_t node_count = 0;
    std::ptrdiff_t components = 0;
    for (std::size_t slot = 0; slot < joined.parents.size(); ++slot)
    {
        bool const is_root = joined.touched[slot] && to_node_slot(joined.parents[slot]) == slot;
        node_count += joined.touched[slot] ? 1 : 0;
        components += is_root ? 1 : 0;
    }
    if (components != 1)
    {
        found.push_back(make_diagnostic(diagnostic_kind::holed_topology_violation, holed_components_sentence));
    }
    std::ptrdiff_t const cycle_rank = std::ssize(found_arcs.arcs) - node_count + components;
    std::ptrdiff_t const hole_count = std::ssize(solved.loops) - 1;
    if (cycle_rank != hole_count)
    {
        found.push_back(make_diagnostic(diagnostic_kind::holed_topology_violation, holed_cycle_rank_sentence));
    }
    for (guard_arc const& arc : found_arcs.arcs)
    {
        if (arc.walls.size() > 1)
        {
            found.push_back(make_diagnostic(diagnostic_kind::holed_topology_violation, holed_wall_pairs_sentence));
        }
    }
}

arc_union make_arc_union(std::size_t node_count)
{
    arc_union made{.parents = {}, .touched = std::vector<bool>(node_count, false)};
    for (std::size_t slot = 0; slot < node_count; ++slot)
    {
        made.parents.push_back(node_id{static_cast<int>(slot)});
    }
    return made;
}

// Each step climbs one parent, and a chain of parents is no longer than the nodes it holds.
node_id find_arc_root(arc_union& joined, node_id start)
{
    node_id root = start;
    for (std::size_t climbed = 0; climbed < joined.parents.size(); ++climbed)
    {
        node_id const parent = joined.parents[to_node_slot(root)];
        if (parent == root)
        {
            break;
        }
        root = parent;
    }
    joined.parents[to_node_slot(start)] = root;
    return root;
}

void join_arc_ends(arc_union& joined, std::array<node_id, 2> ends)
{
    joined.touched[to_node_slot(ends[0])] = true;
    joined.touched[to_node_slot(ends[1])] = true;
    node_id const low_root = find_arc_root(joined, ends[0]);
    node_id const high_root = find_arc_root(joined, ends[1]);
    joined.parents[to_node_slot(low_root)] = high_root;
}

// A source with no target still counts its walls (DIFF-32).
node_walls find_walls_at_nodes(graph const& solved)
{
    node_walls walls_at(solved.nodes.size());
    for (interior_edge const& interior : solved.interior_edges)
    {
        if (interior.culled)
        {
            continue;
        }
        edge const& recorded = get_edge(solved, interior.edge_id);
        if (recorded.source.value >= solved.num_exterior_nodes)
        {
            add_node_walls(walls_at, recorded.source, interior);
        }
        bool const is_interior_target = recorded.target && recorded.target->value >= solved.num_exterior_nodes;
        if (is_interior_target)
        {
            add_node_walls(walls_at, *recorded.target, interior);
        }
    }
    return walls_at;
}

void add_node_walls(node_walls& walls_at, node_id met, interior_edge recorded)
{
    std::vector<exterior_id>& walls = walls_at[to_node_slot(met)];
    for (exterior_id const wall :
         {to_exterior_id(recorded.clockwise_parent.value), to_exterior_id(recorded.widdershins_parent.value)})
    {
        if (!contains_value(walls, wall))
        {
            walls.push_back(wall);
        }
    }
}

wall_reading read_wall(graph const& solved, node_id at, exterior_id wall)
{
    return wall_reading{.distance = distance_to_wall_line(solved, wall, get_node(solved, at).position),
                        .weight = edge_weight{get_weight(solved, wall)}};
}

std::vector<wall_reading> read_walls_at(graph const& solved, node_id at, std::span<exterior_id const> walls)
{
    std::vector<exterior_id> ordered(walls.begin(), walls.end());
    sort_stably(std::span<exterior_id>{ordered},
                [](exterior_id first, exterior_id second) { return first.value < second.value; });
    std::vector<wall_reading> readings;
    std::ranges::transform(ordered, std::back_inserter(readings),
                           [&solved, at](exterior_id wall) { return read_wall(solved, at, wall); });
    return readings;
}

bool is_later_beyond_floor(wall_reading later, std::span<wall_reading const> readings, perceptual_floor_length floor)
{
    for (wall_reading const earlier : readings)
    {
        if (measure_gap_on_faster_wall(later_wall_reading{later}, earlier_wall_reading{earlier}) > floor.value)
        {
            return true;
        }
    }
    return false;
}

// Upstream keeps the largest gap for its detail, which names no number here (node 7 24), so the first one found
// decides.
bool is_off_equal_time(std::span<wall_reading const> readings, perceptual_floor_length floor)
{
    for (wall_reading const later : readings)
    {
        if (is_later_beyond_floor(later, readings, floor))
        {
            return true;
        }
    }
    return false;
}

void add_equal_time_violations(graph const& solved, node_walls const& walls_at, perceptual_floor_length floor,
                               std::vector<diagnostic>& found)
{
    for (auto at = static_cast<std::size_t>(solved.num_exterior_nodes); at < walls_at.size(); ++at)
    {
        std::vector<wall_reading> const readings = read_walls_at(solved, node_id{static_cast<int>(at)}, walls_at[at]);
        if (is_off_equal_time(readings, floor))
        {
            found.push_back(make_diagnostic(diagnostic_kind::holed_equal_time_violation, holed_equal_time_sentence));
        }
    }
}

// An exterior node, or one no interior edge meets, stands at time 0.
wall_reading read_node_time(graph const& solved, node_walls const& walls_at, node_id at)
{
    std::vector<exterior_id> const& walls = walls_at[to_node_slot(at)];
    bool const is_undated = at.value < solved.num_exterior_nodes || walls.empty();
    if (is_undated)
    {
        return wall_reading{.distance = 0, .weight = edge_weight{1}};
    }
    return read_wall(solved, at, *std::ranges::min_element(walls, {}, &exterior_id::value));
}

void add_time_order_violations(graph const& solved, node_walls const& walls_at, perceptual_floor_length floor,
                               std::vector<diagnostic>& found)
{
    for (interior_edge const& interior : solved.interior_edges)
    {
        edge const& recorded = get_edge(solved, interior.edge_id);
        bool const is_skipped = interior.culled || !recorded.target || *recorded.target == recorded.source;
        if (is_skipped)
        {
            continue;
        }
        wall_reading const from = read_node_time(solved, walls_at, recorded.source);
        wall_reading const to = read_node_time(solved, walls_at, *recorded.target);
        if (measure_gap_on_faster_wall(later_wall_reading{from}, earlier_wall_reading{to}) > floor.value)
        {
            found.push_back(make_diagnostic(diagnostic_kind::holed_time_order_violation, holed_time_order_sentence));
        }
    }
}

std::vector<arc_line> make_arc_lines(graph const& solved, std::span<guard_arc const> arcs,
                                     perceptual_floor_length floor)
{
    std::vector<arc_line> lines;
    for (guard_arc const& arc : arcs)
    {
        vector2 const from = get_node(solved, arc.ends[0]).position;
        vector2 const to = get_node(solved, arc.ends[1]).position;
        double const along_x = to.x - from.x;
        double const along_y = to.y - from.y;
        double const length = compute_hypotenuse_slow(along_x, along_y);
        if (length > floor.value)
        {
            lines.push_back(arc_line{.ends = segment{.start = segment_start{from}, .end = segment_end{to}},
                                     .unit = vector2{.x = along_x / length, .y = along_y / length}});
        }
    }
    return lines;
}

double measure_across(arc_line line, vector2 point)
{
    vector2 const from = line.ends.start.value;
    vector2 const unit = line.unit;
    return (point.x - from.x) * unit.y - (point.y - from.y) * unit.x;
}

bool is_separated(std::array<double, 2> across, perceptual_floor_length floor)
{
    bool const is_first_clear = std::fabs(across[0]) > floor.value;
    bool const is_second_clear = std::fabs(across[1]) > floor.value;
    bool const are_opposite = (across[0] > 0) != (across[1] > 0);
    return is_first_clear && is_second_clear && are_opposite;
}

bool do_lines_cross(std::array<arc_line, 2> lines, perceptual_floor_length floor)
{
    arc_line const first = lines[0];
    arc_line const second = lines[1];
    double const second_start = measure_across(first, second.ends.start.value);
    double const second_end = measure_across(first, second.ends.end.value);
    double const first_start = measure_across(second, first.ends.start.value);
    double const first_end = measure_across(second, first.ends.end.value);
    return is_separated({second_start, second_end}, floor) && is_separated({first_start, first_end}, floor);
}

void add_crossings_of_first(std::span<arc_line const> lines, perceptual_floor_length floor,
                            std::vector<diagnostic>& found)
{
    for (std::size_t other = 1; other < lines.size(); ++other)
    {
        if (do_lines_cross({lines[0], lines[other]}, floor))
        {
            found.push_back(make_diagnostic(diagnostic_kind::holed_planarity_violation, holed_planarity_sentence));
        }
    }
}

void add_planarity_violations(graph const& solved, std::span<guard_arc const> arcs, perceptual_floor_length floor,
                              std::vector<diagnostic>& found)
{
    std::vector<arc_line> const lines = make_arc_lines(solved, arcs, floor);
    for (std::size_t first = 0; first < lines.size(); ++first)
    {
        add_crossings_of_first(std::span<arc_line const>{lines}.subspan(first), floor, found);
    }
}
}

#include "fp_guard_end.h"
