#include "geometry_checks.h"
#include "geometry_rows.h"
#include "geometry_scenes.h"
#include "solve_stages_checks.h"
#include "solver_state.h"
#include "test_registry.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/geometry_error.h>
#include <skeleton_solver/graph.h>

#include <functional>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::clockwise_parent_id;
using skeleton_solver::edge_id;
using skeleton_solver::geometry_error_kind;
using skeleton_solver::graph;
using skeleton_solver::node_id;
using skeleton_solver::offset_time;
using skeleton_solver::widdershins_parent_id;

struct shape_check_row
{
    std::string_view name;
    graph scene;
    std::function<void(graph&)> corrupt;
    std::optional<geometry_error_kind> expected;
};

[[nodiscard]] graph make_bisected_square_graph();
[[nodiscard]] std::vector<shape_check_row> make_accepted_shape_rows();
[[nodiscard]] std::vector<shape_check_row> make_exterior_shape_rows();
[[nodiscard]] std::vector<shape_check_row> make_interior_shape_rows();
[[nodiscard]] std::vector<shape_check_row> make_non_finite_shape_rows();
void leave_unchanged(graph& scene);
void raise_count_past_nodes(graph& scene);
void raise_count_past_edges(graph& scene);
void add_shape_check_row(shape_check_row const& row);

void add_shape_rows()
{
    for (auto const& rows : {make_accepted_shape_rows(), make_exterior_shape_rows(), make_interior_shape_rows(),
                             make_non_finite_shape_rows()})
    {
        for (auto const& row : rows)
        {
            add_shape_check_row(row);
        }
    }
}

graph make_bisected_square_graph()
{
    return make_square_state_with_bisectors(1).graph;
}

void leave_unchanged(graph& /*scene*/) {}

void raise_count_past_nodes(graph& scene)
{
    scene.edges.push_back({.source = node_id{0}, .target = node_id{0}, .basis = {}});
    scene.num_exterior_nodes = 5;
    scene.exterior_weights.push_back(1);
}

void raise_count_past_edges(graph& scene)
{
    scene.nodes.push_back({});
    scene.num_exterior_nodes = 5;
    scene.exterior_weights.push_back(1);
}

std::vector<shape_check_row> make_accepted_shape_rows()
{
    return {
        {.name = "square_accepted",
         .scene = make_exterior_square_graph(),
         .corrupt = leave_unchanged,
         .expected = std::nullopt},
        {.name = "holed_accepted",
         .scene = make_exterior_holed_graph(),
         .corrupt = leave_unchanged,
         .expected = std::nullopt},
        {.name = "empty_accepted", .scene = graph{}, .corrupt = leave_unchanged, .expected = std::nullopt},
        {.name = "interior_edge_without_target_accepted",
         .scene = make_bisected_square_graph(),
         .corrupt = leave_unchanged,
         .expected = std::nullopt},
        {.name = "max_offset_present_finite_accepted",
         .scene = make_bisected_square_graph(),
         .corrupt = [](graph& scene) { scene.interior_edges[0].max_offset = offset_time{1.5}; },
         .expected = std::nullopt},
    };
}

std::vector<shape_check_row> make_exterior_shape_rows()
{
    auto const malformed = std::optional{geometry_error_kind::malformed_result};
    return {
        {.name = "exterior_count_negative",
         .scene = make_exterior_square_graph(),
         .corrupt = [](graph& scene) { scene.num_exterior_nodes = -1; },
         .expected = malformed},
        {.name = "exterior_count_above_nodes",
         .scene = make_exterior_square_graph(),
         .corrupt = raise_count_past_nodes,
         .expected = malformed},
        {.name = "exterior_count_above_edges",
         .scene = make_exterior_square_graph(),
         .corrupt = raise_count_past_edges,
         .expected = malformed},
        {.name = "weights_short",
         .scene = make_exterior_square_graph(),
         .corrupt = [](graph& scene) { scene.exterior_weights.pop_back(); },
         .expected = malformed},
        {.name = "weights_long",
         .scene = make_exterior_square_graph(),
         .corrupt = [](graph& scene) { scene.exterior_weights.push_back(1); },
         .expected = malformed},
        {.name = "in_edge_past_edges",
         .scene = make_exterior_square_graph(),
         .corrupt = [](graph& scene) { scene.nodes[0].in_edges.value.push_back(edge_id{99}); },
         .expected = malformed},
        {.name = "in_edge_negative",
         .scene = make_exterior_square_graph(),
         .corrupt = [](graph& scene) { scene.nodes[0].in_edges.value.push_back(edge_id{-1}); },
         .expected = malformed},
        {.name = "out_edge_at_edge_count",
         .scene = make_exterior_square_graph(),
         .corrupt = [](graph& scene) { scene.nodes[1].out_edges.value.push_back(edge_id{4}); },
         .expected = malformed},
        {.name = "edge_source_at_node_count",
         .scene = make_exterior_square_graph(),
         .corrupt = [](graph& scene) { scene.edges[0].source = node_id{4}; },
         .expected = malformed},
        {.name = "edge_source_negative",
         .scene = make_exterior_square_graph(),
         .corrupt = [](graph& scene) { scene.edges[0].source = node_id{-1}; },
         .expected = malformed},
        {.name = "edge_target_at_node_count",
         .scene = make_exterior_square_graph(),
         .corrupt = [](graph& scene) { scene.edges[1].target = node_id{4}; },
         .expected = malformed},
        {.name = "exterior_edge_without_target",
         .scene = make_exterior_square_graph(),
         .corrupt = [](graph& scene) { scene.edges[2].target = std::nullopt; },
         .expected = malformed},
    };
}

std::vector<shape_check_row> make_interior_shape_rows()
{
    auto const malformed = std::optional{geometry_error_kind::malformed_result};
    return {
        {.name = "interior_edge_id_among_exterior",
         .scene = make_bisected_square_graph(),
         .corrupt = [](graph& scene) { scene.interior_edges[0].edge_id = edge_id{3}; },
         .expected = malformed},
        {.name = "interior_edge_id_at_edge_count",
         .scene = make_bisected_square_graph(),
         .corrupt = [](graph& scene) { scene.interior_edges[0].edge_id = edge_id{5}; },
         .expected = malformed},
        {.name = "interior_edge_id_negative",
         .scene = make_bisected_square_graph(),
         .corrupt = [](graph& scene) { scene.interior_edges[0].edge_id = edge_id{-1}; },
         .expected = malformed},
        {.name = "clockwise_parent_among_interior",
         .scene = make_bisected_square_graph(),
         .corrupt = [](graph& scene) { scene.interior_edges[0].clockwise_parent = clockwise_parent_id{edge_id{4}}; },
         .expected = malformed},
        {.name = "clockwise_parent_negative",
         .scene = make_bisected_square_graph(),
         .corrupt = [](graph& scene) { scene.interior_edges[0].clockwise_parent = clockwise_parent_id{edge_id{-1}}; },
         .expected = malformed},
        {.name = "clockwise_parent_past_edges",
         .scene = make_bisected_square_graph(),
         .corrupt = [](graph& scene) { scene.interior_edges[0].clockwise_parent = clockwise_parent_id{edge_id{99}}; },
         .expected = malformed},
        {.name = "widdershins_parent_among_interior",
         .scene = make_bisected_square_graph(),
         .corrupt =
             [](graph& scene) { scene.interior_edges[0].widdershins_parent = widdershins_parent_id{edge_id{4}}; },
         .expected = malformed},
        {.name = "widdershins_parent_negative",
         .scene = make_bisected_square_graph(),
         .corrupt =
             [](graph& scene) { scene.interior_edges[0].widdershins_parent = widdershins_parent_id{edge_id{-1}}; },
         .expected = malformed},
        {.name = "widdershins_parent_past_edges",
         .scene = make_bisected_square_graph(),
         .corrupt =
             [](graph& scene) { scene.interior_edges[0].widdershins_parent = widdershins_parent_id{edge_id{99}}; },
         .expected = malformed},
    };
}

std::vector<shape_check_row> make_non_finite_shape_rows()
{
    constexpr double quiet_nan = std::numeric_limits<double>::quiet_NaN();
    constexpr double infinity = std::numeric_limits<double>::infinity();
    auto const malformed = std::optional{geometry_error_kind::malformed_result};
    return {
        {.name = "position_nan",
         .scene = make_exterior_square_graph(),
         .corrupt = [](graph& scene) { scene.nodes[0].position.x = quiet_nan; },
         .expected = malformed},
        {.name = "position_infinite",
         .scene = make_exterior_square_graph(),
         .corrupt = [](graph& scene) { scene.nodes[3].position.y = -infinity; },
         .expected = malformed},
        {.name = "basis_nan",
         .scene = make_exterior_square_graph(),
         .corrupt = [](graph& scene) { scene.edges[1].basis.y = quiet_nan; },
         .expected = malformed},
        {.name = "basis_infinite",
         .scene = make_exterior_square_graph(),
         .corrupt = [](graph& scene) { scene.edges[2].basis.x = infinity; },
         .expected = malformed},
        {.name = "weight_nan",
         .scene = make_exterior_square_graph(),
         .corrupt = [](graph& scene) { scene.exterior_weights[2] = quiet_nan; },
         .expected = malformed},
        {.name = "weight_infinite",
         .scene = make_exterior_square_graph(),
         .corrupt = [](graph& scene) { scene.exterior_weights[0] = infinity; },
         .expected = malformed},
        {.name = "max_offset_nan",
         .scene = make_bisected_square_graph(),
         .corrupt = [](graph& scene) { scene.interior_edges[0].max_offset = offset_time{quiet_nan}; },
         .expected = malformed},
        {.name = "max_offset_infinite",
         .scene = make_bisected_square_graph(),
         .corrupt = [](graph& scene) { scene.interior_edges[0].max_offset = offset_time{infinity}; },
         .expected = malformed},
    };
}

void add_shape_check_row(shape_check_row const& row)
{
    add_test(std::string{check_row_prefix} + "graph_shape." + std::string{row.name}, [row] {
        graph scene = row.scene;
        row.corrupt(scene);
        expect_geometry_outcome(skeleton_solver::detail::check_graph_shape(scene), row.expected);
    });
}
}
