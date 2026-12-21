#include "fp_guard.h"

#include "arrivals.h"

#include "arrival.h"
#include "edge_queries.h"
#include "fusion_probe.h"
#include "fusion_probe_definition.h"
#include "geometry_roles.h"
#include "number_semantics.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "tolerance_constants.h"
#include "vector_math.h"
#include "wall_queries.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <vector>

namespace skeleton_solver::detail
{
[[nodiscard]] double compute_moment_bar(double left, double right);                 // momentBar
[[nodiscard]] double cross_multiply(arrival_distance distance, edge_weight weight); // upstream's d1 * w2 and d2 * w1

SKELETON_SOLVER_DEFINE_FUSION_PROBE(arrivals_avoids_fusion)

double get_time(arrival read)
{
    return read.distance.value / read.weight.value;
}

double get_source_offset(graph const& solved, edge_id bisector)
{
    if (get_edge_rank(solved, bisector) != edge_rank::secondary)
    {
        return 0.0;
    }
    edge_id const parent = to_edge_id(get_clockwise_parent(solved, bisector));
    normalised_vector const separation =
        normalise_vector(subtract(get_source_position(solved, bisector), get_source_position(solved, parent)));
    return project_to_perpendicular(separation_basis{separation.direction},
                                    get_wall_basis(solved, to_exterior_id(parent)), separation.length);
}

arrival make_arrival(graph const& solved, edge_id bisector, ray_distance along)
{
    exterior_id const parent = get_clockwise_parent(solved, bisector);
    double const source_offset = get_source_offset(solved, bisector);
    double const rate = compute_rate_against_wall(solved, bisector, parent);
    double const travel = is_offset_rate_zero(rate) ? 0.0 : along.value * rate;
    return arrival{.distance = arrival_distance{source_offset + travel},
                   .weight = edge_weight{get_weight(solved, parent)}};
}

arrival make_birth_arrival(graph const& solved, edge_id bisector)
{
    return arrival{.distance = arrival_distance{get_source_offset(solved, bisector)},
                   .weight = edge_weight{get_weight(solved, get_clockwise_parent(solved, bisector))}};
}

std::optional<arrival> find_node_birth_arrival(graph const& solved, node_id dated)
{
    if (dated.value < solved.num_exterior_nodes)
    {
        return arrival{.distance = arrival_distance{0.0}, .weight = edge_weight{1.0}};
    }
    std::vector<edge_id> const& outgoing = get_node(solved, dated).out_edges.value;
    auto const interior = std::ranges::find_if(
        outgoing, [&solved](edge_id id) { return get_edge_rank(solved, id) != edge_rank::exterior; });
    if (interior == outgoing.end())
    {
        return std::nullopt;
    }
    return make_birth_arrival(solved, *interior);
}

arrival get_later_arrival(arrival first, arrival second)
{
    double const left = cross_multiply(first.distance, second.weight);
    double const right = cross_multiply(second.distance, first.weight);
    return left >= right ? first : second;
}

arrival_order compare_arrivals(arrival first, arrival second, simultaneity_window_length window)
{
    double const left = cross_multiply(first.distance, second.weight);
    double const right = cross_multiply(second.distance, first.weight);
    double const difference = left - right;
    bool const is_one_moment =
        difference == 0 || std::fabs(difference) < window.value * minimum(first.weight.value, second.weight.value);
    if (is_one_moment)
    {
        return arrival_order::same;
    }
    return difference < 0 ? arrival_order::earlier : arrival_order::later;
}

arrival_order compare_by_arrival(arrival first, arrival second)
{
    return compare_arrivals(first, second, simultaneity_window_length{0.0});
}

bool do_arrivals_share_moment(arrival first, arrival second)
{
    double const left = cross_multiply(first.distance, second.weight);
    double const right = cross_multiply(second.distance, first.weight);
    return std::fabs(left - right) <= compute_moment_bar(left, right);
}

double cross_multiply(arrival_distance distance, edge_weight weight)
{
    return distance.value * weight.value;
}

double compute_moment_bar(double left, double right)
{
    return arrival_moment_ulps * double_epsilon * maximum(std::fabs(left), std::fabs(right));
}
}

#include "fp_guard_end.h"
