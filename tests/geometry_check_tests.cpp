#include "geometry_checks.h"
#include "geometry_rows.h"
#include "geometry_scenes.h"
#include "test_registry.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/geometry_error.h>
#include <skeleton_solver/graph.h>

#include <gtest/gtest.h>

#include <array>
#include <functional>
#include <limits>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::clockwise_parent_id;
using skeleton_solver::edge_id;
using skeleton_solver::geometry_error;
using skeleton_solver::geometry_error_kind;
using skeleton_solver::graph;
using skeleton_solver::loop;
using skeleton_solver::node_id;
using skeleton_solver::widdershins_parent_id;

inline constexpr double not_a_number = std::numeric_limits<double>::quiet_NaN();
inline constexpr double infinity = std::numeric_limits<double>::infinity();
inline constexpr std::string_view row_prefix = "skeleton.geometry.stages.checks.";

struct offset_row
{
    std::string_view name;
    double value;
    std::optional<geometry_error_kind> expected;
};

struct shape_row
{
    std::string_view name;
    graph scene;
    std::function<void(graph&)> corrupt;
    std::optional<geometry_error_kind> expected;
};

struct tile_row
{
    std::string_view name;
    graph scene;
    bool tiles;
};

[[nodiscard]] std::vector<offset_row> make_offset_rows();
[[nodiscard]] std::vector<shape_row> make_accepted_shape_rows();
[[nodiscard]] std::vector<shape_row> make_exterior_shape_rows();
[[nodiscard]] std::vector<shape_row> make_interior_shape_rows();
[[nodiscard]] std::vector<tile_row> make_tile_rows();
[[nodiscard]] graph make_square_with_loops(std::vector<loop> table);
[[nodiscard]] loop make_loop(int start, int count);
void leave_unchanged(graph& scene);
void add_offset_row(offset_row const& row);
void add_shape_row(shape_row const& row);
void add_tile_row(tile_row const& row);
void check_projectable_accepts_a_complete_result();
void check_projectable_refuses_an_incomplete_result();
void check_each_kind_has_its_own_sentence();

void add_check_rows()
{
    for (auto const& row : make_offset_rows())
    {
        add_offset_row(row);
    }
    add_test(std::string{row_prefix} + "projectable.complete_accepted", check_projectable_accepts_a_complete_result);
    add_test(std::string{row_prefix} + "projectable.incomplete", check_projectable_refuses_an_incomplete_result);
    for (auto const& rows : {make_accepted_shape_rows(), make_exterior_shape_rows(), make_interior_shape_rows()})
    {
        for (auto const& row : rows)
        {
            add_shape_row(row);
        }
    }
    for (auto const& row : make_tile_rows())
    {
        add_tile_row(row);
    }
    add_test(std::string{row_prefix} + "error_sentences.one_per_kind", check_each_kind_has_its_own_sentence);
}

void expect_geometry_outcome(std::optional<geometry_error> const& actual, std::optional<geometry_error_kind> expected)
{
    if (!expected)
    {
        EXPECT_FALSE(actual.has_value()) << "an error where none was expected";
        return;
    }
    if (!actual)
    {
        ADD_FAILURE() << "no error where kind " << static_cast<int>(*expected) << " was expected";
        return;
    }
    EXPECT_EQ(static_cast<int>(actual->kind), static_cast<int>(*expected));
    EXPECT_EQ(actual->detail, skeleton_solver::detail::make_geometry_error(*expected).detail);
}

std::vector<offset_row> make_offset_rows()
{
    return {
        {.name = "minus_one", .value = -1.0, .expected = geometry_error_kind::invalid_offset},
        {.name = "negative_tiny", .value = -1e-300, .expected = geometry_error_kind::invalid_offset},
        {.name = "negative_infinity", .value = -infinity, .expected = geometry_error_kind::invalid_offset},
        {.name = "not_a_number_nan", .value = not_a_number, .expected = geometry_error_kind::invalid_offset},
        {.name = "negative_zero_signed_zero", .value = -0.0, .expected = std::nullopt},
        {.name = "zero", .value = 0.0, .expected = std::nullopt},
        {.name = "small_positive", .value = 1e-300, .expected = std::nullopt},
        {.name = "positive_infinity", .value = infinity, .expected = std::nullopt},
    };
}

void add_offset_row(offset_row const& row)
{
    add_test(std::string{row_prefix} + "offset." + std::string{row.name}, [row] {
        expect_geometry_outcome(skeleton_solver::detail::check_offset(skeleton_solver::offset_time{row.value}),
                                row.expected);
    });
}

void check_projectable_accepts_a_complete_result()
{
    auto const solved = make_result(make_square_graph(), completeness::complete);
    expect_geometry_outcome(skeleton_solver::detail::check_projectable(solved), std::nullopt);
}

void check_projectable_refuses_an_incomplete_result()
{
    auto const solved = make_result(make_square_graph(), completeness::incomplete);
    expect_geometry_outcome(skeleton_solver::detail::check_projectable(solved), geometry_error_kind::incomplete_result);
}

void leave_unchanged(graph& /*scene*/) {}

std::vector<shape_row> make_accepted_shape_rows()
{
    return {
        {.name = "square_accepted", .scene = make_square_graph(), .corrupt = leave_unchanged, .expected = std::nullopt},
        {.name = "holed_accepted", .scene = make_holed_graph(), .corrupt = leave_unchanged, .expected = std::nullopt},
        {.name = "empty_accepted", .scene = graph{}, .corrupt = leave_unchanged, .expected = std::nullopt},
        {.name = "interior_edge_without_target_accepted",
         .scene = make_square_graph_with_bisector(),
         .corrupt = leave_unchanged,
         .expected = std::nullopt},
        {.name = "not_a_number_position_accepted",
         .scene = make_square_graph(),
         .corrupt = [](graph& scene) { scene.nodes[0].position.x = not_a_number; },
         .expected = std::nullopt},
    };
}

std::vector<shape_row> make_exterior_shape_rows()
{
    auto const malformed = std::optional{geometry_error_kind::malformed_result};
    return {
        {.name = "exterior_count_negative",
         .scene = make_square_graph(),
         .corrupt = [](graph& scene) { scene.num_exterior_nodes = -1; },
         .expected = malformed},
        {.name = "exterior_count_above_nodes",
         .scene = make_square_graph(),
         .corrupt =
             [](graph& scene) {
                 scene.edges.push_back({.source = node_id{0}, .target = node_id{0}, .basis = {}});
                 scene.num_exterior_nodes = 5;
                 scene.exterior_weights.push_back(1);
             },
         .expected = malformed},
        {.name = "exterior_count_above_edges",
         .scene = make_square_graph(),
         .corrupt =
             [](graph& scene) {
                 scene.nodes.push_back({});
                 scene.num_exterior_nodes = 5;
                 scene.exterior_weights.push_back(1);
             },
         .expected = malformed},
        {.name = "weights_short",
         .scene = make_square_graph(),
         .corrupt = [](graph& scene) { scene.exterior_weights.pop_back(); },
         .expected = malformed},
        {.name = "weights_long",
         .scene = make_square_graph(),
         .corrupt = [](graph& scene) { scene.exterior_weights.push_back(1); },
         .expected = malformed},
        {.name = "in_edge_past_edges",
         .scene = make_square_graph(),
         .corrupt = [](graph& scene) { scene.nodes[0].in_edges.value.push_back(edge_id{99}); },
         .expected = malformed},
        {.name = "in_edge_negative",
         .scene = make_square_graph(),
         .corrupt = [](graph& scene) { scene.nodes[0].in_edges.value.push_back(edge_id{-1}); },
         .expected = malformed},
        {.name = "out_edge_at_edge_count",
         .scene = make_square_graph(),
         .corrupt = [](graph& scene) { scene.nodes[1].out_edges.value.push_back(edge_id{4}); },
         .expected = malformed},
        {.name = "edge_source_at_node_count",
         .scene = make_square_graph(),
         .corrupt = [](graph& scene) { scene.edges[0].source = node_id{4}; },
         .expected = malformed},
        {.name = "edge_source_negative",
         .scene = make_square_graph(),
         .corrupt = [](graph& scene) { scene.edges[0].source = node_id{-1}; },
         .expected = malformed},
        {.name = "edge_target_at_node_count",
         .scene = make_square_graph(),
         .corrupt = [](graph& scene) { scene.edges[1].target = node_id{4}; },
         .expected = malformed},
        {.name = "exterior_edge_without_target",
         .scene = make_square_graph(),
         .corrupt = [](graph& scene) { scene.edges[2].target = std::nullopt; },
         .expected = malformed},
    };
}

std::vector<shape_row> make_interior_shape_rows()
{
    auto const malformed = std::optional{geometry_error_kind::malformed_result};
    return {
        {.name = "interior_edge_id_among_exterior",
         .scene = make_square_graph_with_bisector(),
         .corrupt = [](graph& scene) { scene.interior_edges[0].edge_id = edge_id{3}; },
         .expected = malformed},
        {.name = "interior_edge_id_at_edge_count",
         .scene = make_square_graph_with_bisector(),
         .corrupt = [](graph& scene) { scene.interior_edges[0].edge_id = edge_id{5}; },
         .expected = malformed},
        {.name = "clockwise_parent_among_interior",
         .scene = make_square_graph_with_bisector(),
         .corrupt = [](graph& scene) { scene.interior_edges[0].clockwise_parent = clockwise_parent_id{edge_id{4}}; },
         .expected = malformed},
        {.name = "widdershins_parent_negative",
         .scene = make_square_graph_with_bisector(),
         .corrupt =
             [](graph& scene) { scene.interior_edges[0].widdershins_parent = widdershins_parent_id{edge_id{-1}}; },
         .expected = malformed},
        {.name = "widdershins_parent_past_edges",
         .scene = make_square_graph_with_bisector(),
         .corrupt =
             [](graph& scene) { scene.interior_edges[0].widdershins_parent = widdershins_parent_id{edge_id{99}}; },
         .expected = malformed},
    };
}

void add_shape_row(shape_row const& row)
{
    add_test(std::string{row_prefix} + "graph_shape." + std::string{row.name}, [row] {
        graph scene = row.scene;
        row.corrupt(scene);
        expect_geometry_outcome(skeleton_solver::detail::check_graph_shape(scene), row.expected);
    });
}

loop make_loop(int start, int count)
{
    return loop{.start = skeleton_solver::exterior_id{start}, .count = count};
}

graph make_square_with_loops(std::vector<loop> table)
{
    graph scene = make_square_graph();
    scene.loops = std::move(table);
    return scene;
}

std::vector<tile_row> make_tile_rows()
{
    return {
        {.name = "one_loop_tiles", .scene = make_square_graph(), .tiles = true},
        {.name = "two_loops_tile", .scene = make_holed_graph(), .tiles = true},
        {.name = "loop_of_no_edge_tiles",
         .scene = make_square_with_loops({make_loop(0, 4), make_loop(4, 0)}),
         .tiles = true},
        {.name = "gap", .scene = make_square_with_loops({make_loop(0, 2), make_loop(3, 1)}), .tiles = false},
        {.name = "overlap", .scene = make_square_with_loops({make_loop(0, 3), make_loop(2, 2)}), .tiles = false},
        {.name = "empty_table", .scene = make_square_with_loops({}), .tiles = false},
        {.name = "loop_past_ids", .scene = make_square_with_loops({make_loop(0, 5)}), .tiles = false},
        {.name = "negative_start",
         .scene = make_square_with_loops({make_loop(-1, 2), make_loop(1, 3)}),
         .tiles = false},
        {.name = "negative_count",
         .scene = make_square_with_loops({make_loop(0, 5), make_loop(4, -1)}),
         .tiles = false},
    };
}

void add_tile_row(tile_row const& row)
{
    add_test(std::string{row_prefix} + "loops_tile." + std::string{row.name},
             [row] { EXPECT_EQ(skeleton_solver::detail::do_loops_tile(row.scene), row.tiles); });
}

void check_each_kind_has_its_own_sentence()
{
    constexpr std::array kinds{geometry_error_kind::incomplete_result,
                               geometry_error_kind::invalid_offset,
                               geometry_error_kind::invalid_min_edge_length,
                               geometry_error_kind::invalid_mitre_tolerance,
                               geometry_error_kind::untraceable_face,
                               geometry_error_kind::malformed_result,
                               geometry_error_kind::unsupported_floating_point_environment};
    std::set<std::string> sentences;
    for (geometry_error_kind const kind : kinds)
    {
        geometry_error const made = skeleton_solver::detail::make_geometry_error(kind);
        EXPECT_EQ(static_cast<int>(made.kind), static_cast<int>(kind));
        EXPECT_FALSE(made.detail.empty());
        sentences.insert(made.detail);
    }
    EXPECT_EQ(sentences.size(), kinds.size());
}
}
