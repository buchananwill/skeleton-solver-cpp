#include "causality_check.h"
#include "default_floor.h"
#include "solve_stages_causality_checks.h"
#include "solve_stages_causality_rate_rows.h"
#include "solve_stages_causality_row.h"
#include "solve_stages_causality_scenes.h"
#include "solve_stages_checks.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "test_registry.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/normalisation.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <cstddef>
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

inline constexpr skeleton_solver::perceptual_floor_length coarse_floor{0.125};
inline constexpr to_unit_factor halved{0.5};

void add_causality_table(std::vector<causality_row> const& rows);
void check_causality_row(causality_row const& row);
void check_violations_ordered_by_oracle();
void check_one_sentence_per_oracle();
void check_node_without_interior_edge_skipped();
[[nodiscard]] std::vector<causality_row> make_offset_rows();
[[nodiscard]] std::vector<causality_row> make_clearance_rows();
[[nodiscard]] std::vector<causality_row> make_direction_rows();
[[nodiscard]] std::vector<causality_row> make_skipped_edge_rows();

void add_causality_rows()
{
    add_causality_table(make_offset_rows());
    add_causality_table(make_clearance_rows());
    add_causality_table(make_direction_rows());
    add_causality_table(make_rate_rows());
    add_causality_table(make_skipped_edge_rows());
    add_test("skeleton.solve_stages.causality.ordered_by_oracle_then_id", check_violations_ordered_by_oracle);
    add_test("skeleton.solve_stages.causality.one_sentence_per_oracle", check_one_sentence_per_oracle);
    add_test("skeleton.solve_stages.causality.node_without_interior_edge_skipped",
             check_node_without_interior_edge_skipped);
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
                      row.expected, row.comparison);
}

// Offset (35): the target's time against the source's, cross-multiplied, at the floor of the faster wall.
std::vector<causality_row> make_offset_rows()
{
    constexpr double within_floor = 0.5 - 1e-7;
    constexpr double beyond_floor = 0.5 - 2e-6;
    constexpr double hidden_by_unit_scale = 0.5 - 1.5e-6;
    return {
        {.name = "offset_worked_example_violates",
         .scene = make_offset_scene(0.4),
         .expected = {make_edge_violation(causality_oracle::offset, edge_id{4}, 0.1)},
         .comparison = magnitude_comparison::near_decimal},
        {.name = "offset_later_target_is_clean", .scene = make_offset_scene(0.6), .expected = {}},
        {.name = "offset_within_floor_is_clean", .scene = make_offset_scene(within_floor), .expected = {}},
        {.name = "offset_beyond_floor_violates",
         .scene = make_offset_scene(beyond_floor),
         .expected = {make_edge_violation(causality_oracle::offset, edge_id{4}, 2e-6)},
         .comparison = magnitude_comparison::near_decimal},
        {.name = "offset_at_the_bar_is_clean",
         .scene = make_offset_scene(0.375),
         .expected = {},
         .floor = coarse_floor},
        {.name = "offset_past_the_bar_violates",
         .scene = make_offset_scene(0.25),
         .expected = {make_edge_violation(causality_oracle::offset, edge_id{4}, 0.25)},
         .floor = coarse_floor},
        {.name = "offset_unit_scale_hides_a_gap_under_the_floor",
         .scene = make_offset_scene(hidden_by_unit_scale),
         .expected = {},
         .to_unit = halved},
        {.name = "offset_caller_units_show_the_same_gap",
         .scene = make_offset_scene(hidden_by_unit_scale),
         .expected = {make_edge_violation(causality_oracle::offset, edge_id{4}, 1.5e-6)},
         .comparison = magnitude_comparison::near_decimal},
        {.name = "offset_magnitude_is_in_unit_space",
         .scene = make_offset_scene(0.4),
         .expected = {make_edge_violation(causality_oracle::offset, edge_id{4}, 0.05)},
         .to_unit = halved,
         .comparison = magnitude_comparison::near_decimal},
        {.name = "offset_cross_multiplies_the_weights",
         .scene = make_weighted_offset_scene(),
         .expected = {make_edge_violation(causality_oracle::offset, edge_id{4}, 0.25)}},
        {.name = "offset_to_an_exterior_node_is_dated_at_zero",
         .scene = make_exterior_target_scene(),
         .expected = {make_edge_violation(causality_oracle::offset, edge_id{4}, 0.5)}},
        {.name = "offset_target_not_a_number_only_direction_violates_nan",
         .scene = make_offset_scene(not_a_number),
         .expected = {make_edge_violation(causality_oracle::direction, edge_id{4}, not_a_number)}},
        // A hand-set weight carries the sign to the comparison because distances are unsigned.
        {.name = "offset_positive_zero_weight_ties", .scene = make_corner_run_scene(1, {0.0, 1, 1, 1}), .expected = {}},
        {.name = "offset_negative_zero_weight_ties_signed_zero",
         .scene = make_corner_run_scene(1, {-0.0, 1, 1, 1}),
         .expected = {}},
    };
}

// Clearance (36): `reached` by the slowest weight against `standing` by the dating weight, at the faster of the two.
std::vector<causality_row> make_clearance_rows()
{
    return {
        {.name = "clearance_violates_at_unit_weights",
         .scene = make_corner_run_scene(1.75, {1, 1, 1, 1}),
         .expected = {make_node_violation(causality_oracle::clearance, node_id{4}, 1.5)}},
        {.name = "clearance_at_the_bar_is_clean",
         .scene = make_corner_run_scene(1.0625, {1, 1, 1, 1}),
         .expected = {},
         .floor = coarse_floor},
        {.name = "clearance_past_the_bar_violates",
         .scene = make_corner_run_scene(1.125, {1, 1, 1, 1}),
         .expected = {make_node_violation(causality_oracle::clearance, node_id{4}, 0.25)},
         .floor = coarse_floor},
        {.name = "clearance_unit_scale_hides_a_gap_under_the_floor",
         .scene = make_corner_run_scene(1.125, {1, 1, 1, 1}),
         .expected = {},
         .floor = coarse_floor,
         .to_unit = halved},
        {.name = "clearance_magnitude_is_in_unit_space",
         .scene = make_corner_run_scene(1.75, {1, 1, 1, 1}),
         .expected = {make_node_violation(causality_oracle::clearance, node_id{4}, 0.75)},
         .to_unit = halved},
        {.name = "clearance_faster_dating_wall_is_clean",
         .scene = make_corner_run_scene(1.25, {2, 1, 1, 1}),
         .expected = {}},
        {.name = "clearance_magnitude_is_stated_on_the_faster_wall",
         .scene = make_corner_run_scene(1.75, {2, 1, 1, 1}),
         .expected = {make_node_violation(causality_oracle::clearance, node_id{4}, 1.25)}},
        {.name = "clearance_uses_the_slowest_wall_not_the_dating_wall",
         .scene = make_corner_run_scene(1.25, {2, 2, 2, 1}),
         .expected = {}},
        {.name = "clearance_equal_weights_of_two_violate",
         .scene = make_corner_run_scene(1.25, {2, 2, 2, 2}),
         .expected = {make_node_violation(causality_oracle::clearance, node_id{4}, 0.5)}},
        {.name = "clearance_missing_weights_read_as_one",
         .scene = make_corner_run_scene(1.75, {}),
         .expected = {make_node_violation(causality_oracle::clearance, node_id{4}, 1.5)}},
        {.name = "clearance_reads_every_loop",
         .scene = make_holed_clearance_scene(),
         .expected = {make_node_violation(causality_oracle::clearance, node_id{8}, 2.5)}},
        {.name = "clearance_target_not_a_number_only_direction_violates_nan",
         .scene = make_corner_run_scene(not_a_number, {1, 1, 1, 1}),
         .expected = {make_edge_violation(causality_oracle::direction, edge_id{4}, not_a_number)}},
        {.name = "clearance_positive_zero_slowest_weight_ties",
         .scene = make_corner_run_scene(2, {1, 1, 1, 0.0}),
         .expected = {}},
        {.name = "clearance_negative_zero_slowest_weight_ties_signed_zero",
         .scene = make_corner_run_scene(2, {1, 1, 1, -0.0}),
         .expected = {}},
    };
}

// Direction (37): a travel longer than the floor must have a positive dot with the basis; a NaN has none.
std::vector<causality_row> make_direction_rows()
{
    constexpr skeleton_solver::perceptual_floor_length quarter{0.25};
    constexpr skeleton_solver::perceptual_floor_length half{0.5};
    constexpr skeleton_solver::perceptual_floor_length tenth{0.1};
    constexpr skeleton_solver::perceptual_floor_length three_tenths{0.3};
    vector2 const upwards = point(0, 1);
    vector2 const sideways = point(1, 0);
    travel_end const behind{point(0.5, 0.75)};
    return {
        {.name = "direction_backwards_travel_violates",
         .scene = make_direction_scene(behind, upwards),
         .expected = {make_edge_violation(causality_oracle::direction, edge_id{4}, 0.5)}},
        {.name = "direction_forwards_travel_is_clean",
         .scene = make_direction_scene(travel_end{point(0.5, 1.5)}, upwards),
         .expected = {}},
        {.name = "direction_perpendicular_travel_violates_signed_zero",
         .scene = make_direction_scene(behind, sideways),
         .expected = {make_edge_violation(causality_oracle::direction, edge_id{4}, -0.0)}},
        {.name = "direction_travel_at_the_floor_is_skipped",
         .scene = make_direction_scene(behind, upwards),
         .expected = {},
         .floor = half},
        {.name = "direction_travel_beyond_the_floor_violates",
         .scene = make_direction_scene(behind, upwards),
         .expected = {make_edge_violation(causality_oracle::direction, edge_id{4}, 0.5)},
         .floor = quarter},
        {.name = "direction_travel_to_a_non_number_violates_nan",
         .scene = make_direction_scene(travel_end{point(not_a_number, 0.75)}, upwards),
         .expected = {make_edge_violation(causality_oracle::direction, edge_id{4}, not_a_number)}},
        {.name = "direction_length_is_carried_by_the_unit_scale",
         .scene = make_direction_scene(behind, upwards),
         .expected = {},
         .floor = three_tenths,
         .to_unit = halved},
        {.name = "direction_magnitude_is_in_unit_space",
         .scene = make_direction_scene(behind, upwards),
         .expected = {make_edge_violation(causality_oracle::direction, edge_id{4}, 0.25)},
         .floor = tenth,
         .to_unit = halved},
    };
}

// Each edge here is read by oracles that find upstream's `continue` on an absent element, and none of them violates.
std::vector<causality_row> make_skipped_edge_rows()
{
    return {
        {.name = "edge_without_a_target_is_skipped", .scene = make_untargeted_scene(), .expected = {}},
        {.name = "offset_skips_a_target_without_a_date", .scene = make_undated_target_scene(), .expected = {}},
        {.name = "edge_to_a_node_past_the_table_is_skipped", .scene = make_target_past_table_scene(), .expected = {}},
        {.name = "edge_from_a_node_past_the_table_is_skipped", .scene = make_source_past_table_scene(), .expected = {}},
        {.name = "every_absent_element_is_skipped", .scene = make_every_absent_element_scene(), .expected = {}},
    };
}

// Edge 4 and 8 are rate violations, 5 an offset one, 6 a direction one and node 8 a clearance one: any order of the
// ids alone would give the rate violations first.
void check_violations_ordered_by_oracle()
{
    graph const scene = make_all_oracles_scene();
    expect_violations(skeleton_solver::detail::find_causality_violations(scene, default_floor, caller_units),
                      {make_edge_violation(causality_oracle::offset, edge_id{5}, 0.1),
                       make_node_violation(causality_oracle::clearance, node_id{8}, 1.5),
                       make_edge_violation(causality_oracle::direction, edge_id{6}, 0.5),
                       make_edge_violation(causality_oracle::rate, edge_id{4}, 1),
                       make_edge_violation(causality_oracle::rate, edge_id{8}, 1)},
                      magnitude_comparison::near_decimal);
}

void check_one_sentence_per_oracle()
{
    graph const scene = make_all_oracles_scene();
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
    skeleton_solver::detail::solver_state state = skeleton_solver::detail::make_solver_state(make_square_boundary());
    add_hand_node(state.graph, point(5, 5));
    EXPECT_TRUE(skeleton_solver::detail::find_causality_violations(state.graph, default_floor, caller_units).empty());
}
}
