#include "fp_guard.h"

#include "third_fronts.h"

#include "bisection.h"
#include "coincident_events.h"
#include "collision.h"
#include "collision_event.h"
#include "cross_ring_runs.h"
#include "edge_queries.h"
#include "event_order.h"
#include "fusion_probe.h"
#include "fusion_probe_definition.h"
#include "geometry_roles.h"
#include "layer_links.h"
#include "membership.h"
#include "merge_types.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/vector2.h"
#include "solver_state.h"
#include "stable_sort.h"
#include "vector_math.h"
#include "vertex_event.h"
#include "wall_time.h"
#include "wavefront_member.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <iterator>
#include <optional>
#include <span>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver::detail
{
// How a gap's direction meets a struck wall's front.
enum class gap_bearing {
    faces,
    grazes,
    clear,
};

[[nodiscard]] bool does_merge_hold_segment_end(wavefront_segment segment, coincident_merge const& merge);
[[nodiscard]] std::vector<collision_event> find_meeting_splits(coincident_merge const& merge,
                                                               std::span<collision_event const> events);
[[nodiscard]] std::vector<wavefront_segment> list_struck_segments(std::span<collision_event const> splits);
[[nodiscard]] bool do_segments_strike_several_walls(std::span<wavefront_segment const> segments);
[[nodiscard]] std::vector<merge_run> find_placement_runs(merge_placement const& placement,
                                                         std::span<edge_id const> members);
[[nodiscard]] bool is_whole_ring_run(merge_placement const& placement, std::span<merge_run const> runs);
[[nodiscard]] std::optional<third_front_cut> find_third_front_cut(solver_state const& state,
                                                                  coincident_merge const& merge,
                                                                  merge_placement const& placement,
                                                                  std::span<wavefront_segment const> segments);
[[nodiscard]] std::optional<vector2> find_gap_direction(solver_state const& state, merge_gap gap);
[[nodiscard]] vector2 solve_gap_direction(clockwise_basis clockwise, widdershins_basis widdershins,
                                          clockwise_weight clockwise_speed, widdershins_weight widdershins_speed);
[[nodiscard]] double measure_facing_cosine(vector2 direction, wall_basis wall);
[[nodiscard]] gap_bearing read_gap_bearing(double cosine, sine_bar resolution);
[[nodiscard]] std::vector<merge_gap> list_clear_gaps(third_front_cut const& cut);
[[nodiscard]] std::array<bisection, 2> make_wall_bisections(merge_gap facing, exterior_id wall, node_id source);

SKELETON_SOLVER_DEFINE_FUSION_PROBE(third_fronts_avoids_fusion)

bool meets_third_front(collision_event const& split, coincident_merge const& merge)
{
    bool const is_member_strike = is_split_event(split) && contains_value(merge.edges, split.edges.instigator.value);
    return is_member_strike && split.struck_segment.has_value()
           && !does_merge_hold_segment_end(*split.struck_segment, merge);
}

std::optional<facing_gap> find_facing_gap(solver_state const& state, std::span<merge_gap const> gaps, exterior_id wall)
{
    wall_basis const struck = get_wall_basis(state.graph, wall);
    std::vector<facing_gap> facing;
    for (std::size_t index = 0; index < gaps.size(); ++index)
    {
        std::optional<vector2> const direction = find_gap_direction(state, gaps[index]);
        if (!direction.has_value())
        {
            return std::nullopt;
        }
        switch (read_gap_bearing(measure_facing_cosine(*direction, struck), state.tolerances.resolution))
        {
        case gap_bearing::faces:
            facing.push_back(facing_gap{static_cast<int>(index)});
            break;
        case gap_bearing::grazes:
            return std::nullopt;
        case gap_bearing::clear:
            break;
        }
    }
    return facing.size() == 1 ? std::optional<facing_gap>{facing.front()} : std::nullopt;
}

std::optional<third_front> find_third_front(solver_state const& state, coincident_merge const& merge,
                                            merge_placement const& placement, std::span<collision_event const> events)
{
    std::vector<collision_event> splits = find_meeting_splits(merge, events);
    // meets_third_front admits only a split that holds its segment, so there is one segment for each split.
    std::vector<wavefront_segment> const segments = list_struck_segments(splits);
    if (segments.empty())
    {
        return std::nullopt;
    }
    return third_front{.splits = std::move(splits), .cut = find_third_front_cut(state, merge, placement, segments)};
}

std::vector<birth_token> bear_merge_on_wall(solver_state& state, layer_links& layer, third_front_cut const& cut,
                                            wall_meeting at)
{
    std::vector<birth_token> born = bear_gaps(state, layer, list_clear_gaps(cut), at.source);
    merge_gap const facing = cut.gaps[static_cast<std::size_t>(cut.facing.value)];
    std::array<birth_token, 2> const cut_births = link_merge_gap_on_wall(
        state, layer, wall_cut{.gap = facing, .segment = cut.segment, .position = at.position.value},
        make_wall_bisections(facing, cut.segment.wall, at.source));
    born.insert(born.end(), cut_births.begin(), cut_births.end());
    return born;
}

bool does_merge_hold_segment_end(wavefront_segment segment, coincident_merge const& merge)
{
    return contains_value(merge.edges, segment.from.value) || contains_value(merge.edges, segment.to.value);
}

std::vector<collision_event> find_meeting_splits(coincident_merge const& merge, std::span<collision_event const> events)
{
    std::vector<collision_event> splits;
    std::ranges::copy_if(events, std::back_inserter(splits),
                         [&merge](collision_event const& event) { return meets_third_front(event, merge); });
    sort_stably(std::span<collision_event>{splits}, [](collision_event first, collision_event second) {
        return compare_edge_ids(first.edges, second.edges) < 0;
    });
    return splits;
}

std::vector<wavefront_segment> list_struck_segments(std::span<collision_event const> splits)
{
    std::vector<wavefront_segment> segments;
    for (collision_event const& split : splits)
    {
        if (split.struck_segment.has_value())
        {
            segments.push_back(*split.struck_segment);
        }
    }
    return segments;
}

bool do_segments_strike_several_walls(std::span<wavefront_segment const> segments)
{
    exterior_id const first_wall = segments.front().wall;
    return std::ranges::any_of(segments,
                               [first_wall](wavefront_segment segment) { return segment.wall != first_wall; });
}

// runsOf: a placement across rings is its two runs as they were read, and a ring placement the members' runs on it.
std::vector<merge_run> find_placement_runs(merge_placement const& placement, std::span<edge_id const> members)
{
    if (std::holds_alternative<cross_ring_runs>(placement))
    {
        cross_ring_runs const& runs = std::get<cross_ring_runs>(placement);
        return std::vector<merge_run>(runs.begin(), runs.end());
    }
    return find_contiguous_runs(std::get<wavefront_ring>(placement), members);
}

// Only a ring placement can be one run that is its whole ring, as a placement across rings is two runs.
bool is_whole_ring_run(merge_placement const& placement, std::span<merge_run const> runs)
{
    if (!std::holds_alternative<wavefront_ring>(placement))
    {
        return false;
    }
    std::size_t const ring_length = std::get<wavefront_ring>(placement).value.size();
    return runs.size() == 1 && runs.front().value.size() == ring_length;
}

// The refusals of decision 14 in its order; `segments` holds at least one, the first split's.
std::optional<third_front_cut> find_third_front_cut(solver_state const& state, coincident_merge const& merge,
                                                    merge_placement const& placement,
                                                    std::span<wavefront_segment const> segments)
{
    if (do_segments_strike_several_walls(segments))
    {
        return std::nullopt;
    }
    std::vector<merge_run> const runs = find_placement_runs(placement, merge.edges);
    if (is_whole_ring_run(placement, runs))
    {
        return std::nullopt;
    }
    std::vector<merge_gap> gaps = make_merge_gaps(state.graph, runs);
    wavefront_segment const segment = segments.front();
    std::optional<facing_gap> const facing = find_facing_gap(state, gaps, segment.wall);
    if (!facing.has_value())
    {
        return std::nullopt;
    }
    return third_front_cut{.gaps = std::move(gaps), .facing = *facing, .segment = segment};
}

// gapDirection: none between same-facing parallel walls of unequal weight.
std::optional<vector2> find_gap_direction(solver_state const& state, merge_gap gap)
{
    exterior_id const clockwise_wall = to_exterior_id(gap.clockwise_wall.value);
    exterior_id const widdershins_wall = to_exterior_id(gap.widdershins_wall.value);
    vector2 const clockwise = get_wall_basis(state.graph, clockwise_wall).value;
    vector2 const widdershins = get_wall_basis(state.graph, widdershins_wall).value;
    double const clockwise_speed = get_weight(state.graph, clockwise_wall);
    double const widdershins_speed = get_weight(state.graph, widdershins_wall);
    if (are_walls_antiparallel(state, gap.clockwise_wall, gap.widdershins_wall))
    {
        return clockwise;
    }
    if (are_directions_same(clockwise, widdershins, state.tolerances.resolution))
    {
        return clockwise_speed == widdershins_speed
                   ? std::optional<vector2>{scale(rotate_clockwise_90(clockwise), scale_factor{clockwise_speed})}
                   : std::nullopt;
    }
    return solve_gap_direction(clockwise_basis{clockwise}, widdershins_basis{widdershins},
                               clockwise_weight{clockwise_speed}, widdershins_weight{widdershins_speed});
}

// Cramer's solution of v . n1 = w_cw and v . n2 = w_ws, as upstream writes it.
vector2 solve_gap_direction(clockwise_basis clockwise, widdershins_basis widdershins, clockwise_weight clockwise_speed,
                            widdershins_weight widdershins_speed)
{
    vector2 const first_normal = rotate_clockwise_90(clockwise.value);
    vector2 const second_normal = rotate_clockwise_90(widdershins.value);
    double const determinant = cross(first_normal, second_normal);
    return vector2{
        .x = (clockwise_speed.value * second_normal.y - widdershins_speed.value * first_normal.y) / determinant,
        .y = (first_normal.x * widdershins_speed.value - second_normal.x * clockwise_speed.value) / determinant};
}

double measure_facing_cosine(vector2 direction, wall_basis wall)
{
    vector2 const normal = rotate_clockwise_90(wall.value);
    return dot(direction, normal) / (size_of_vector(direction) * size_of_vector(normal));
}

// A NaN cosine is neither below nor at most a bar, so it is clear.
gap_bearing read_gap_bearing(double cosine, sine_bar resolution)
{
    if (cosine < -resolution.value)
    {
        return gap_bearing::faces;
    }
    if (cosine <= resolution.value)
    {
        return gap_bearing::grazes;
    }
    return gap_bearing::clear;
}

std::vector<merge_gap> list_clear_gaps(third_front_cut const& cut)
{
    auto const facing = static_cast<std::size_t>(cut.facing.value);
    std::vector<merge_gap> clear;
    for (std::size_t index = 0; index < cut.gaps.size(); ++index)
    {
        if (index != facing)
        {
            clear.push_back(cut.gaps[index]);
        }
    }
    return clear;
}

// The two bisectors that cut the struck wall in place of the facing gap's one: towards the clockwise side, then
// towards the widdershins side.
std::array<bisection, 2> make_wall_bisections(merge_gap facing, exterior_id wall, node_id source)
{
    return {bisection{.clockwise_parent = facing.clockwise_wall,
                      .widdershins_parent = widdershins_parent_id{to_edge_id(wall)},
                      .source = source},
            bisection{.clockwise_parent = clockwise_parent_id{to_edge_id(wall)},
                      .widdershins_parent = facing.widdershins_wall,
                      .source = source}};
}
}

#include "fp_guard_end.h"
