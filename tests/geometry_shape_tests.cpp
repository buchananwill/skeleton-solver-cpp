#include "geometry_checks.h"
#include "geometry_rows.h"
#include "geometry_scenes.h"
#include "solve_stages_checks.h"
#include "solver_state.h"
#include "special_values.h"
#include "test_registry.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/geometry_error.h>
#include <skeleton_solver/graph.h>

#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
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
};

[[nodiscard]] graph make_bisected_square_graph();
[[nodiscard]] graph make_twice_bisected_square_graph();
[[nodiscard]] std::vector<shape_check_row> make_accepted_shape_rows();
[[nodiscard]] std::vector<shape_check_row> make_exterior_shape_rows();
[[nodiscard]] std::vector<shape_check_row> make_interior_shape_rows();
[[nodiscard]] std::vector<shape_check_row> make_non_finite_shape_rows();
void leave_unchanged(graph& scene);
void claim_fifth_exterior_node(graph& scene);
void raise_count_past_nodes(graph& scene);
void raise_count_past_edges(graph& scene);
void add_shape_check_row(shape_check_row const& row, std::optional<geometry_error_kind> expected);

void add_shape_rows()
{
    for (auto const& row : make_accepted_shape_rows())
    {
        add_shape_check_row(row, std::nullopt);
    }
    for (auto const& rows : {make_exterior_shape_rows(), make_interior_shape_rows(), make_non_finite_shape_rows()})
    {
        for (auto const& row : rows)
        {
            add_shape_check_row(row, geometry_error_kind::malformed_result);
        }
    }
}

graph make_bisected_square_graph()
{
    return make_square_state_with_bisectors(1).graph;
}

graph make_twice_bisected_square_graph()
{
    return make_square_state_with_bisectors(2).graph;
}

void leave_unchanged(graph& /*scene*/) {}

void claim_fifth_exterior_node(graph& scene)
{
    scene.num_exterior_nodes = 5;
    scene.exterior_weights.push_back(1);
}

void raise_count_past_nodes(graph& scene)
{
    scene.edges.push_back({.source = node_id{0}, .target = node_id{0}, .basis = {}});
    claim_fifth_exterior_node(scene);
}

void raise_count_past_edges(graph& scene)
{
    scene.nodes.push_back({});
    claim_fifth_exterior_node(scene);
}

std::vector<shape_check_row> make_accepted_shape_rows()
{
    return {
        {.name = "square_accepted", .scene = make_exterior_square_graph(), .corrupt = leave_unchanged},
        {.name = "holed_accepted", .scene = make_exterior_holed_graph(), .corrupt = leave_unchanged},
        {.name = "empty_accepted", .scene = graph{}, .corrupt = leave_unchanged},
        {.name = "interior_edge_without_target_accepted",
         .scene = make_bisected_square_graph(),
         .corrupt = leave_unchanged},
        {.name = "two_interior_edges_accepted",
         .scene = make_twice_bisected_square_graph(),
         .corrupt = leave_unchanged},
        {.name = "max_offset_present_finite_accepted",
         .scene = make_bisected_square_graph(),
         .corrupt = [](graph& scene) { scene.interior_edges[0].max_offset = offset_time{1.5}; }},
    };
}

std::vector<shape_check_row> make_exterior_shape_rows()
{
    return {
        {.name = "exterior_count_negative",
         .scene = make_exterior_square_graph(),
         .corrupt = [](graph& scene) { scene.num_exterior_nodes = -1; }},
        {.name = "exterior_count_above_nodes",
         .scene = make_exterior_square_graph(),
         .corrupt = raise_count_past_nodes},
        {.name = "exterior_count_above_edges",
         .scene = make_exterior_square_graph(),
         .corrupt = raise_count_past_edges},
        {.name = "weights_short",
         .scene = make_exterior_square_graph(),
         .corrupt = [](graph& scene) { scene.exterior_weights.pop_back(); }},
        {.name = "weights_long",
         .scene = make_exterior_square_graph(),
         .corrupt = [](graph& scene) { scene.exterior_weights.push_back(1); }},
        {.name = "in_edge_past_edges",
         .scene = make_exterior_square_graph(),
         .corrupt = [](graph& scene) { scene.nodes[0].in_edges.value.push_back(edge_id{99}); }},
        {.name = "in_edge_negative",
         .scene = make_exterior_square_graph(),
         .corrupt = [](graph& scene) { scene.nodes[0].in_edges.value.push_back(edge_id{-1}); }},
        {.name = "out_edge_at_edge_count",
         .scene = make_exterior_square_graph(),
         .corrupt = [](graph& scene) { scene.nodes[1].out_edges.value.push_back(edge_id{4}); }},
        {.name = "edge_source_at_node_count",
         .scene = make_exterior_square_graph(),
         .corrupt = [](graph& scene) { scene.edges[0].source = node_id{4}; }},
        {.name = "edge_source_negative",
         .scene = make_exterior_square_graph(),
         .corrupt = [](graph& scene) { scene.edges[0].source = node_id{-1}; }},
        {.name = "edge_target_at_node_count",
         .scene = make_exterior_square_graph(),
         .corrupt = [](graph& scene) { scene.edges[1].target = node_id{4}; }},
        {.name = "exterior_edge_without_target",
         .scene = make_exterior_square_graph(),
         .corrupt = [](graph& scene) { scene.edges[2].target = std::nullopt; }},
    };
}

std::vector<shape_check_row> make_interior_shape_rows()
{
    return {
        {.name = "interior_edge_id_among_exterior",
         .scene = make_bisected_square_graph(),
         .corrupt = [](graph& scene) { scene.interior_edges[0].edge_id = edge_id{3}; }},
        {.name = "interior_edge_id_at_edge_count",
         .scene = make_bisected_square_graph(),
         .corrupt = [](graph& scene) { scene.interior_edges[0].edge_id = edge_id{5}; }},
        {.name = "interior_edge_id_negative",
         .scene = make_bisected_square_graph(),
         .corrupt = [](graph& scene) { scene.interior_edges[0].edge_id = edge_id{-1}; }},
        {.name = "interior_record_missing",
         .scene = make_bisected_square_graph(),
         .corrupt = [](graph& scene) { scene.interior_edges.pop_back(); }},
        {.name = "edge_without_interior_record",
         .scene = make_exterior_square_graph(),
         .corrupt =
             [](graph& scene) { scene.edges.push_back({.source = node_id{0}, .target = std::nullopt, .basis = {}}); }},
        {.name = "interior_edge_ids_swapped",
         .scene = make_twice_bisected_square_graph(),
         .corrupt = [](graph& scene) { std::swap(scene.interior_edges[0].edge_id, scene.interior_edges[1].edge_id); }},
        {.name = "clockwise_parent_among_interior",
         .scene = make_bisected_square_graph(),
         .corrupt = [](graph& scene) { scene.interior_edges[0].clockwise_parent = clockwise_parent_id{edge_id{4}}; }},
        {.name = "clockwise_parent_negative",
         .scene = make_bisected_square_graph(),
         .corrupt = [](graph& scene) { scene.interior_edges[0].clockwise_parent = clockwise_parent_id{edge_id{-1}}; }},
        {.name = "clockwise_parent_past_edges",
         .scene = make_bisected_square_graph(),
         .corrupt = [](graph& scene) { scene.interior_edges[0].clockwise_parent = clockwise_parent_id{edge_id{99}}; }},
        {.name = "widdershins_parent_among_interior",
         .scene = make_bisected_square_graph(),
         .corrupt =
             [](graph& scene) { scene.interior_edges[0].widdershins_parent = widdershins_parent_id{edge_id{4}}; }},
        {.name = "widdershins_parent_negative",
         .scene = make_bisected_square_graph(),
         .corrupt =
             [](graph& scene) { scene.interior_edges[0].widdershins_parent = widdershins_parent_id{edge_id{-1}}; }},
        {.name = "widdershins_parent_past_edges",
         .scene = make_bisected_square_graph(),
         .corrupt =
             [](graph& scene) { scene.interior_edges[0].widdershins_parent = widdershins_parent_id{edge_id{99}}; }},
    };
}

std::vector<shape_check_row> make_non_finite_shape_rows()
{
    return {
        {.name = "position_nan",
         .scene = make_exterior_square_graph(),
         .corrupt = [](graph& scene) { scene.nodes[0].position.x = quiet_nan; }},
        {.name = "position_infinite",
         .scene = make_exterior_square_graph(),
         .corrupt = [](graph& scene) { scene.nodes[3].position.y = -infinity; }},
        {.name = "basis_nan",
         .scene = make_exterior_square_graph(),
         .corrupt = [](graph& scene) { scene.edges[1].basis.y = quiet_nan; }},
        {.name = "basis_infinite",
         .scene = make_exterior_square_graph(),
         .corrupt = [](graph& scene) { scene.edges[2].basis.x = infinity; }},
        {.name = "weight_nan",
         .scene = make_exterior_square_graph(),
         .corrupt = [](graph& scene) { scene.exterior_weights[2] = quiet_nan; }},
        {.name = "weight_infinite",
         .scene = make_exterior_square_graph(),
         .corrupt = [](graph& scene) { scene.exterior_weights[0] = infinity; }},
        {.name = "max_offset_nan",
         .scene = make_bisected_square_graph(),
         .corrupt = [](graph& scene) { scene.interior_edges[0].max_offset = offset_time{quiet_nan}; }},
        {.name = "max_offset_infinite",
         .scene = make_bisected_square_graph(),
         .corrupt = [](graph& scene) { scene.interior_edges[0].max_offset = offset_time{infinity}; }},
    };
}

void add_shape_check_row(shape_check_row const& row, std::optional<geometry_error_kind> expected)
{
    add_test(std::string{check_row_prefix} + "graph_shape." + std::string{row.name}, [row, expected] {
        graph scene = row.scene;
        row.corrupt(scene);
        expect_geometry_outcome(skeleton_solver::detail::check_graph_shape(scene), expected);
    });
}
}
