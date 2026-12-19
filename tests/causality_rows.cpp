#include "causality_check.h"
#include "causality_scenes.h"
#include "causality_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "stage_states.h"
#include "test_registry.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/normalisation.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <limits>
#include <set>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::causality_oracle;
using skeleton_solver::edge_id;
using skeleton_solver::graph;
using skeleton_solver::node_id;
using skeleton_solver::to_unit_factor;
using skeleton_solver::vector2;

// The scenes' decimals are no binary fractions, so their magnitudes are compared within this much.
inline constexpr double decimal_tolerance = 1e-12;
inline constexpr double exact = 0;

struct causality_row
{
    std::string name;
    graph scene;
    skeleton_solver::perceptual_floor_length floor;
    to_unit_factor to_unit;
    std::vector<expected_violation> expected;
    double tolerance;
};

void add_causality_table(std::vector<causality_row> const& rows);
void check_causality_row(causality_row const& row);
void check_violations_ordered_by_oracle();
void check_one_sentence_per_oracle();
void check_node_without_interior_edge_skipped();
[[nodiscard]] std::vector<causality_row> make_offset_rows();
[[nodiscard]] std::vector<causality_row> make_clearance_rows();
[[nodiscard]] std::vector<causality_row> make_direction_rows();
[[nodiscard]] std::vector<causality_row> make_rate_rows();
[[nodiscard]] expected_violation expect_at_edge(causality_oracle oracle, int id, double magnitude);
[[nodiscard]] graph with_wall_basis(graph scene, int wall, vector2 basis);

void add_causality_rows()
{
    add_causality_table(make_offset_rows());
    add_causality_table(make_clearance_rows());
    add_causality_table(make_direction_rows());
    add_causality_table(make_rate_rows());
    add_test("skeleton.solve_stages.causality.ordered_by_oracle_then_id", check_violations_ordered_by_oracle);
    add_test("skeleton.solve_stages.causality.one_sentence_per_oracle", check_one_sentence_per_oracle);
    add_test("skeleton.solve_stages.causality.node_without_interior_edge_skipped",
             check_node_without_interior_edge_skipped);
    add_wall_time_rows();
}

void add_causality_table(std::vector<causality_row> const& rows)
{
    for (causality_row const& row : rows)
    {
        add_test("skeleton.solve_stages.causality." + row.name, [row] { check_causality_row(row); });
    }
}

void check_causality_row(causality_row const& row)
{
    expect_violations(skeleton_solver::detail::find_causality_violations(row.scene, row.floor, row.to_unit),
                      row.expected, row.tolerance);
}

expected_violation expect_at_edge(causality_oracle oracle, int id, double magnitude)
{
    return expected_violation{.oracle = oracle, .element = edge_id{id}, .magnitude = magnitude};
}

constexpr skeleton_solver::perceptual_floor_length default_floor{1e-6};
constexpr to_unit_factor caller_units{1};

// Offset (35): the target's time against the source's, cross-multiplied, at the floor of the faster wall.
std::vector<causality_row> make_offset_rows()
{
    constexpr double within_floor = 0.5 - 1e-7;
    constexpr double beyond_floor = 0.5 - 2e-6;
    constexpr double hidden_by_unit_scale = 0.5 - 1.5e-6;
    constexpr skeleton_solver::perceptual_floor_length coarse_floor{0.125};
    constexpr to_unit_factor halved{0.5};
    return {
        {.name = "offset_worked_example_violates",
         .scene = make_offset_scene(0.4).graph,
         .floor = default_floor,
         .to_unit = caller_units,
         .expected = {expect_at_edge(causality_oracle::offset, 4, 0.1)},
         .tolerance = decimal_tolerance},
        {.name = "offset_later_target_is_clean",
         .scene = make_offset_scene(0.6).graph,
         .floor = default_floor,
         .to_unit = caller_units,
         .expected = {},
         .tolerance = exact},
        {.name = "offset_within_floor_is_clean",
         .scene = make_offset_scene(within_floor).graph,
         .floor = default_floor,
         .to_unit = caller_units,
         .expected = {},
         .tolerance = exact},
        {.name = "offset_beyond_floor_violates",
         .scene = make_offset_scene(beyond_floor).graph,
         .floor = default_floor,
         .to_unit = caller_units,
         .expected = {expect_at_edge(causality_oracle::offset, 4, 2e-6)},
         .tolerance = decimal_tolerance},
        {.name = "offset_at_the_bar_is_clean",
         .scene = make_offset_scene(0.375).graph,
         .floor = coarse_floor,
         .to_unit = caller_units,
         .expected = {},
         .tolerance = exact},
        {.name = "offset_past_the_bar_violates",
         .scene = make_offset_scene(0.25).graph,
         .floor = coarse_floor,
         .to_unit = caller_units,
         .expected = {expect_at_edge(causality_oracle::offset, 4, 0.25)},
         .tolerance = exact},
        {.name = "offset_unit_scale_hides_a_gap_under_the_floor",
         .scene = make_offset_scene(hidden_by_unit_scale).graph,
         .floor = default_floor,
         .to_unit = halved,
         .expected = {},
         .tolerance = exact},
        {.name = "offset_caller_units_show_the_same_gap",
         .scene = make_offset_scene(hidden_by_unit_scale).graph,
         .floor = default_floor,
         .to_unit = caller_units,
         .expected = {expect_at_edge(causality_oracle::offset, 4, 1.5e-6)},
         .tolerance = decimal_tolerance},
        {.name = "offset_magnitude_is_in_unit_space",
         .scene = make_offset_scene(0.4).graph,
         .floor = default_floor,
         .to_unit = halved,
         .expected = {expect_at_edge(causality_oracle::offset, 4, 0.05)},
         .tolerance = decimal_tolerance},
        {.name = "offset_cross_multiplies_the_weights",
         .scene = make_weighted_offset_scene().graph,
         .floor = default_floor,
         .to_unit = caller_units,
         .expected = {expect_at_edge(causality_oracle::offset, 4, 0.25)},
         .tolerance = exact},
        {.name = "offset_to_an_exterior_node_is_dated_at_zero",
         .scene = make_exterior_target_scene().graph,
         .floor = default_floor,
         .to_unit = caller_units,
         .expected = {expect_at_edge(causality_oracle::offset, 4, 0.5)},
         .tolerance = exact},
    };
}

// Clearance (36): `reached` by the slowest weight against `standing` by the dating weight, at the faster of the two.
std::vector<causality_row> make_clearance_rows()
{
    constexpr skeleton_solver::perceptual_floor_length coarse_floor{0.125};
    auto const at_node = [](int id, double magnitude) {
        return expected_violation{
            .oracle = causality_oracle::clearance, .element = node_id{id}, .magnitude = magnitude};
    };
    return {
        {.name = "clearance_violates_at_unit_weights",
         .scene = make_clearance_scene(1.75, {1, 1, 1, 1}).graph,
         .floor = default_floor,
         .to_unit = caller_units,
         .expected = {at_node(4, 1.5)},
         .tolerance = exact},
        {.name = "clearance_at_the_bar_is_clean",
         .scene = make_clearance_scene(1.0625, {1, 1, 1, 1}).graph,
         .floor = coarse_floor,
         .to_unit = caller_units,
         .expected = {},
         .tolerance = exact},
        {.name = "clearance_past_the_bar_violates",
         .scene = make_clearance_scene(1.125, {1, 1, 1, 1}).graph,
         .floor = coarse_floor,
         .to_unit = caller_units,
         .expected = {at_node(4, 0.25)},
         .tolerance = exact},
        {.name = "clearance_faster_dating_wall_is_clean",
         .scene = make_clearance_scene(1.25, {2, 1, 1, 1}).graph,
         .floor = default_floor,
         .to_unit = caller_units,
         .expected = {},
         .tolerance = exact},
        {.name = "clearance_magnitude_is_stated_on_the_faster_wall",
         .scene = make_clearance_scene(1.75, {2, 1, 1, 1}).graph,
         .floor = default_floor,
         .to_unit = caller_units,
         .expected = {at_node(4, 1.25)},
         .tolerance = exact},
        {.name = "clearance_uses_the_slowest_wall_not_the_dating_wall",
         .scene = make_clearance_scene(1.25, {2, 2, 2, 1}).graph,
         .floor = default_floor,
         .to_unit = caller_units,
         .expected = {},
         .tolerance = exact},
        {.name = "clearance_equal_weights_of_two_violate",
         .scene = make_clearance_scene(1.25, {2, 2, 2, 2}).graph,
         .floor = default_floor,
         .to_unit = caller_units,
         .expected = {at_node(4, 0.5)},
         .tolerance = exact},
        {.name = "clearance_missing_weights_read_as_one",
         .scene = make_clearance_scene(1.75, {}).graph,
         .floor = default_floor,
         .to_unit = caller_units,
         .expected = {at_node(4, 1.5)},
         .tolerance = exact},
        {.name = "clearance_reads_every_loop",
         .scene = make_holed_clearance_scene().graph,
         .floor = default_floor,
         .to_unit = caller_units,
         .expected = {at_node(8, 2.5)},
         .tolerance = exact},
    };
}

// Direction (37): a travel longer than the floor must have a positive dot with the basis; a NaN has none.
std::vector<causality_row> make_direction_rows()
{
    constexpr double not_a_number = std::numeric_limits<double>::quiet_NaN();
    constexpr skeleton_solver::perceptual_floor_length quarter{0.25};
    constexpr skeleton_solver::perceptual_floor_length half{0.5};
    constexpr skeleton_solver::perceptual_floor_length tenth{0.1};
    constexpr skeleton_solver::perceptual_floor_length three_tenths{0.3};
    constexpr to_unit_factor halved{0.5};
    vector2 const upwards = point(0, 1);
    vector2 const sideways = point(1, 0);
    travel_end const behind{point(0.5, 0.75)};
    return {
        {.name = "direction_backwards_travel_violates",
         .scene = make_direction_scene(behind, upwards).graph,
         .floor = default_floor,
         .to_unit = caller_units,
         .expected = {expect_at_edge(causality_oracle::direction, 4, 0.5)},
         .tolerance = exact},
        {.name = "direction_forwards_travel_is_clean",
         .scene = make_direction_scene(travel_end{point(0.5, 1.5)}, upwards).graph,
         .floor = default_floor,
         .to_unit = caller_units,
         .expected = {},
         .tolerance = exact},
        {.name = "direction_perpendicular_travel_violates_with_a_negative_zero",
         .scene = make_direction_scene(behind, sideways).graph,
         .floor = default_floor,
         .to_unit = caller_units,
         .expected = {expect_at_edge(causality_oracle::direction, 4, -0.0)},
         .tolerance = exact},
        {.name = "direction_travel_at_the_floor_is_skipped",
         .scene = make_direction_scene(behind, upwards).graph,
         .floor = half,
         .to_unit = caller_units,
         .expected = {},
         .tolerance = exact},
        {.name = "direction_travel_beyond_the_floor_violates",
         .scene = make_direction_scene(behind, upwards).graph,
         .floor = quarter,
         .to_unit = caller_units,
         .expected = {expect_at_edge(causality_oracle::direction, 4, 0.5)},
         .tolerance = exact},
        {.name = "direction_nan_travel_violates",
         .scene = make_direction_scene(travel_end{point(not_a_number, 0.75)}, upwards).graph,
         .floor = default_floor,
         .to_unit = caller_units,
         .expected = {expect_at_edge(causality_oracle::direction, 4, not_a_number)},
         .tolerance = exact},
        {.name = "direction_length_is_carried_by_the_unit_scale",
         .scene = make_direction_scene(behind, upwards).graph,
         .floor = three_tenths,
         .to_unit = halved,
         .expected = {},
         .tolerance = exact},
        {.name = "direction_magnitude_is_in_unit_space",
         .scene = make_direction_scene(behind, upwards).graph,
         .floor = tenth,
         .to_unit = halved,
         .expected = {expect_at_edge(causality_oracle::direction, 4, 0.25)},
         .tolerance = exact},
    };
}

// Rate (38): a negative rate against the clockwise parent, unless the parents are antiparallel at the resolution.
// The resolution at the floor 1e-6 is about 1.8e-5, so a sine of 1e-6 lies under it and one of 1e-3 over it.
std::vector<causality_row> make_rate_rows()
{
    constexpr double not_a_number = std::numeric_limits<double>::quiet_NaN();
    graph const antiparallel = make_rate_scene(parents(0, 2), point(-1e-9, 1)).graph;
    return {
        {.name = "rate_negative_violates",
         .scene = make_rate_scene(parents(0, 1), point(-1, 0)).graph,
         .floor = default_floor,
         .to_unit = caller_units,
         .expected = {expect_at_edge(causality_oracle::rate, 4, 1)},
         .tolerance = exact},
        {.name = "rate_negative_between_antiparallel_parents_is_clean",
         .scene = antiparallel,
         .floor = default_floor,
         .to_unit = caller_units,
         .expected = {},
         .tolerance = exact},
        {.name = "rate_negative_within_the_resolution_is_clean",
         .scene = with_wall_basis(antiparallel, 2, point(-1e-6, -1)),
         .floor = default_floor,
         .to_unit = caller_units,
         .expected = {},
         .tolerance = exact},
        {.name = "rate_negative_beyond_the_resolution_violates",
         .scene = with_wall_basis(antiparallel, 2, point(-1e-3, -1)),
         .floor = default_floor,
         .to_unit = caller_units,
         .expected = {expect_at_edge(causality_oracle::rate, 4, 1e-9)},
         .tolerance = exact},
        {.name = "rate_positive_is_clean",
         .scene = make_rate_scene(parents(0, 3), point(1, 0)).graph,
         .floor = default_floor,
         .to_unit = caller_units,
         .expected = {},
         .tolerance = exact},
        {.name = "rate_zero_is_clean",
         .scene = make_rate_scene(parents(0, 3), point(0, 1)).graph,
         .floor = default_floor,
         .to_unit = caller_units,
         .expected = {},
         .tolerance = exact},
        {.name = "rate_nan_is_clean",
         .scene = make_rate_scene(parents(0, 1), point(not_a_number, 1)).graph,
         .floor = default_floor,
         .to_unit = caller_units,
         .expected = {},
         .tolerance = exact},
    };
}

graph with_wall_basis(graph scene, int wall, vector2 basis)
{
    scene.edges[static_cast<std::size_t>(wall)].basis = basis;
    return scene;
}

// Edge 4 and 8 are rate violations, 5 an offset one, 6 a direction one and node 8 a clearance one: any order of the
// ids alone would give the rate violations first.
void check_violations_ordered_by_oracle()
{
    graph const scene = make_all_oracles_scene().graph;
    expect_violations(
        skeleton_solver::detail::find_causality_violations(scene, default_floor, caller_units),
        {expect_at_edge(causality_oracle::offset, 5, 0.1),
         expected_violation{.oracle = causality_oracle::clearance, .element = node_id{8}, .magnitude = 1.5},
         expect_at_edge(causality_oracle::direction, 6, 0.5), expect_at_edge(causality_oracle::rate, 4, 1),
         expect_at_edge(causality_oracle::rate, 8, 1)},
        decimal_tolerance);
}

void check_one_sentence_per_oracle()
{
    graph const scene = make_all_oracles_scene().graph;
    std::vector<skeleton_solver::diagnostic> const found =
        skeleton_solver::detail::find_causality_violations(scene, default_floor, caller_units);
    std::vector<skeleton_solver::diagnostic> const again =
        skeleton_solver::detail::find_causality_violations(scene, default_floor, caller_units);
    ASSERT_EQ(found.size(), again.size());
    std::set<std::string> sentences;
    for (std::size_t index = 0; index < found.size(); ++index)
    {
        sentences.insert(found[index].detail);
        EXPECT_EQ(found[index].detail, again[index].detail);
    }
    EXPECT_EQ(sentences.size(), 4U);
}

// A node at (5, 5) lies far past every wall, and no violation names it as it has no incident interior edge.
void check_node_without_interior_edge_skipped()
{
    skeleton_solver::detail::solver_state state = make_square_state_with_bisectors(0);
    static_cast<void>(add_hand_node(state.graph, point(5, 5)));
    EXPECT_TRUE(skeleton_solver::detail::find_causality_violations(state.graph, default_floor, caller_units).empty());
}
}
