#include "fp_guard.h"

#include "solve_causality_oracles.h"

#include "arrival.h"
#include "geometry_roles.h"
#include "hypotenuse.h"
#include "number_semantics.h"
#include "segment.h"
#include "solve_wall_count.h"
#include "tolerances.h"
#include "vector_math.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/normalisation.h>
#include <skeleton_solver/vector2.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iomanip>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge;
using skeleton_solver::edge_id;
using skeleton_solver::exterior_id;
using skeleton_solver::graph;
using skeleton_solver::interior_edge;
using skeleton_solver::node;
using skeleton_solver::perceptual_floor_length;
using skeleton_solver::to_unit_factor;
using skeleton_solver::vector2;
using skeleton_solver::detail::add;
using skeleton_solver::detail::arrival;
using skeleton_solver::detail::arrival_distance;
using skeleton_solver::detail::clockwise_basis;
using skeleton_solver::detail::compute_angular_resolution;
using skeleton_solver::detail::compute_hypotenuse_slow;
using skeleton_solver::detail::cross;
using skeleton_solver::detail::dot;
using skeleton_solver::detail::edge_weight;
using skeleton_solver::detail::maximum;
using skeleton_solver::detail::minimum;
using skeleton_solver::detail::minimum_of;
using skeleton_solver::detail::negate;
using skeleton_solver::detail::scale;
using skeleton_solver::detail::scale_factor;
using skeleton_solver::detail::segment;
using skeleton_solver::detail::segment_end;
using skeleton_solver::detail::segment_start;
using skeleton_solver::detail::sine_bar;
using skeleton_solver::detail::subtract;
using skeleton_solver::detail::widdershins_basis;

// Where a violation is measured: the unit-space bar and the carry into unit space.
struct unit_bar
{
    perceptual_floor_length floor;
    to_unit_factor to_unit;
};

using dates = std::vector<std::optional<arrival>>; // by node id

[[nodiscard]] std::string spell(double number);
[[nodiscard]] double read_weight(graph const& solved, std::size_t wall);
[[nodiscard]] dates derive_dates(graph const& solved);
[[nodiscard]] std::optional<exterior_id> find_dating_clockwise_wall(graph const& solved, node const& dated);
[[nodiscard]] std::optional<exterior_id> find_first_clockwise_parent(graph const& solved,
                                                                     std::vector<edge_id> const& ids);
[[nodiscard]] double measure_to_line(segment wall, vector2 position);
[[nodiscard]] double measure_to_segment(segment wall, vector2 position);
void add_offset_breaches(graph const& solved, dates const& dated, unit_bar bar, std::vector<std::string>& found);
void add_clearance_breaches(graph const& solved, dates const& dated, unit_bar bar, std::vector<std::string>& found);
[[nodiscard]] std::optional<segment> make_wall(graph const& solved, edge const& wall);
[[nodiscard]] std::vector<segment> list_wall_segments(graph const& solved);
[[nodiscard]] double read_slowest_weight(graph const& solved);
[[nodiscard]] double measure_nearest_wall(std::vector<segment> const& walls, vector2 position);
void add_direction_breaches(graph const& solved, unit_bar bar, std::vector<std::string>& found);
void add_rate_breaches(graph const& solved, perceptual_floor_length floor, std::vector<std::string>& found);
[[nodiscard]] bool is_antiparallel(clockwise_basis clockwise, widdershins_basis widdershins, sine_bar resolution);

std::vector<std::string> find_causality_breaches(graph const& solved, perceptual_floor_length floor,
                                                 to_unit_factor to_unit)
{
    unit_bar const bar{.floor = floor, .to_unit = to_unit};
    dates const dated = derive_dates(solved);
    std::vector<std::string> found;
    add_offset_breaches(solved, dated, bar, found);
    add_clearance_breaches(solved, dated, bar, found);
    add_direction_breaches(solved, bar, found);
    add_rate_breaches(solved, floor, found);
    return found;
}

std::string spell(double number)
{
    std::ostringstream text;
    text << std::setprecision(17) << number;
    return text.str();
}

double read_weight(graph const& solved, std::size_t wall)
{
    return wall < solved.exterior_weights.size() ? solved.exterior_weights[wall] : 1;
}

dates derive_dates(graph const& solved)
{
    dates dated(solved.nodes.size());
    for (std::size_t at = 0; at < solved.nodes.size(); ++at)
    {
        if (at < count_walls(solved))
        {
            dated[at] = arrival{.distance = arrival_distance{0}, .weight = edge_weight{read_weight(solved, at)}};
            continue;
        }
        std::optional<exterior_id> const wall = find_dating_clockwise_wall(solved, solved.nodes[at]);
        if (!wall)
        {
            continue;
        }
        auto const index = static_cast<std::size_t>(wall->value);
        std::optional<segment> const line = make_wall(solved, solved.edges[index]);
        if (line)
        {
            double const distance = measure_to_line(*line, solved.nodes[at].position);
            dated[at] =
                arrival{.distance = arrival_distance{distance}, .weight = edge_weight{read_weight(solved, index)}};
        }
    }
    return dated;
}

std::optional<exterior_id> find_dating_clockwise_wall(graph const& solved, node const& dated)
{
    std::optional<exterior_id> const entering = find_first_clockwise_parent(solved, dated.in_edges.value);
    return entering ? entering : find_first_clockwise_parent(solved, dated.out_edges.value);
}

std::optional<exterior_id> find_first_clockwise_parent(graph const& solved, std::vector<edge_id> const& ids)
{
    for (edge_id const id : ids)
    {
        auto const held = std::ranges::find(solved.interior_edges, id, &interior_edge::edge_id);
        if (held != solved.interior_edges.end())
        {
            return exterior_id{held->clockwise_parent.value.value};
        }
    }
    return std::nullopt;
}

double measure_to_line(segment wall, vector2 position)
{
    vector2 const step = subtract(wall.end.value, wall.start.value);
    vector2 const offset = subtract(position, wall.start.value);
    double const length = compute_hypotenuse_slow(step.x, step.y);
    return length == 0 ? compute_hypotenuse_slow(offset.x, offset.y) : std::fabs(cross(offset, step)) / length;
}

double measure_to_segment(segment wall, vector2 position)
{
    vector2 const step = subtract(wall.end.value, wall.start.value);
    double const length_squared = dot(step, step);
    double const along = length_squared == 0
                             ? 0
                             : minimum(1, maximum(0, dot(subtract(position, wall.start.value), step) / length_squared));
    vector2 const away = subtract(position, add(wall.start.value, scale(step, scale_factor{along})));
    return compute_hypotenuse_slow(away.x, away.y);
}

void add_offset_breaches(graph const& solved, dates const& dated, unit_bar bar, std::vector<std::string>& found)
{
    for (interior_edge const& interior : solved.interior_edges)
    {
        edge const& travelled = solved.edges[static_cast<std::size_t>(interior.edge_id.value)];
        if (!travelled.target)
        {
            continue;
        }
        std::optional<arrival> const& from = dated[static_cast<std::size_t>(travelled.source.value)];
        std::optional<arrival> const& to = dated[static_cast<std::size_t>(travelled.target->value)];
        bool const is_undated = !from || !to;
        if (is_undated)
        {
            continue;
        }
        double const crossed_source = from->distance.value * bar.to_unit.value * to->weight.value;
        double const crossed_target = to->distance.value * bar.to_unit.value * from->weight.value;
        double const faster = minimum(from->weight.value, to->weight.value);
        if (crossed_target < crossed_source - bar.floor.value * faster)
        {
            found.push_back("offset: interior edge " + std::to_string(interior.edge_id.value)
                            + " runs backwards in time by " + spell((crossed_source - crossed_target) / faster));
        }
    }
}

void add_clearance_breaches(graph const& solved, dates const& dated, unit_bar bar, std::vector<std::string>& found)
{
    std::vector<segment> const walls = list_wall_segments(solved);
    double const slowest = read_slowest_weight(solved);
    for (std::size_t at = count_walls(solved); at < solved.nodes.size(); ++at)
    {
        std::optional<arrival> const& own = dated[at];
        if (!own)
        {
            continue;
        }
        double const unit_offset = own->distance.value * bar.to_unit.value;
        double const unit_clearance = measure_nearest_wall(walls, solved.nodes[at].position) * bar.to_unit.value;
        double const reached = unit_offset * slowest;
        double const standing = unit_clearance * own->weight.value;
        double const faster = minimum(own->weight.value, slowest);
        if (reached > standing + bar.floor.value * faster)
        {
            found.push_back("clearance: node " + std::to_string(at) + " lies short of its clearance by "
                            + spell((reached - standing) / faster));
        }
    }
}

// A wall without a target has no segment, and is the face rule's finding.
std::optional<segment> make_wall(graph const& solved, edge const& wall)
{
    if (!wall.target)
    {
        return std::nullopt;
    }
    return segment{.start = segment_start{solved.nodes[static_cast<std::size_t>(wall.source.value)].position},
                   .end = segment_end{solved.nodes[static_cast<std::size_t>(wall.target->value)].position}};
}

std::vector<segment> list_wall_segments(graph const& solved)
{
    std::vector<segment> walls;
    for (std::size_t wall = 0; wall < count_walls(solved); ++wall)
    {
        std::optional<segment> const line = make_wall(solved, solved.edges[wall]);
        if (line)
        {
            walls.push_back(*line);
        }
    }
    return walls;
}

double read_slowest_weight(graph const& solved)
{
    std::vector<double> weights;
    for (std::size_t wall = 0; wall < count_walls(solved); ++wall)
    {
        weights.push_back(read_weight(solved, wall));
    }
    return minimum_of(weights);
}

double measure_nearest_wall(std::vector<segment> const& walls, vector2 position)
{
    std::vector<double> distances;
    for (segment const& wall : walls)
    {
        distances.push_back(measure_to_segment(wall, position));
    }
    return minimum_of(distances);
}

void add_direction_breaches(graph const& solved, unit_bar bar, std::vector<std::string>& found)
{
    for (interior_edge const& interior : solved.interior_edges)
    {
        edge const& travelled = solved.edges[static_cast<std::size_t>(interior.edge_id.value)];
        if (!travelled.target)
        {
            continue;
        }
        vector2 const step = subtract(solved.nodes[static_cast<std::size_t>(travelled.target->value)].position,
                                      solved.nodes[static_cast<std::size_t>(travelled.source.value)].position);
        double const length = compute_hypotenuse_slow(step.x, step.y);
        if (length * bar.to_unit.value <= bar.floor.value)
        {
            continue;
        }
        double const alignment = dot(vector2{.x = step.x / length, .y = step.y / length}, travelled.basis);
        if (!(alignment > 0))
        {
            found.push_back("direction: interior edge " + std::to_string(interior.edge_id.value)
                            + " ends behind its source by " + spell(-alignment * length * bar.to_unit.value));
        }
    }
}

void add_rate_breaches(graph const& solved, perceptual_floor_length floor, std::vector<std::string>& found)
{
    sine_bar const resolution = compute_angular_resolution(floor);
    for (interior_edge const& interior : solved.interior_edges)
    {
        vector2 const own = solved.edges[static_cast<std::size_t>(interior.edge_id.value)].basis;
        vector2 const clockwise = solved.edges[static_cast<std::size_t>(interior.clockwise_parent.value.value)].basis;
        vector2 const widdershins =
            solved.edges[static_cast<std::size_t>(interior.widdershins_parent.value.value)].basis;
        double const rate = cross(own, clockwise);
        bool const is_backwards =
            rate < 0 && !is_antiparallel(clockwise_basis{clockwise}, widdershins_basis{widdershins}, resolution);
        if (is_backwards)
        {
            found.push_back("rate: interior edge " + std::to_string(interior.edge_id.value)
                            + " runs backwards through the wavefront at rate " + spell(rate));
        }
    }
}

bool is_antiparallel(clockwise_basis clockwise, widdershins_basis widdershins, sine_bar resolution)
{
    vector2 const against = negate(widdershins.value);
    bool const is_same_way = dot(clockwise.value, against) > 0;
    double const sine = std::fabs(cross(clockwise.value, against));
    double const bar = resolution.value * compute_hypotenuse_slow(clockwise.value.x, clockwise.value.y)
                       * compute_hypotenuse_slow(against.x, against.y);
    return is_same_way && sine < bar;
}
}

#include "fp_guard_end.h"
