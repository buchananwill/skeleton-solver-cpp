#include "fp_guard.h"

#include "causality_check.h"

#include "arrival.h"
#include "causality_readers.h"
#include "edge_queries.h"
#include "fusion_probe.h"
#include "fusion_probe_definition.h"
#include "geometry_roles.h"
#include "hypotenuse.h"
#include "number_semantics.h"
#include "segment.h"
#include "skeleton_solver/diagnostic.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/floor_lengths.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/normalisation.h"
#include "skeleton_solver/strong_value.h"
#include "skeleton_solver/vector2.h"
#include "tolerances.h"
#include "vector_math.h"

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

std::string_view describe_causality_violation(causality_oracle oracle)
{
    switch (oracle)
    {
    case causality_oracle::offset:
        return "An interior edge runs backwards in time beyond the perceptual floor.";
    case causality_oracle::clearance:
        return "An interior node lies where the wavefront had already passed by its date.";
    case causality_oracle::direction:
        return "An interior edge ends behind its own source along its basis.";
    case causality_oracle::rate:
        return "An interior edge runs backwards through the wavefront against its clockwise parent.";
    }
    return "A causality oracle reported a violation that has no name.";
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
    double const length = compute_hypotenuse_slow(step.x, step.y);
    if (length * bar.to_unit.value <= bar.floor.value)
    {
        return std::nullopt;
    }
    double const alignment = dot(vector2{.x = step.x / length, .y = step.y / length}, basis.value);
    // A NaN alignment is not above zero, so it violates (decision 37).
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
    bool const is_backwards = rate < 0 && !is_antiparallel(clockwise, widdershins, resolution);
    if (is_backwards)
    {
        return -rate;
    }
    return std::nullopt;
}

// Upstream's expression with `compute_hypotenuse_slow`, never `is_sine_below` (its root of squares differs, decision
// 38).
bool is_antiparallel(clockwise_basis clockwise, widdershins_basis widdershins, sine_bar resolution)
{
    vector2 const against = negate(widdershins.value);
    bool const is_same_way = dot(clockwise.value, against) > 0;
    double const sine = std::fabs(cross(clockwise.value, against));
    double const bar = resolution.value * compute_hypotenuse_slow(clockwise.value.x, clockwise.value.y)
                       * compute_hypotenuse_slow(against.x, against.y);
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
        bool const is_undated = !source || !target;
        if (is_undated)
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
        node_id const dated_node{static_cast<int>(at)};
        std::optional<arrival> const dated = find_arrival(arrivals, dated_node);
        if (!dated)
        {
            continue;
        }
        wall_clearance const clearance{find_nearest_wall_distance(walls, get_node(solved, dated_node).position)};
        std::optional<double> const defect = measure_clearance_defect(*dated, clearance, slowest, bar);
        if (defect)
        {
            found.push_back(make_violation(causality_oracle::clearance, dated_node, *defect));
        }
    }
}

void add_direction_violations(graph const& solved, causality_bar bar, std::vector<diagnostic>& found)
{
    for (interior_edge const& interior : solved.interior_edges)
    {
        std::optional<edge_travel> const travel = find_travel(solved, interior.edge_id);
        std::optional<vector2> const step = travel ? find_displacement(solved, *travel) : std::nullopt;
        if (!step)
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
        bool const is_unread = !own || !clockwise || !widdershins;
        if (is_unread)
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
