#include "geometry_rows.h"
#include "geometry_scenes.h"
#include "geometry_shape_rows.h"
#include "node_times.h"
#include "same_bits.h"
#include "solve_stages_checks.h"
#include "solver_state.h"
#include "special_values.h"
#include "test_registry.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/geometry_error.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/node_offsets.h>
#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/strong_value.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::clockwise_parent_id;
using skeleton_solver::edge_id;
using skeleton_solver::exterior_id;
using skeleton_solver::geometry_error_kind;
using skeleton_solver::graph;
using skeleton_solver::node_id;
using skeleton_solver::node_offsets;
using skeleton_solver::offset_time;
using skeleton_solver::vector2;
using skeleton_solver::widdershins_parent_id;
using skeleton_solver::detail::solver_state;
using square_weights = skeleton_solver::strong_value<struct square_weights_tag, std::array<double, 4>>;
using expected_times = std::vector<std::optional<double>>; // by node id; empty: no time

inline constexpr std::string_view node_time_prefix = "skeleton.geometry.stages.node_times.";
// One unit in the last place of 1, Number.EPSILON.
inline constexpr double unit_step = 0x1p-52;
// The tolerance of a table whose largest time is 2: 2 * 64 * Number.EPSILON.
inline constexpr double tolerance_at_two = 0x1p-45;
// The larger time of the distance-over-weight row, wall 3's reading of (1, 0.75).
inline constexpr double distance_over_weight_largest = 0.75;

// A node of the square's graph, dated by `wall` through one bisector entering it, or bare where no wall is given.
struct timed_node
{
    vector2 position;
    std::optional<exterior_id> wall;
};

struct node_time_row
{
    std::string_view name;
    square_weights weights;
    std::vector<timed_node> nodes;
    expected_times expected;
};

struct largest_offset_row
{
    std::string_view name;
    node_offsets offsets;
    double expected;
};

[[nodiscard]] square_weights make_unit_weights();
// On the square, a point's distance from wall 0's line is its x and from wall 3's its y, each exact.
[[nodiscard]] timed_node make_timed_node(double x, double y, int wall);
[[nodiscard]] node_time_row make_distance_over_weight_row();
[[nodiscard]] std::vector<node_time_row> make_node_time_rows();
[[nodiscard]] std::vector<largest_offset_row> make_largest_offset_rows();
[[nodiscard]] graph build_timed_scene(node_time_row const& row);
void add_timed_node(solver_state& state, timed_node added);
void expect_times(node_offsets const& actual, expected_times const& expected);
void check_entries_read_the_table();
void check_entries_refuse_an_incomplete_result();
void check_entries_refuse_incomplete_before_malformed();

void add_node_time_rows()
{
    for (auto const& row : make_node_time_rows())
    {
        add_test(std::string{node_time_prefix} + std::string{row.name}, [row] {
            expect_times(skeleton_solver::detail::find_node_offsets(build_timed_scene(row)), row.expected);
        });
    }
    for (auto const& row : make_largest_offset_rows())
    {
        add_test(std::string{node_time_prefix} + std::string{row.name}, [row] {
            EXPECT_TRUE(have_same_bits("largest", "expected",
                                       skeleton_solver::detail::find_largest_offset(row.offsets).value, row.expected));
        });
    }
    add_test(std::string{node_time_prefix} + "entries_read_the_table", check_entries_read_the_table);
    add_test(std::string{node_time_prefix} + "entries_refuse_an_incomplete_result",
             check_entries_refuse_an_incomplete_result);
    add_test(std::string{node_time_prefix} + "entries_refuse_incomplete_before_malformed",
             check_entries_refuse_incomplete_before_malformed);
}

square_weights make_unit_weights()
{
    return square_weights{{1, 1, 1, 1}};
}

timed_node make_timed_node(double x, double y, int wall)
{
    return timed_node{.position = point(x, y), .wall = exterior_id{wall}};
}

node_time_row make_distance_over_weight_row()
{
    return {.name = "exterior_zero_interior_distance_over_weight",
            .weights = square_weights{{4, 1, 1, 1}},
            .nodes = {make_timed_node(2, 1, 0), make_timed_node(1, distance_over_weight_largest, 3)},
            .expected = {0.0, 0.0, 0.0, 0.0, 0.5, distance_over_weight_largest}};
}

std::vector<node_time_row> make_node_time_rows()
{
    return {
        make_distance_over_weight_row(),
        {.name = "node_without_dating_wall_has_no_time",
         .weights = make_unit_weights(),
         .nodes = {{.position = point(1, 1), .wall = std::nullopt}, make_timed_node(0.5, 1, 0)},
         .expected = {0.0, 0.0, 0.0, 0.0, std::nullopt, 0.5}},
        // Geometry 18's worked example, the nodes given in descending order.
        {.name = "worked_example_one_set_at_one",
         .weights = make_unit_weights(),
         .nodes = {make_timed_node(2, 1, 0), make_timed_node(1 + unit_step, 1, 0), make_timed_node(1, 1, 0)},
         .expected = {0.0, 0.0, 0.0, 0.0, 2.0, 1.0, 1.0}},
        // The mean of 1, 1 + 2 ulp and 1 + 4 ulp is exactly the middle member.
        {.name = "later_member_wins_by_strictly_smaller_distance",
         .weights = make_unit_weights(),
         .nodes = {make_timed_node(1 + (4 * unit_step), 1, 0), make_timed_node(1, 1, 0),
                   make_timed_node(1 + (2 * unit_step), 1, 0)},
         .expected = {0.0, 0.0, 0.0, 0.0, 1 + (2 * unit_step), 1 + (2 * unit_step), 1 + (2 * unit_step)}},
        // The mean of 1 and 1 + 2 ulp is 1 + 1 ulp, one ulp from each.
        {.name = "equal_distance_keeps_the_earlier_member",
         .weights = make_unit_weights(),
         .nodes = {make_timed_node(1 + (2 * unit_step), 1, 0), make_timed_node(1, 1, 0)},
         .expected = {0.0, 0.0, 0.0, 0.0, 1.0, 1.0}},
        // +0 over wall 3's weight of -1 is -0, read first; as two keys, both nodes would take it.
        {.name = "positive_and_negative_zero_one_key_signed_zero",
         .weights = square_weights{{1, 1, 1, -1}},
         .nodes = {make_timed_node(1, 0, 3), make_timed_node(0, 1, 0)},
         .expected = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0}},
        // Each gap is exactly the tolerance t, so 1 + 2t joins from 1 + t, the set's last value, though it lies 2t from
        // 1; the mean is the middle member.
        {.name = "set_joins_at_exactly_the_tolerance_from_its_last_value",
         .weights = make_unit_weights(),
         .nodes = {make_timed_node(1 + (2 * tolerance_at_two), 1, 0), make_timed_node(2, 1, 0),
                   make_timed_node(1, 1, 0), make_timed_node(1 + tolerance_at_two, 1, 0)},
         .expected = {0.0, 0.0, 0.0, 0.0, 1 + tolerance_at_two, 2.0, 1 + tolerance_at_two, 1 + tolerance_at_two}},
        // 2^-50 lies within the tolerance of the exterior zeros; in one set with them it would fall to 0.
        {.name = "exterior_zeros_stay_out_of_the_partition",
         .weights = make_unit_weights(),
         .nodes = {make_timed_node(2, 1, 0), make_timed_node(0x1p-50, 1, 0)},
         .expected = {0.0, 0.0, 0.0, 0.0, 2.0, 0x1p-50}},
    };
}

std::vector<largest_offset_row> make_largest_offset_rows()
{
    return {
        {.name = "largest_by_strict_greater_nan",
         .offsets = {offset_time{0.0}, offset_time{5.0}, offset_time{quiet_nan}, std::nullopt, offset_time{3.0}},
         .expected = 5},
        {.name = "largest_of_nan_alone_is_zero_nan", .offsets = {offset_time{quiet_nan}}, .expected = 0},
        {.name = "largest_from_positive_zero_signed_zero", .offsets = {offset_time{-0.0}, std::nullopt}, .expected = 0},
        {.name = "largest_of_no_node_is_zero", .offsets = {}, .expected = 0},
    };
}

graph build_timed_scene(node_time_row const& row)
{
    solver_state state = skeleton_solver::detail::make_solver_state(make_square_boundary());
    for (timed_node const& added : row.nodes)
    {
        add_timed_node(state, added);
    }
    state.graph.exterior_weights.assign(row.weights.value.begin(), row.weights.value.end());
    return std::move(state.graph);
}

void add_timed_node(solver_state& state, timed_node added)
{
    node_id const timed = add_hand_node(state.graph, added.position);
    if (!added.wall)
    {
        return;
    }
    edge_id const entering =
        add_hand_bisector(state, hand_bisector{.source = node_id{0},
                                               .clockwise_parent = clockwise_parent_id{edge_id{added.wall->value}},
                                               .widdershins_parent = widdershins_parent_id{edge_id{3}},
                                               .basis = point(1, 0)});
    connect_hand_edge(state.graph, entering, timed);
}

void expect_times(node_offsets const& actual, expected_times const& expected)
{
    ASSERT_EQ(actual.size(), expected.size());
    for (std::size_t index = 0; index < expected.size(); ++index)
    {
        std::string const what = "node " + std::to_string(index);
        std::optional<offset_time> const found = actual[index];
        std::optional<double> const wanted = expected[index];
        EXPECT_EQ(found.has_value(), wanted.has_value()) << what;
        if (found && wanted)
        {
            EXPECT_TRUE(have_same_number(what, "expected", found->value, *wanted));
        }
    }
}

void check_entries_read_the_table()
{
    node_time_row const row = make_distance_over_weight_row();
    skeleton_solver::solve_result const solved = make_result(build_timed_scene(row), completeness::complete);
    skeleton_solver::node_offsets_outcome const offsets = skeleton_solver::compute_node_offsets(solved);
    skeleton_solver::max_offset_outcome const largest = skeleton_solver::compute_max_offset(solved);
    ASSERT_TRUE(std::holds_alternative<node_offsets>(offsets));
    ASSERT_TRUE(std::holds_alternative<offset_time>(largest));
    expect_times(std::get<node_offsets>(offsets), row.expected);
    EXPECT_TRUE(
        have_same_bits("largest", "expected", std::get<offset_time>(largest).value, distance_over_weight_largest));
}

void check_entries_refuse_an_incomplete_result()
{
    skeleton_solver::solve_result const solved =
        make_result(build_timed_scene(make_distance_over_weight_row()), completeness::incomplete);
    expect_geometry_outcome(read_error(skeleton_solver::compute_node_offsets(solved)),
                            geometry_error_kind::incomplete_result);
    expect_geometry_outcome(read_error(skeleton_solver::compute_max_offset(solved)),
                            geometry_error_kind::incomplete_result);
}

// Completeness is checked before the graph's shape.
void check_entries_refuse_incomplete_before_malformed()
{
    shape_check_row const row = make_exterior_shape_rows().front();
    graph scene = row.scene;
    row.corrupt(scene);
    skeleton_solver::solve_result const solved = make_result(std::move(scene), completeness::incomplete);
    expect_geometry_outcome(read_error(skeleton_solver::compute_node_offsets(solved)),
                            geometry_error_kind::incomplete_result);
    expect_geometry_outcome(read_error(skeleton_solver::compute_max_offset(solved)),
                            geometry_error_kind::incomplete_result);
}
}
