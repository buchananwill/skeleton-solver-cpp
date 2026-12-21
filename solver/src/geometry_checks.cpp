#include "fp_guard.h"

#include "geometry_checks.h"

#include "geometry_environment.h"
#include "geometry_error_text.h"
#include "index_checks.h"
#include "number_semantics.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/geometry_error.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/solve_result.h"
#include "skeleton_solver/strong_value.h"
#include "vector_finiteness.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <ranges>
#include <vector>

namespace skeleton_solver::detail
{
using exterior_id_count = strong_value<struct exterior_id_count_tag, std::size_t>;
using edge_id_count = strong_value<struct edge_id_count_tag, std::size_t>;

[[nodiscard]] bool is_graph_well_formed(graph const& solved);
[[nodiscard]] std::optional<exterior_id_count> read_exterior_count(graph const& solved);
[[nodiscard]] bool has_finite_values(graph const& solved);
[[nodiscard]] bool are_edge_ids_in(std::vector<edge_id> const& ids, std::size_t edge_count);
[[nodiscard]] bool has_valid_nodes(graph const& solved);
[[nodiscard]] bool is_edge_valid(graph const& solved, std::size_t index, exterior_id_count exterior_count);
[[nodiscard]] bool has_valid_edges(graph const& solved, exterior_id_count exterior_count);
[[nodiscard]] bool is_interior_edge_valid(interior_edge candidate, exterior_id_count exterior_count,
                                          edge_id_count edge_count);
[[nodiscard]] bool has_valid_interior_edges(graph const& solved, exterior_id_count exterior_count);
[[nodiscard]] bool are_interior_edges_slotted(graph const& solved, exterior_id_count exterior_count);
[[nodiscard]] bool is_loop_within(loop entry, std::size_t total);
[[nodiscard]] bool claim_loop(loop entry, std::vector<bool>& covered);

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
    if (!is_graph_well_formed(solved))
    {
        return make_geometry_error(geometry_error_kind::malformed_result);
    }
    return std::nullopt;
}

bool do_loops_tile(graph const& solved)
{
    if (!is_count_at_most(solved.num_exterior_nodes, solved.nodes.size()))
    {
        return false;
    }
    std::vector<bool> covered(static_cast<std::size_t>(solved.num_exterior_nodes), false);
    for (loop const& entry : solved.loops)
    {
        if (!claim_loop(entry, covered))
        {
            return false;
        }
    }
    return std::ranges::count(covered, false) == 0;
}

bool is_graph_well_formed(graph const& solved)
{
    std::optional<exterior_id_count> const exterior_count = read_exterior_count(solved);
    if (!exterior_count)
    {
        return false;
    }
    return solved.exterior_weights.size() == exterior_count->value && has_finite_values(solved)
           && has_valid_nodes(solved) && has_valid_edges(solved, *exterior_count)
           && has_valid_interior_edges(solved, *exterior_count) && are_interior_edges_slotted(solved, *exterior_count);
}

std::optional<exterior_id_count> read_exterior_count(graph const& solved)
{
    bool const is_count_in_range = is_count_at_most(solved.num_exterior_nodes, solved.nodes.size())
                                   && is_count_at_most(solved.num_exterior_nodes, solved.edges.size());
    if (!is_count_in_range)
    {
        return std::nullopt;
    }
    return exterior_id_count{static_cast<std::size_t>(solved.num_exterior_nodes)};
}

bool has_finite_values(graph const& solved)
{
    bool const are_positions_finite =
        std::ranges::all_of(solved.nodes, [](node const& candidate) { return is_vector_finite(candidate.position); });
    bool const are_bases_finite =
        std::ranges::all_of(solved.edges, [](edge candidate) { return is_vector_finite(candidate.basis); });
    bool const are_offsets_finite = std::ranges::all_of(solved.interior_edges, [](interior_edge candidate) {
        return !candidate.max_offset || is_finite(candidate.max_offset->value);
    });
    return are_positions_finite && are_bases_finite && are_offsets_finite
           && std::ranges::all_of(solved.exterior_weights, is_finite);
}

bool are_edge_ids_in(std::vector<edge_id> const& ids, std::size_t edge_count)
{
    return std::ranges::all_of(ids, [edge_count](edge_id id) { return is_index_in(id.value, edge_count); });
}

bool has_valid_nodes(graph const& solved)
{
    std::size_t const edge_count = solved.edges.size();
    return std::ranges::all_of(solved.nodes, [edge_count](node const& candidate) {
        return are_edge_ids_in(candidate.in_edges.value, edge_count)
               && are_edge_ids_in(candidate.out_edges.value, edge_count);
    });
}

bool is_edge_valid(graph const& solved, std::size_t index, exterior_id_count exterior_count)
{
    edge const candidate = solved.edges[index];
    std::size_t const node_count = solved.nodes.size();
    bool const is_exterior = index < exterior_count.value;
    bool const is_target_valid = candidate.target ? is_index_in(candidate.target->value, node_count) : !is_exterior;
    return is_index_in(candidate.source.value, node_count) && is_target_valid;
}

bool has_valid_edges(graph const& solved, exterior_id_count exterior_count)
{
    return std::ranges::all_of(
        std::views::iota(std::size_t{0}, solved.edges.size()),
        [&solved, exterior_count](std::size_t index) { return is_edge_valid(solved, index, exterior_count); });
}

bool is_interior_edge_valid(interior_edge candidate, exterior_id_count exterior_count, edge_id_count edge_count)
{
    bool const is_id_interior = is_index_in(candidate.edge_id.value, edge_count.value)
                                && static_cast<std::size_t>(candidate.edge_id.value) >= exterior_count.value;
    return is_id_interior && is_index_in(candidate.clockwise_parent.value.value, exterior_count.value)
           && is_index_in(candidate.widdershins_parent.value.value, exterior_count.value);
}

bool has_valid_interior_edges(graph const& solved, exterior_id_count exterior_count)
{
    edge_id_count const edge_count{solved.edges.size()};
    return std::ranges::all_of(solved.interior_edges, [exterior_count, edge_count](interior_edge candidate) {
        return is_interior_edge_valid(candidate, exterior_count, edge_count);
    });
}

bool are_interior_edges_slotted(graph const& solved, exterior_id_count exterior_count)
{
    std::size_t const edge_count = solved.edges.size();
    bool const is_one_record_per_interior_edge = edge_count - exterior_count.value == solved.interior_edges.size();
    return is_one_record_per_interior_edge
           && std::ranges::all_of(std::views::iota(std::size_t{0}, solved.interior_edges.size()),
                                  [&solved, exterior_count, edge_count](std::size_t slot) {
                                      int const id = solved.interior_edges[slot].edge_id.value;
                                      return is_index_in(id, edge_count)
                                             && static_cast<std::size_t>(id) == exterior_count.value + slot;
                                  });
}

bool is_loop_within(loop entry, std::size_t total)
{
    return is_count_at_most(entry.start.value, total)
           && is_count_at_most(entry.count, total - static_cast<std::size_t>(entry.start.value));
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
}

#include "fp_guard_end.h"
