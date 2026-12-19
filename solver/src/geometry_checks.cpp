#include "fp_guard.h"

#include "geometry_checks.h"

#include "geometry_environment.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/geometry_error.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/solve_result.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace skeleton_solver::detail
{
bool is_index_in(int index, std::size_t count);
bool is_count_at_most(int count, std::size_t limit);
bool are_edge_ids_in(std::vector<edge_id> const& ids, std::size_t edge_count);
bool has_valid_exterior_count(graph const& solved);
bool has_valid_nodes(graph const& solved);
bool is_edge_valid(edge const& candidate, bool is_exterior, std::size_t node_count);
bool has_valid_edges(graph const& solved);
bool is_interior_edge_valid(interior_edge const& candidate, std::size_t exterior_count, std::size_t edge_count);
bool has_valid_interior_edges(graph const& solved);
bool is_loop_within(loop entry, std::size_t total);
bool claim_loop(loop entry, std::vector<bool>& covered);
std::string describe_geometry_error(geometry_error_kind kind);

std::optional<geometry_error> check_projectable(solve_result const& solved)
{
    if (!is_geometry_environment_supported())
    {
        return make_geometry_error(geometry_error_kind::unsupported_floating_point_environment);
    }
    if (!solved.complete)
    {
        return make_geometry_error(geometry_error_kind::incomplete_result);
    }
    return std::nullopt;
}

std::optional<geometry_error> check_offset(offset_time offset)
{
    bool const is_at_least_zero = offset.value >= 0;
    if (!is_at_least_zero)
    {
        return make_geometry_error(geometry_error_kind::invalid_offset);
    }
    return std::nullopt;
}

std::optional<geometry_error> check_graph_shape(graph const& solved)
{
    bool const is_well_formed = has_valid_exterior_count(solved) && has_valid_nodes(solved) && has_valid_edges(solved)
                                && has_valid_interior_edges(solved);
    if (!is_well_formed)
    {
        return make_geometry_error(geometry_error_kind::malformed_result);
    }
    return std::nullopt;
}

bool do_loops_tile(graph const& solved)
{
    if (solved.num_exterior_nodes < 0)
    {
        return false;
    }
    std::vector<bool> covered(static_cast<std::size_t>(solved.num_exterior_nodes), false);
    for (loop const entry : solved.loops)
    {
        if (!claim_loop(entry, covered))
        {
            return false;
        }
    }
    return std::ranges::all_of(covered, [](bool is_covered) { return is_covered; });
}

geometry_error make_geometry_error(geometry_error_kind kind)
{
    return geometry_error{.kind = kind, .detail = describe_geometry_error(kind)};
}

bool is_index_in(int index, std::size_t count)
{
    return index >= 0 && static_cast<std::size_t>(index) < count;
}

bool is_count_at_most(int count, std::size_t limit)
{
    return count >= 0 && static_cast<std::size_t>(count) <= limit;
}

bool are_edge_ids_in(std::vector<edge_id> const& ids, std::size_t edge_count)
{
    return std::ranges::all_of(ids, [edge_count](edge_id id) { return is_index_in(id.value, edge_count); });
}

bool has_valid_exterior_count(graph const& solved)
{
    bool const is_count_in_range = is_count_at_most(solved.num_exterior_nodes, solved.nodes.size())
                                   && is_count_at_most(solved.num_exterior_nodes, solved.edges.size());
    return is_count_in_range && solved.exterior_weights.size() == static_cast<std::size_t>(solved.num_exterior_nodes);
}

bool has_valid_nodes(graph const& solved)
{
    std::size_t const edge_count = solved.edges.size();
    return std::ranges::all_of(solved.nodes, [edge_count](node const& candidate) {
        return are_edge_ids_in(candidate.in_edges.value, edge_count)
               && are_edge_ids_in(candidate.out_edges.value, edge_count);
    });
}

bool is_edge_valid(edge const& candidate, bool is_exterior, std::size_t node_count)
{
    bool const is_target_valid = candidate.target ? is_index_in(candidate.target->value, node_count) : !is_exterior;
    return is_index_in(candidate.source.value, node_count) && is_target_valid;
}

bool has_valid_edges(graph const& solved)
{
    auto const exterior_count = static_cast<std::size_t>(solved.num_exterior_nodes);
    for (std::size_t index = 0; index < solved.edges.size(); ++index)
    {
        bool const is_exterior = index < exterior_count;
        if (!is_edge_valid(solved.edges[index], is_exterior, solved.nodes.size()))
        {
            return false;
        }
    }
    return true;
}

bool is_interior_edge_valid(interior_edge const& candidate, std::size_t exterior_count, std::size_t edge_count)
{
    auto const id = static_cast<std::size_t>(candidate.edge_id.value);
    bool const is_id_interior = candidate.edge_id.value >= 0 && id >= exterior_count && id < edge_count;
    return is_id_interior && is_index_in(candidate.clockwise_parent.value.value, exterior_count)
           && is_index_in(candidate.widdershins_parent.value.value, exterior_count);
}

bool has_valid_interior_edges(graph const& solved)
{
    auto const exterior_count = static_cast<std::size_t>(solved.num_exterior_nodes);
    std::size_t const edge_count = solved.edges.size();
    return std::ranges::all_of(solved.interior_edges, [exterior_count, edge_count](interior_edge const& candidate) {
        return is_interior_edge_valid(candidate, exterior_count, edge_count);
    });
}

bool is_loop_within(loop entry, std::size_t total)
{
    bool const is_nonnegative = entry.start.value >= 0 && entry.count >= 0;
    auto const first = static_cast<std::size_t>(entry.start.value);
    auto const length = static_cast<std::size_t>(entry.count);
    return is_nonnegative && first <= total && length <= total - first;
}

bool claim_loop(loop entry, std::vector<bool>& covered)
{
    if (!is_loop_within(entry, covered.size()))
    {
        return false;
    }
    auto const first = static_cast<std::size_t>(entry.start.value);
    auto const last = first + static_cast<std::size_t>(entry.count);
    for (std::size_t index = first; index < last; ++index)
    {
        if (covered[index])
        {
            return false;
        }
        covered[index] = true;
    }
    return true;
}

std::string describe_geometry_error(geometry_error_kind kind)
{
    switch (kind)
    {
    case geometry_error_kind::incomplete_result:
        return "The result is not complete, so geometry does not read it.";
    case geometry_error_kind::invalid_offset:
        return "The offset or depth is not a number of at least zero.";
    case geometry_error_kind::invalid_min_edge_length:
        return "The minimum edge length is not a finite number of at least zero.";
    case geometry_error_kind::invalid_mitre_tolerance:
        return "The mitre tolerance is not a number from zero to pi.";
    case geometry_error_kind::untraceable_face:
        return "A face of the skeleton could not be traced to a closed boundary.";
    case geometry_error_kind::malformed_result:
        return "The result holds an index or a count that is out of range for its graph.";
    case geometry_error_kind::unsupported_floating_point_environment:
        return "The floating-point environment is not supported.";
    }
    return "The geometry failed for a reason that has no name.";
}
}

#include "fp_guard_end.h"
