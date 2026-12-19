#include "fp_guard.h"

#include "causality_check.h"

#include "arrival.h"
#include "edge_queries.h"
#include "fusion_probe.h"
#include "fusion_probe_definition.h"
#include "geometry_roles.h"
#include "hypotenuse.h"
#include "number_semantics.h"
#include "planar_geometry.h"
#include "segment.h"
#include "skeleton_solver/diagnostic.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/floor_lengths.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/normalisation.h"
#include "skeleton_solver/strong_value.h"
#include "skeleton_solver/vector2.h"
#include "tolerance_constants.h"
#include "tolerances.h"
#include "vector_math.h"
#include "wall_time.h"

#include <cmath>
#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace skeleton_solver::detail
{
using source_arrival = strong_value<struct source_arrival_tag, arrival>;
using target_arrival = strong_value<struct target_arrival_tag, arrival>;
using travel_vector = strong_value<struct travel_vector_tag, vector2>;
using wall_clearance = strong_value<struct wall_clearance_tag, double>;

// The bar each oracle holds a defect to, and the carry of the graph's lengths into the unit space it is stated in.
struct causality_bar
{
    perceptual_floor_length floor;
    to_unit_factor to_unit;
};

// An interior edge that has a target.
struct edge_travel
{
    node_id source;
    node_id target;
    vector2 basis;
};

[[nodiscard]] double read_weight_or_unit(graph const& solved, std::size_t wall);
[[nodiscard]] std::optional<arrival> derive_arrival(graph const& solved, std::size_t at);
[[nodiscard]] std::vector<std::optional<arrival>> derive_arrivals(graph const& solved);
[[nodiscard]] std::optional<arrival> find_arrival(std::span<std::optional<arrival> const> arrivals, node_id found);
[[nodiscard]] std::optional<edge_travel> find_travel(graph const& solved, edge_id id);
[[nodiscard]] std::optional<vector2> find_displacement(graph const& solved, edge_travel travel);
[[nodiscard]] std::optional<vector2> find_basis(graph const& solved, edge_id id);
[[nodiscard]] std::vector<segment> make_wall_segments(graph const& solved);
[[nodiscard]] double find_slowest_weight(graph const& solved);
[[nodiscard]] double find_nearest_wall_distance(std::span<segment const> walls, vector2 position);
[[nodiscard]] std::string_view describe_causality_violation(causality_oracle oracle);
[[nodiscard]] diagnostic make_violation(causality_oracle oracle, std::variant<edge_id, node_id> element,
                                        double magnitude);
[[nodiscard]] std::optional<double> measure_offset_defect(source_arrival source, target_arrival target,
                                                          causality_bar bar);
[[nodiscard]] std::optional<double> measure_clearance_defect(arrival dated, wall_clearance clearance,
                                                             edge_weight slowest, causality_bar bar);
[[nodiscard]] std::optional<double> measure_direction_defect(travel_vector travel, bisector_basis basis,
                                                             causality_bar bar);
[[nodiscard]] std::optional<double> measure_rate_defect(bisector_basis own, clockwise_basis clockwise,
                                                        widdershins_basis widdershins, sine_bar resolution);
[[nodiscard]] bool is_antiparallel(clockwise_basis clockwise, widdershins_basis widdershins, sine_bar resolution);
void add_offset_violations(graph const& solved, std::span<std::optional<arrival> const> arrivals, causality_bar bar,
                           std::vector<diagnostic>& found);
void add_clearance_violations(graph const& solved, std::span<std::optional<arrival> const> arrivals, causality_bar bar,
                              std::vector<diagnostic>& found);
void add_direction_violations(graph const& solved, causality_bar bar, std::vector<diagnostic>& found);
void add_rate_violations(graph const& solved, sine_bar resolution, std::vector<diagnostic>& found);

SKELETON_SOLVER_DEFINE_FUSION_PROBE(causality_check_avoids_fusion)

std::vector<diagnostic> find_causality_violations(graph const& solved, perceptual_floor_length floor,
                                                  to_unit_factor to_unit)
{
    causality_bar const bar{.floor = floor, .to_unit = to_unit};
    std::vector<std::optional<arrival>> const arrivals = derive_arrivals(solved);
    std::vector<diagnostic> found;
    add_offset_violations(solved, arrivals, bar, found);
    add_clearance_violations(solved, arrivals, bar, found);
    add_direction_violations(solved, bar, found);
    add_rate_violations(solved, compute_angular_resolution(floor), found);
    return found;
}

double read_weight_or_unit(graph const& solved, std::size_t wall)
{
    if (wall < solved.exterior_weights.size())
    {
        return get_weight(solved, exterior_id{static_cast<int>(wall)});
    }
    return 1;
}

std::optional<arrival> derive_arrival(graph const& solved, std::size_t at)
{
    if (at < static_cast<std::size_t>(solved.num_exterior_nodes))
    {
        return arrival{.distance = arrival_distance{0}, .weight = edge_weight{read_weight_or_unit(solved, at)}};
    }
    std::optional<exterior_id> const wall = find_dating_wall(solved, node_id{static_cast<int>(at)});
    if (!wall)
    {
        return std::nullopt;
    }
    double const distance = distance_to_wall_line(solved, *wall, solved.nodes[at].position);
    return arrival{.distance = arrival_distance{distance},
                   .weight = edge_weight{read_weight_or_unit(solved, static_cast<std::size_t>(wall->value))}};
}

std::vector<std::optional<arrival>> derive_arrivals(graph const& solved)
{
    std::vector<std::optional<arrival>> arrivals;
    arrivals.reserve(solved.nodes.size());
    for (std::size_t at = 0; at < solved.nodes.size(); ++at)
    {
        arrivals.push_back(derive_arrival(solved, at));
    }
    return arrivals;
}

std::optional<arrival> find_arrival(std::span<std::optional<arrival> const> arrivals, node_id found)
{
    auto const index = static_cast<std::size_t>(found.value);
    if (index < arrivals.size())
    {
        return arrivals[index];
    }
    return std::nullopt;
}

std::optional<edge_travel> find_travel(graph const& solved, edge_id id)
{
    auto const index = static_cast<std::size_t>(id.value);
    if (index >= solved.edges.size() || !solved.edges[index].target)
    {
        return std::nullopt;
    }
    edge const& found = solved.edges[index];
    return edge_travel{.source = found.source, .target = *found.target, .basis = found.basis};
}

std::optional<vector2> find_displacement(graph const& solved, edge_travel travel)
{
    auto const from = static_cast<std::size_t>(travel.source.value);
    auto const to = static_cast<std::size_t>(travel.target.value);
    if (from >= solved.nodes.size() || to >= solved.nodes.size())
    {
        return std::nullopt;
    }
    return subtract(solved.nodes[to].position, solved.nodes[from].position);
}

std::optional<vector2> find_basis(graph const& solved, edge_id id)
{
    auto const index = static_cast<std::size_t>(id.value);
    if (index < solved.edges.size())
    {
        return solved.edges[index].basis;
    }
    return std::nullopt;
}

std::vector<segment> make_wall_segments(graph const& solved)
{
    auto const exterior_count = static_cast<std::size_t>(solved.num_exterior_nodes);
    std::size_t const count = solved.edges.size() < exterior_count ? solved.edges.size() : exterior_count;
    std::vector<segment> walls;
    walls.reserve(count);
    for (std::size_t wall = 0; wall < count; ++wall)
    {
        walls.push_back(make_wall_segment(solved, exterior_id{static_cast<int>(wall)}));
    }
    return walls;
}

double find_slowest_weight(graph const& solved)
{
    std::vector<double> weights;
    for (std::size_t wall = 0; wall < static_cast<std::size_t>(solved.num_exterior_nodes); ++wall)
    {
        weights.push_back(read_weight_or_unit(solved, wall));
    }
    return minimum_of(weights);
}

double find_nearest_wall_distance(std::span<segment const> walls, vector2 position)
{
    double nearest = positive_infinity;
    for (segment const& wall : walls)
    {
        nearest = minimum(nearest, compute_distance_to_segment(position, wall));
    }
    return nearest;
}

std::string_view describe_causality_violation(causality_oracle oracle)
{
    // No default, so that a new oracle fails to compile until it has its sentence.
    switch (oracle)
    {
    case causality_oracle::offset:
        return std::string_view{"An interior edge runs backwards in time beyond the perceptual floor."};
    case causality_oracle::clearance:
        return std::string_view{"An interior node lies where the wavefront had already passed by its date."};
    case causality_oracle::direction:
        return std::string_view{"An interior edge ends behind its own source along its basis."};
    case causality_oracle::rate:
        return std::string_view{"An interior edge runs backwards through the wavefront against its clockwise parent."};
    }
    return std::string_view{"A causality oracle reported a violation that has no name."};
}

diagnostic make_violation(causality_oracle oracle, std::variant<edge_id, node_id> element, double magnitude)
{
    return diagnostic{
        .kind = diagnostic_kind::causality_violation,
        .detail = std::string{describe_causality_violation(oracle)},
        .causality = causality_detail{.oracle = oracle, .element_id = element, .magnitude = magnitude},
    };
}

std::optional<double> measure_offset_defect(source_arrival source, target_arrival target, causality_bar bar)
{
    arrival const from = source.value;
    arrival const to = target.value;
    double const unit_source = from.distance.value * bar.to_unit.value;
    double const unit_target = to.distance.value * bar.to_unit.value;
    double const crossed_source = unit_source * to.weight.value;
    double const crossed_target = unit_target * from.weight.value;
    double const faster = minimum(from.weight.value, to.weight.value);
    if (crossed_target < crossed_source - bar.floor.value * faster)
    {
        return (crossed_source - crossed_target) / faster;
    }
    return std::nullopt;
}

std::optional<double> measure_clearance_defect(arrival dated, wall_clearance clearance, edge_weight slowest,
                                               causality_bar bar)
{
    double const unit_offset = dated.distance.value * bar.to_unit.value;
    double const unit_clearance = clearance.value * bar.to_unit.value;
    double const reached = unit_offset * slowest.value;
    double const standing = unit_clearance * dated.weight.value;
    double const faster = minimum(dated.weight.value, slowest.value);
    if (reached > standing + bar.floor.value * faster)
    {
        return (reached - standing) / faster;
    }
    return std::nullopt;
}

std::optional<double> measure_direction_defect(travel_vector travel, bisector_basis basis, causality_bar bar)
{
    vector2 const step = travel.value;
    double const length = compute_hypotenuse(step.x, step.y);
    if (length * bar.to_unit.value <= bar.floor.value)
    {
        return std::nullopt;
    }
    double const alignment = dot(vector2{.x = step.x / length, .y = step.y / length}, basis.value);
    if (alignment > 0)
    {
        return std::nullopt;
    }
    return -alignment * length * bar.to_unit.value;
}

std::optional<double> measure_rate_defect(bisector_basis own, clockwise_basis clockwise, widdershins_basis widdershins,
                                          sine_bar resolution)
{
    double const rate = cross(own.value, clockwise.value);
    if (rate < 0 && !is_antiparallel(clockwise, widdershins, resolution))
    {
        return -rate;
    }
    return std::nullopt;
}

bool is_antiparallel(clockwise_basis clockwise, widdershins_basis widdershins, sine_bar resolution)
{
    vector2 const against = negate(widdershins.value);
    bool const is_same_way = dot(clockwise.value, against) > 0;
    double const sine = std::fabs(cross(clockwise.value, against));
    double const bar = resolution.value * compute_hypotenuse(clockwise.value.x, clockwise.value.y)
                       * compute_hypotenuse(against.x, against.y);
    bool const is_within_bar = sine < bar;
    return is_same_way && is_within_bar;
}

void add_offset_violations(graph const& solved, std::span<std::optional<arrival> const> arrivals, causality_bar bar,
                           std::vector<diagnostic>& found)
{
    for (interior_edge const& interior : solved.interior_edges)
    {
        std::optional<edge_travel> const travel = find_travel(solved, interior.edge_id);
        if (!travel)
        {
            continue;
        }
        std::optional<arrival> const source = find_arrival(arrivals, travel->source);
        std::optional<arrival> const target = find_arrival(arrivals, travel->target);
        if (!source || !target)
        {
            continue;
        }
        std::optional<double> const defect =
            measure_offset_defect(source_arrival{*source}, target_arrival{*target}, bar);
        if (defect)
        {
            found.push_back(make_violation(causality_oracle::offset, interior.edge_id, *defect));
        }
    }
}

void add_clearance_violations(graph const& solved, std::span<std::optional<arrival> const> arrivals, causality_bar bar,
                              std::vector<diagnostic>& found)
{
    std::vector<segment> const walls = make_wall_segments(solved);
    edge_weight const slowest{find_slowest_weight(solved)};
    for (auto at = static_cast<std::size_t>(solved.num_exterior_nodes); at < solved.nodes.size(); ++at)
    {
        std::optional<arrival> const dated = find_arrival(arrivals, node_id{static_cast<int>(at)});
        if (!dated)
        {
            continue;
        }
        wall_clearance const clearance{find_nearest_wall_distance(walls, solved.nodes[at].position)};
        std::optional<double> const defect = measure_clearance_defect(*dated, clearance, slowest, bar);
        if (defect)
        {
            found.push_back(make_violation(causality_oracle::clearance, node_id{static_cast<int>(at)}, *defect));
        }
    }
}

void add_direction_violations(graph const& solved, causality_bar bar, std::vector<diagnostic>& found)
{
    for (interior_edge const& interior : solved.interior_edges)
    {
        std::optional<edge_travel> const travel = find_travel(solved, interior.edge_id);
        std::optional<vector2> const step = travel ? find_displacement(solved, *travel) : std::nullopt;
        if (!travel || !step)
        {
            continue;
        }
        std::optional<double> const defect =
            measure_direction_defect(travel_vector{*step}, bisector_basis{travel->basis}, bar);
        if (defect)
        {
            found.push_back(make_violation(causality_oracle::direction, interior.edge_id, *defect));
        }
    }
}

void add_rate_violations(graph const& solved, sine_bar resolution, std::vector<diagnostic>& found)
{
    for (interior_edge const& interior : solved.interior_edges)
    {
        std::optional<vector2> const own = find_basis(solved, interior.edge_id);
        std::optional<vector2> const clockwise = find_basis(solved, interior.clockwise_parent.value);
        std::optional<vector2> const widdershins = find_basis(solved, interior.widdershins_parent.value);
        if (!own || !clockwise || !widdershins)
        {
            continue;
        }
        std::optional<double> const defect = measure_rate_defect(bisector_basis{*own}, clockwise_basis{*clockwise},
                                                                 widdershins_basis{*widdershins}, resolution);
        if (defect)
        {
            found.push_back(make_violation(causality_oracle::rate, interior.edge_id, *defect));
        }
    }
}
}

#include "fp_guard_end.h"
