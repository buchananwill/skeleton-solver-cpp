#include "corpus_read.h"
#include "suites.h"
#include "test_registry.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/strong_value.h>

#include <gtest/gtest.h>

#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <optional>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/outcome_comparison.h>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver_tests
{
namespace detail
{
using result_change = std::function<void(skeleton_solver::stepped_solve_result&)>;
using refusal_change = std::function<void(skeleton_solver::input_refusal&)>;
using difference_place = skeleton_solver::strong_value<struct difference_place_tag, std::string>;
using difference_line = skeleton_solver::strong_value<struct difference_line_tag, std::string>;

struct changed_row
{
    std::string name;
    difference_place place; // the one line's start
    result_change change;
};

struct changed_refusal_row
{
    std::string name;
    std::vector<difference_place> places; // each line's start, in order
    refusal_change change;
};

[[nodiscard]] skeleton_solver_oracle::case_record make_expected_with_diagnostic();
[[nodiscard]] skeleton_solver_oracle::case_record make_refused_record();
[[nodiscard]] skeleton_solver::diagnostic make_causality();
[[nodiscard]] std::vector<changed_row> make_changed_rows();
[[nodiscard]] std::vector<changed_refusal_row> make_changed_refusal_rows();
[[nodiscard]] double make_other_nan();
void check_changed(changed_row const& row);
void check_changed_refusal(changed_refusal_row const& row);
void check_equal_solved();
void check_equal_refused();
void check_ignored_details();
void check_nans();
void check_outcome_kinds();
void check_diagnostic_kinds_spelled();
void check_refusal_kinds_spelled();
}

void add_oracle_reader_outcome_tests()
{
    for (auto const& row : detail::make_changed_rows())
    {
        add_test("skeleton.oracle_reader.outcome.changed_" + row.name, [row] { detail::check_changed(row); });
    }
    for (auto const& row : detail::make_changed_refusal_rows())
    {
        add_test("skeleton.oracle_reader.outcome.refusal_" + row.name, [row] { detail::check_changed_refusal(row); });
    }
    add_test("skeleton.oracle_reader.outcome.equal_solved", detail::check_equal_solved);
    add_test("skeleton.oracle_reader.outcome.equal_refused", detail::check_equal_refused);
    add_test("skeleton.oracle_reader.outcome.details_are_ignored", detail::check_ignored_details);
    add_test("skeleton.oracle_reader.outcome.nans_are_equal_by_being_nan", detail::check_nans);
    add_test("skeleton.oracle_reader.outcome.solved_against_refused", detail::check_outcome_kinds);
    add_test("skeleton.oracle_reader.outcome.diagnostic_kinds_are_spelled", detail::check_diagnostic_kinds_spelled);
    add_test("skeleton.oracle_reader.outcome.refusal_kinds_are_spelled", detail::check_refusal_kinds_spelled);
}

namespace detail
{
skeleton_solver::diagnostic make_causality()
{
    return skeleton_solver::diagnostic{
        .kind = skeleton_solver::diagnostic_kind::causality_violation,
        .detail = "",
        .causality = skeleton_solver::causality_detail{.oracle = skeleton_solver::causality_oracle::clearance,
                                                       .element_id = skeleton_solver::node_id{1},
                                                       .magnitude = 0.5}};
}

// The triangle's record with one causality diagnostic added, so that each field of one can be changed.
skeleton_solver_oracle::case_record make_expected_with_diagnostic()
{
    skeleton_solver_oracle::case_record record =
        read_parsed("cases/single/triangle.case", skeleton_solver_oracle::read_case)
            .value_or(skeleton_solver_oracle::case_record{});
    if (std::holds_alternative<skeleton_solver::stepped_solve_result>(record.outcome))
    {
        std::get<skeleton_solver::stepped_solve_result>(record.outcome).result.diagnostics.push_back(make_causality());
    }
    return record;
}

skeleton_solver_oracle::case_record make_refused_record()
{
    return skeleton_solver_oracle::case_record{
        .input = {},
        .outcome = skeleton_solver::input_refusal{.kind = skeleton_solver::refusal_kind::weight_count,
                                                  .loop = skeleton_solver::loop_index{1},
                                                  .index = skeleton_solver::input_edge_index{2},
                                                  .detail = ""}};
}

double make_other_nan()
{
    return std::bit_cast<double>(std::bit_cast<std::uint64_t>(std::numeric_limits<double>::quiet_NaN()) | 1U);
}

std::vector<changed_row> make_changed_rows()
{
    using skeleton_solver::stepped_solve_result;
    return {
        {.name = "node_position_by_one_bit",
         .place = difference_place{"snapshot 0 node 0 position x"},
         .change =
             [](stepped_solve_result& changed) {
                 changed.snapshots[0].nodes[0].position.x =
                     std::nextafter(changed.snapshots[0].nodes[0].position.x, 1.0);
             }},
        {.name = "node_of_a_later_snapshot",
         .place = difference_place{"snapshot 1 node 3 position y"},
         .change =
             [](stepped_solve_result& changed) {
                 changed.snapshots[1].nodes[3].position.y =
                     std::nextafter(changed.snapshots[1].nodes[3].position.y, 9.0);
             }},
        {.name = "signed_zero",
         .place = difference_place{"snapshot 0 node 0 position x"},
         .change = [](stepped_solve_result& changed) { changed.snapshots[0].nodes[0].position.x = -0.0; }},
        {.name = "in_edge_id",
         .place = difference_place{"snapshot 1 node 3 in_edges item 0"},
         .change = [](stepped_solve_result& changed) { changed.snapshots[1].nodes[3].in_edges.value[0].value = 7; }},
        {.name = "in_edge_added",
         .place = difference_place{"snapshot 0 node 0 in_edges count"},
         .change =
             [](stepped_solve_result& changed) {
                 changed.snapshots[0].nodes[0].in_edges.value.push_back(skeleton_solver::edge_id{0});
             }},
        {.name = "out_edge_added",
         .place = difference_place{"snapshot 0 node 0 out_edges count"},
         .change =
             [](stepped_solve_result& changed) {
                 changed.snapshots[0].nodes[0].out_edges.value.push_back(skeleton_solver::edge_id{0});
             }},
        {.name = "node_dropped",
         .place = difference_place{"snapshot 0 node count"},
         .change = [](stepped_solve_result& changed) { changed.snapshots[0].nodes.pop_back(); }},
        {.name = "edge_dropped",
         .place = difference_place{"snapshot 0 edge count"},
         .change = [](stepped_solve_result& changed) { changed.snapshots[0].edges.pop_back(); }},
        {.name = "edge_source",
         .place = difference_place{"snapshot 0 edge 0 source"},
         .change =
             [](stepped_solve_result& changed) {
                 changed.snapshots[0].edges[0].source =
                     skeleton_solver::node_id{changed.snapshots[0].edges[0].source.value + 1};
             }},
        {.name = "edge_target_removed",
         .place = difference_place{"snapshot 1 edge 3 target"},
         .change = [](stepped_solve_result& changed) { changed.snapshots[1].edges[3].target = std::nullopt; }},
        {.name = "edge_target",
         .place = difference_place{"snapshot 0 edge 0 target"},
         .change =
             [](stepped_solve_result& changed) { changed.snapshots[0].edges[0].target = skeleton_solver::node_id{2}; }},
        {.name = "edge_basis",
         .place = difference_place{"snapshot 0 edge 0 basis y"},
         .change = [](stepped_solve_result& changed) { changed.snapshots[0].edges[0].basis.y *= -1; }},
        {.name = "edge_basis_x",
         .place = difference_place{"snapshot 0 edge 0 basis x"},
         .change =
             [](stepped_solve_result& changed) {
                 changed.snapshots[0].edges[0].basis.x = std::nextafter(changed.snapshots[0].edges[0].basis.x, 99.0);
             }},
        {.name = "interior_edge_dropped",
         .place = difference_place{"snapshot 0 interior edge count"},
         .change = [](stepped_solve_result& changed) { changed.snapshots[0].interior_edges.pop_back(); }},
        {.name = "interior_edge_id",
         .place = difference_place{"snapshot 0 interior edge 0 edge_id"},
         .change = [](stepped_solve_result& changed) { changed.snapshots[0].interior_edges[0].edge_id.value += 1; }},
        {.name = "interior_edge_clockwise_parent",
         .place = difference_place{"snapshot 0 interior edge 0 clockwise_parent"},
         .change =
             [](stepped_solve_result& changed) {
                 changed.snapshots[0].interior_edges[0].clockwise_parent.value.value += 1;
             }},
        {.name = "interior_edge_widdershins_parent",
         .place = difference_place{"snapshot 0 interior edge 0 widdershins_parent"},
         .change =
             [](stepped_solve_result& changed) {
                 changed.snapshots[0].interior_edges[0].widdershins_parent.value.value += 1;
             }},
        {.name = "interior_edge_length",
         .place = difference_place{"snapshot 0 interior edge 0 length"},
         .change =
             [](stepped_solve_result& changed) {
                 changed.snapshots[0].interior_edges[0].length = skeleton_solver::length{1.0};
             }},
        {.name = "interior_edge_culled",
         .place = difference_place{"snapshot 0 interior edge 0 culled"},
         .change = [](stepped_solve_result& changed) { changed.snapshots[0].interior_edges[0].culled = true; }},
        {.name = "interior_edge_max_offset_removed",
         .place = difference_place{"snapshot 0 interior edge 0 max_offset"},
         .change =
             [](stepped_solve_result& changed) { changed.snapshots[0].interior_edges[0].max_offset = std::nullopt; }},
        {.name = "snapshot_dropped",
         .place = difference_place{"snapshot count"},
         .change = [](stepped_solve_result& changed) { changed.snapshots.pop_back(); }},
        {.name = "result_graph_exterior_node_count",
         .place = difference_place{"result graph num_exterior_nodes"},
         .change = [](stepped_solve_result& changed) { changed.result.graph.num_exterior_nodes += 1; }},
        {.name = "result_graph_exterior_weight",
         .place = difference_place{"result graph exterior_weights item 0"},
         .change = [](stepped_solve_result& changed) { changed.result.graph.exterior_weights[0] = 2; }},
        {.name = "result_graph_exterior_weight_added",
         .place = difference_place{"result graph exterior_weights count"},
         .change = [](stepped_solve_result& changed) { changed.result.graph.exterior_weights.push_back(1); }},
        {.name = "result_graph_loop_dropped",
         .place = difference_place{"result graph loop count"},
         .change = [](stepped_solve_result& changed) { changed.result.graph.loops.pop_back(); }},
        {.name = "result_graph_loop_start",
         .place = difference_place{"result graph loop 0 start"},
         .change = [](stepped_solve_result& changed) { changed.result.graph.loops[0].start.value += 1; }},
        {.name = "result_graph_loop_count",
         .place = difference_place{"result graph loop 0 count"},
         .change = [](stepped_solve_result& changed) { changed.result.graph.loops[0].count += 1; }},
        {.name = "completeness",
         .place = difference_place{"complete"},
         .change = [](stepped_solve_result& changed) { changed.result.complete = false; }},
        {.name = "normalisation_centre",
         .place = difference_place{"normalisation centre x"},
         .change = [](stepped_solve_result& changed) { changed.result.normalisation.centre.x += 1; }},
        {.name = "normalisation_centre_y",
         .place = difference_place{"normalisation centre y"},
         .change = [](stepped_solve_result& changed) { changed.result.normalisation.centre.y += 1; }},
        {.name = "normalisation_to_unit_scale",
         .place = difference_place{"normalisation to_unit_scale"},
         .change = [](stepped_solve_result& changed) { changed.result.normalisation.to_unit_scale.value += 1; }},
        {.name = "normalisation_from_unit_scale",
         .place = difference_place{"normalisation from_unit_scale"},
         .change = [](stepped_solve_result& changed) { changed.result.normalisation.from_unit_scale.value += 1; }},
        {.name = "normalisation_degenerate_extent",
         .place = difference_place{"normalisation degenerate_extent"},
         .change =
             [](stepped_solve_result& changed) {
                 changed.result.normalisation.degenerate_extent = !changed.result.normalisation.degenerate_extent;
             }},
        {.name = "loop_map_dropped",
         .place = difference_place{"loop map count"},
         .change = [](stepped_solve_result& changed) { changed.result.loop_maps.pop_back(); }},
        {.name = "loop_map_reversed",
         .place = difference_place{"loop map 0 reversed"},
         .change = [](stepped_solve_result& changed) { changed.result.loop_maps[0].reversed = true; }},
        {.name = "loop_map_vertex_removed",
         .place = difference_place{"loop map 0 vertex_to_node item 0"},
         .change = [](stepped_solve_result& changed) { changed.result.loop_maps[0].vertex_to_node[0] = std::nullopt; }},
        {.name = "loop_map_vertex_dropped",
         .place = difference_place{"loop map 0 vertex_to_node count"},
         .change = [](stepped_solve_result& changed) { changed.result.loop_maps[0].vertex_to_node.pop_back(); }},
        {.name = "loop_map_edge",
         .place = difference_place{"loop map 0 edge_to_edge item 0"},
         .change = [](stepped_solve_result& changed) { changed.result.loop_maps[0].edge_to_edge[0].value += 1; }},
        {.name = "loop_map_edge_dropped",
         .place = difference_place{"loop map 0 edge_to_edge count"},
         .change = [](stepped_solve_result& changed) { changed.result.loop_maps[0].edge_to_edge.pop_back(); }},
        {.name = "first_failed_snapshot",
         .place = difference_place{"first failed snapshot"},
         .change = [](stepped_solve_result& changed) { changed.first_failed_snapshot = 0; }},
        {.name = "diagnostic_added",
         .place = difference_place{"diagnostic count"},
         .change = [](stepped_solve_result& changed) { changed.result.diagnostics.push_back(make_causality()); }},
        {.name = "diagnostic_removed",
         .place = difference_place{"diagnostic count"},
         .change = [](stepped_solve_result& changed) { changed.result.diagnostics.clear(); }},
        {.name = "diagnostic_kind",
         .place = difference_place{"diagnostic 0 kind"},
         .change =
             [](stepped_solve_result& changed) {
                 changed.result.diagnostics[0].kind = skeleton_solver::diagnostic_kind::step_failure;
             }},
        {.name = "diagnostic_oracle",
         .place = difference_place{"diagnostic 0 oracle"},
         .change =
             [](stepped_solve_result& changed) {
                 changed.result.diagnostics[0].causality->oracle = skeleton_solver::causality_oracle::offset;
             }},
        {.name = "diagnostic_element_kind",
         .place = difference_place{"diagnostic 0 element kind"},
         .change =
             [](stepped_solve_result& changed) {
                 changed.result.diagnostics[0].causality->element_id = skeleton_solver::edge_id{1};
             }},
        {.name = "diagnostic_element",
         .place = difference_place{"diagnostic 0 element"},
         .change =
             [](stepped_solve_result& changed) {
                 changed.result.diagnostics[0].causality->element_id = skeleton_solver::node_id{2};
             }},
        {.name = "diagnostic_magnitude",
         .place = difference_place{"diagnostic 0 magnitude"},
         .change = [](stepped_solve_result& changed) { changed.result.diagnostics[0].causality->magnitude = 0.25; }},
        {.name = "diagnostic_causality_removed",
         .place = difference_place{"diagnostic 0 causality"},
         .change = [](stepped_solve_result& changed) { changed.result.diagnostics[0].causality = std::nullopt; }},
    };
}

std::vector<changed_refusal_row> make_changed_refusal_rows()
{
    using skeleton_solver::input_refusal;
    return {
        {.name = "kind",
         .places = {difference_place{"refusal kind"}},
         .change = [](input_refusal& changed) { changed.kind = skeleton_solver::refusal_kind::weight_ratio; }},
        {.name = "loop",
         .places = {difference_place{"refusal loop"}},
         .change = [](input_refusal& changed) { changed.loop = skeleton_solver::loop_index{0}; }},
        {.name = "loop_removed",
         .places = {difference_place{"refusal loop"}},
         .change = [](input_refusal& changed) { changed.loop = std::nullopt; }},
        {.name = "index_kind",
         .places = {difference_place{"refusal index kind"}},
         .change = [](input_refusal& changed) { changed.index = skeleton_solver::input_vertex_index{2}; }},
        {.name = "index",
         .places = {difference_place{"refusal index"}},
         .change = [](input_refusal& changed) { changed.index = skeleton_solver::input_edge_index{3}; }},
        {.name = "index_removed",
         .places = {difference_place{"refusal index kind"}, difference_place{"refusal index"}},
         .change = [](input_refusal& changed) { changed.index = std::nullopt; }},
    };
}

void check_changed(changed_row const& row)
{
    skeleton_solver_oracle::case_record const expected = make_expected_with_diagnostic();
    ASSERT_TRUE(std::holds_alternative<skeleton_solver::stepped_solve_result>(expected.outcome));
    // The rows index the triangle's two snapshots, so a record that was not read stops here.
    ASSERT_EQ(std::get<skeleton_solver::stepped_solve_result>(expected.outcome).snapshots.size(), 2U);
    skeleton_solver::stepped_solve_outcome actual = expected.outcome;
    row.change(std::get<skeleton_solver::stepped_solve_result>(actual));
    std::vector<std::string> const differences = skeleton_solver_oracle::find_outcome_differences(actual, expected);
    ASSERT_EQ(differences.size(), 1U);
    EXPECT_TRUE(differences[0].starts_with(row.place.value + ": actual ")) << differences[0];
}

void check_changed_refusal(changed_refusal_row const& row)
{
    skeleton_solver_oracle::case_record const expected = make_refused_record();
    skeleton_solver::stepped_solve_outcome actual = expected.outcome;
    row.change(std::get<skeleton_solver::input_refusal>(actual));
    std::vector<std::string> const differences = skeleton_solver_oracle::find_outcome_differences(actual, expected);
    ASSERT_EQ(differences.size(), row.places.size());
    for (std::size_t at = 0; at < differences.size(); ++at)
    {
        EXPECT_TRUE(differences[at].starts_with(row.places[at].value + ": actual ")) << differences[at];
    }
}

void check_equal_solved()
{
    skeleton_solver_oracle::case_record const expected = make_expected_with_diagnostic();
    EXPECT_TRUE(skeleton_solver_oracle::find_outcome_differences(expected.outcome, expected).empty());
}

void check_equal_refused()
{
    skeleton_solver_oracle::case_record const expected = make_refused_record();
    EXPECT_TRUE(skeleton_solver_oracle::find_outcome_differences(expected.outcome, expected).empty());
}

// A detail is for people and no contract, and a record holds none.
void check_ignored_details()
{
    skeleton_solver_oracle::case_record const expected = make_expected_with_diagnostic();
    skeleton_solver::stepped_solve_outcome actual = expected.outcome;
    std::get<skeleton_solver::stepped_solve_result>(actual).result.diagnostics[0].detail = "worded for a person";
    EXPECT_TRUE(skeleton_solver_oracle::find_outcome_differences(actual, expected).empty());
    skeleton_solver_oracle::case_record const refused = make_refused_record();
    skeleton_solver::stepped_solve_outcome refusal = refused.outcome;
    std::get<skeleton_solver::input_refusal>(refusal).detail = "worded for a person";
    EXPECT_TRUE(skeleton_solver_oracle::find_outcome_differences(refusal, refused).empty());
}

void check_nans()
{
    skeleton_solver_oracle::case_record expected = make_expected_with_diagnostic();
    skeleton_solver::stepped_solve_outcome actual = expected.outcome;
    std::get<skeleton_solver::stepped_solve_result>(expected.outcome).snapshots[0].nodes[0].position.x =
        std::numeric_limits<double>::quiet_NaN();
    std::get<skeleton_solver::stepped_solve_result>(actual).snapshots[0].nodes[0].position.x = make_other_nan();
    EXPECT_TRUE(skeleton_solver_oracle::find_outcome_differences(actual, expected).empty());
    std::get<skeleton_solver::stepped_solve_result>(actual).snapshots[0].nodes[0].position.x = 0;
    ASSERT_EQ(skeleton_solver_oracle::find_outcome_differences(actual, expected).size(), 1U);
}

void check_outcome_kinds()
{
    skeleton_solver_oracle::case_record const solved = make_expected_with_diagnostic();
    skeleton_solver_oracle::case_record const refused = make_refused_record();
    std::vector<std::string> const solved_for_refused =
        skeleton_solver_oracle::find_outcome_differences(solved.outcome, refused);
    ASSERT_EQ(solved_for_refused.size(), 1U);
    EXPECT_EQ(solved_for_refused[0], "outcome: actual solved, expected refused");
    std::vector<std::string> const refused_for_solved =
        skeleton_solver_oracle::find_outcome_differences(refused.outcome, solved);
    ASSERT_EQ(refused_for_solved.size(), 1U);
    EXPECT_EQ(refused_for_solved[0], "outcome: actual refused, expected solved");
}

// A kind is described by the word the oracle's files spell it with, and an id by the name of what it is of.
void check_diagnostic_kinds_spelled()
{
    using skeleton_solver::stepped_solve_result;
    std::vector<std::pair<result_change, difference_line>> const changes{
        {[](stepped_solve_result& changed) {
             changed.result.diagnostics[0].kind = skeleton_solver::diagnostic_kind::step_failure;
         },
         difference_line{"diagnostic 0 kind: actual step_failure, expected causality_violation"}},
        {[](stepped_solve_result& changed) {
             changed.result.diagnostics[0].causality->oracle = skeleton_solver::causality_oracle::offset;
         },
         difference_line{"diagnostic 0 oracle: actual offset, expected clearance"}},
        {[](stepped_solve_result& changed) {
             changed.result.diagnostics[0].causality->element_id = skeleton_solver::edge_id{1};
         },
         difference_line{"diagnostic 0 element kind: actual edge, expected node"}},
    };
    skeleton_solver_oracle::case_record const expected = make_expected_with_diagnostic();
    ASSERT_TRUE(std::holds_alternative<skeleton_solver::stepped_solve_result>(expected.outcome));
    for (auto const& [change, line] : changes)
    {
        skeleton_solver::stepped_solve_outcome actual = expected.outcome;
        change(std::get<skeleton_solver::stepped_solve_result>(actual));
        std::vector<std::string> const differences = skeleton_solver_oracle::find_outcome_differences(actual, expected);
        ASSERT_EQ(differences.size(), 1U);
        EXPECT_EQ(differences[0], line.value);
    }
}

void check_refusal_kinds_spelled()
{
    using skeleton_solver::input_refusal;
    std::vector<std::pair<refusal_change, difference_line>> const changes{
        {[](input_refusal& changed) { changed.kind = skeleton_solver::refusal_kind::weight_ratio; },
         difference_line{"refusal kind: actual weight_ratio, expected weight_count"}},
        {[](input_refusal& changed) { changed.index = skeleton_solver::input_vertex_index{2}; },
         difference_line{"refusal index kind: actual vertex, expected edge"}},
    };
    skeleton_solver_oracle::case_record const expected = make_refused_record();
    for (auto const& [change, line] : changes)
    {
        skeleton_solver::stepped_solve_outcome actual = expected.outcome;
        change(std::get<skeleton_solver::input_refusal>(actual));
        std::vector<std::string> const differences = skeleton_solver_oracle::find_outcome_differences(actual, expected);
        ASSERT_EQ(differences.size(), 1U);
        EXPECT_EQ(differences[0], line.value);
    }
}
}
}
