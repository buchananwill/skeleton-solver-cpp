#include "fp_guard.h"

#include "wall_runs.h"

#include "direction_angle.h"
#include "edge_queries.h"
#include "exterior_graph.h"
#include "fusion_probe_definition.h"
#include "geometry_fusion_probe.h"
#include "hypotenuse.h"
#include "ring.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/strip_options.h"
#include "skeleton_solver/vector2.h"
#include "tolerance_constants.h"
#include "vector_math.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iterator>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace skeleton_solver::detail
{
struct junction_choice
{
    std::optional<std::size_t> junction; // the run the junction follows
    double flattest = positive_infinity;
};

SKELETON_SOLVER_DEFINE_FUSION_PROBE(wall_runs_avoids_fusion)

// exteriorEdgeEnd: the wall's own target, which the shape check has found present and in range.
[[nodiscard]] node_id find_wall_end(graph const& solved, exterior_id wall);
// groupLoopIntoRuns
[[nodiscard]] std::vector<wall_run> group_loop_runs(graph const& solved, loop around,
                                                    same_run_predicate const& same_run);
[[nodiscard]] std::vector<bool> ask_merges_with_next(graph const& solved, loop around,
                                                     same_run_predicate const& same_run);
[[nodiscard]] std::size_t find_first_run_start(std::vector<bool> const& merged_with_next);
[[nodiscard]] wall_run list_loop_walls(loop around);
[[nodiscard]] std::vector<wall_run> split_loop_runs(loop around, std::vector<bool> const& merged_with_next);
// mergeShortRunsOfLoop
[[nodiscard]] std::vector<wall_run> merge_loop_runs(graph const& solved, std::vector<wall_run> merged, double floor);
[[nodiscard]] double measure_run(graph const& solved, wall_run const& run);
[[nodiscard]] std::optional<std::size_t> find_flattest_junction(graph const& solved, std::span<wall_run const> merged,
                                                                std::span<double const> lengths, double floor);
[[nodiscard]] junction_choice offer_junction(graph const& solved, std::span<wall_run const> merged,
                                             junction_choice choice, std::size_t candidate);
// bendAfter: how far from straight the junction between run `index` and its successor bends.
[[nodiscard]] double measure_bend_after(graph const& solved, std::span<wall_run const> merged, std::size_t index);

std::vector<wall_run> group_runs(graph const& solved, same_run_predicate const& same_run)
{
    std::vector<wall_run> runs;
    for (loop const& around : solved.loops)
    {
        std::ranges::move(group_loop_runs(solved, around, same_run), std::back_inserter(runs));
    }
    return runs;
}

std::vector<wall_run> merge_short_runs(graph const& solved, std::vector<wall_run> runs,
                                       skeleton_solver::min_edge_length floor)
{
    if (!(floor.value > 0))
    {
        return runs;
    }
    std::vector<std::vector<wall_run>> runs_of_loop(solved.loops.size());
    for (wall_run& run : runs)
    {
        auto const slot = static_cast<std::size_t>(find_loop(solved, run.front()).value);
        runs_of_loop[slot].push_back(std::move(run));
    }
    std::vector<wall_run> merged;
    for (std::vector<wall_run>& loop_runs : runs_of_loop)
    {
        std::ranges::move(merge_loop_runs(solved, std::move(loop_runs), floor.value), std::back_inserter(merged));
    }
    return merged;
}

interior_angle compute_interior_angle(graph const& solved, incoming_wall incoming, outgoing_wall outgoing)
{
    vector2 const vertex = get_node(solved, find_wall_end(solved, incoming.value)).position;
    vector2 const before = get_node(solved, to_node_id(incoming.value)).position;
    vector2 const after = get_node(solved, find_wall_end(solved, outgoing.value)).position;

    double const to_before = compute_direction_angle(subtract(before, vertex)).value;
    double const to_after = compute_direction_angle(subtract(after, vertex)).value;
    double angle = to_after - to_before;
    // Each loop is bounded: the difference of two angles in [-pi, pi] lies in [-2 pi, 2 pi], or is NaN.
    while (angle <= 0)
    {
        angle += pi * 2;
    }
    while (angle > pi * 2)
    {
        angle -= pi * 2;
    }
    return interior_angle{angle};
}

wall_length compute_wall_length(graph const& solved, exterior_id wall)
{
    vector2 const from = get_node(solved, to_node_id(wall)).position;
    vector2 const to = get_node(solved, find_wall_end(solved, wall)).position;
    return wall_length{compute_hypotenuse_slow(to.x - from.x, to.y - from.y)};
}

node_id find_wall_end(graph const& solved, exterior_id wall)
{
    return *get_edge(solved, to_edge_id(wall)).target;
}

std::vector<wall_run> group_loop_runs(graph const& solved, loop around, same_run_predicate const& same_run)
{
    if (around.count <= 0)
    {
        return {};
    }
    if (around.count == 1)
    {
        return {wall_run{around.start}};
    }
    std::vector<bool> const merged_with_next = ask_merges_with_next(solved, around, same_run);
    if (std::ranges::all_of(merged_with_next, std::identity{}))
    {
        return {list_loop_walls(around)};
    }
    return split_loop_runs(around, merged_with_next);
}

std::vector<bool> ask_merges_with_next(graph const& solved, loop around, same_run_predicate const& same_run)
{
    std::vector<bool> merged_with_next;
    for (int local = 0; local < around.count; ++local)
    {
        exterior_id const wall{around.start.value + local};
        exterior_id const next = get_adjacent_exterior_edge(solved, wall, ring_direction::clockwise);
        merged_with_next.push_back(same_run ? same_run(wall, next) : false);
    }
    return merged_with_next;
}

std::size_t find_first_run_start(std::vector<bool> const& merged_with_next)
{
    ring_size const count{merged_with_next.size()};
    for (std::size_t local = 0; local < count.value; ++local)
    {
        if (!merged_with_next[get_previous_index(local, count)])
        {
            return local;
        }
    }
    return 0;
}

wall_run list_loop_walls(loop around)
{
    wall_run walls;
    for (int local = 0; local < around.count; ++local)
    {
        walls.emplace_back(around.start.value + local);
    }
    return walls;
}

std::vector<wall_run> split_loop_runs(loop around, std::vector<bool> const& merged_with_next)
{
    std::size_t const count = merged_with_next.size();
    std::size_t const first = find_first_run_start(merged_with_next);
    std::vector<wall_run> runs;
    wall_run run;
    for (std::size_t step = 0; step < count; ++step)
    {
        std::size_t const local = (first + step) % count;
        run.emplace_back(around.start.value + static_cast<int>(local));
        if (!merged_with_next[local])
        {
            runs.push_back(std::move(run));
            run = {};
        }
    }
    if (!run.empty())
    {
        runs.push_back(std::move(run));
    }
    return runs;
}

std::vector<wall_run> merge_loop_runs(graph const& solved, std::vector<wall_run> merged, double floor)
{
    std::vector<double> lengths;
    for (wall_run const& run : merged)
    {
        lengths.push_back(measure_run(solved, run));
    }
    // Each pass absorbs one run, so the passes number fewer than the runs.
    while (merged.size() > 2)
    {
        std::optional<std::size_t> const junction = find_flattest_junction(solved, merged, lengths, floor);
        if (!junction)
        {
            return merged;
        }
        std::size_t const absorbed = get_next_index(*junction, ring_size{merged.size()});
        merged[*junction].insert(merged[*junction].end(), merged[absorbed].begin(), merged[absorbed].end());
        lengths[*junction] += lengths[absorbed];
        merged.erase(merged.begin() + static_cast<std::ptrdiff_t>(absorbed));
        lengths.erase(lengths.begin() + static_cast<std::ptrdiff_t>(absorbed));
    }
    return merged;
}

double measure_run(graph const& solved, wall_run const& run)
{
    double total = 0;
    for (exterior_id const wall : run)
    {
        total += compute_wall_length(solved, wall).value;
    }
    return total;
}

std::optional<std::size_t> find_flattest_junction(graph const& solved, std::span<wall_run const> merged,
                                                  std::span<double const> lengths, double floor)
{
    ring_size const count{merged.size()};
    junction_choice choice{};
    for (std::size_t index = 0; index < count.value; ++index)
    {
        if (lengths[index] >= floor)
        {
            continue;
        }
        choice = offer_junction(solved, merged, choice, get_previous_index(index, count));
        choice = offer_junction(solved, merged, choice, index);
    }
    return choice.junction;
}

junction_choice offer_junction(graph const& solved, std::span<wall_run const> merged, junction_choice choice,
                               std::size_t candidate)
{
    double const bend = measure_bend_after(solved, merged, candidate);
    if (bend < choice.flattest)
    {
        return junction_choice{.junction = candidate, .flattest = bend};
    }
    return choice;
}

double measure_bend_after(graph const& solved, std::span<wall_run const> merged, std::size_t index)
{
    exterior_id const incoming = merged[index].back();
    exterior_id const outgoing = merged[get_next_index(index, ring_size{merged.size()})].front();
    return std::fabs(compute_interior_angle(solved, incoming_wall{incoming}, outgoing_wall{outgoing}).value - pi);
}
}

#include "fp_guard_end.h"
