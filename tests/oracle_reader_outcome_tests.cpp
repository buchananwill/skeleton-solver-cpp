#include "corpus_read.h"
#include "expect_read.h"
#include "suites.h"
#include "test_registry.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/stepped_solve_result.h>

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
#include <variant>
#include <vector>

namespace skeleton_solver_tests
{
namespace detail
{
using result_change = std::function<void(skeleton_solver::stepped_solve_result&)>;
using refusal_change = std::function<void(skeleton_solver::input_refusal&)>;

struct changed_row
{
    std::string name;
    std::string place; // the one line's start
    result_change change;
};

struct refused_row
{
    std::string name;
    std::vector<std::string> places; // each line's start, in order
    refusal_change change;
};

[[nodiscard]] std::optional<skeleton_solver_oracle::case_record> read_triangle();
[[nodiscard]] skeleton_solver_oracle::case_record make_expected_with_diagnostic();
[[nodiscard]] skeleton_solver_oracle::case_record make_refused_record();
[[nodiscard]] skeleton_solver::diagnostic make_causality();
[[nodiscard]] std::vector<changed_row> make_changed_rows();
[[nodiscard]] std::vector<refused_row> make_refused_rows();
[[nodiscard]] double make_other_nan();
void check_changed(changed_row const& row);
void check_refused(refused_row const& row);
void check_equal_solved();
void check_equal_refused();
void check_ignored_details();
void check_nans();
void check_outcome_kinds();
}

void add_oracle_reader_outcome_tests()
{
    for (auto const& row : detail::make_changed_rows())
    {
        add_test("skeleton.oracle_reader.outcome.changed_" + row.name, [row] { detail::check_changed(row); });
    }
    for (auto const& row : detail::make_refused_rows())
    {
        add_test("skeleton.oracle_reader.outcome.refusal_" + row.name, [row] { detail::check_refused(row); });
    }
    add_test("skeleton.oracle_reader.outcome.equal_solved", detail::check_equal_solved);
    add_test("skeleton.oracle_reader.outcome.equal_refused", detail::check_equal_refused);
    add_test("skeleton.oracle_reader.outcome.details_are_ignored", detail::check_ignored_details);
    add_test("skeleton.oracle_reader.outcome.nans_are_equal_by_being_nan", detail::check_nans);
    add_test("skeleton.oracle_reader.outcome.solved_against_refused", detail::check_outcome_kinds);
}

namespace detail
{
std::optional<skeleton_solver_oracle::case_record> read_triangle()
{
    std::optional<std::string> const text = read_oracle_file("cases/single/triangle.case");
    if (!text)
    {
        return std::nullopt;
    }
    return expect_read(skeleton_solver_oracle::read_case(*text));
}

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
    skeleton_solver_oracle::case_record record = read_triangle().value_or(skeleton_solver_oracle::case_record{});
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
         .place = "snapshot 0 node 0 position x",
         .change =
             [](stepped_solve_result& changed) {
                 changed.snapshots[0].nodes[0].position.x =
                     std::nextafter(changed.snapshots[0].nodes[0].position.x, 1.0);
             }},
        {.name = "node_of_a_later_snapshot",
         .place = "snapshot 1 node 3 position y",
         .change =
             [](stepped_solve_result& changed) {
                 changed.snapshots[1].nodes[3].position.y =
                     std::nextafter(changed.snapshots[1].nodes[3].position.y, 9.0);
             }},
        {.name = "signed_zero",
         .place = "snapshot 0 node 0 position x",
         .change = [](stepped_solve_result& changed) { changed.snapshots[0].nodes[0].position.x = -0.0; }},
        {.name = "in_edge_id",
         .place = "snapshot 1 node 3 in_edges item 0",
         .change = [](stepped_solve_result& changed) { changed.snapshots[1].nodes[3].in_edges.value[0].value = 7; }},
        {.name = "edge_target_removed",
         .place = "snapshot 1 edge 3 target",
         .change = [](stepped_solve_result& changed) { changed.snapshots[1].edges[3].target = std::nullopt; }},
        {.name = "edge_target",
         .place = "snapshot 0 edge 0 target",
         .change =
             [](stepped_solve_result& changed) { changed.snapshots[0].edges[0].target = skeleton_solver::node_id{2}; }},
        {.name = "edge_basis",
         .place = "snapshot 0 edge 0 basis y",
         .change = [](stepped_solve_result& changed) { changed.snapshots[0].edges[0].basis.y *= -1; }},
        {.name = "interior_edge_culled",
         .place = "snapshot 0 interior edge 0 culled",
         .change = [](stepped_solve_result& changed) { changed.snapshots[0].interior_edges[0].culled = true; }},
        {.name = "interior_edge_max_offset_removed",
         .place = "snapshot 0 interior edge 0 max_offset",
         .change =
             [](stepped_solve_result& changed) { changed.snapshots[0].interior_edges[0].max_offset = std::nullopt; }},
        {.name = "snapshot_dropped",
         .place = "snapshot count",
         .change = [](stepped_solve_result& changed) { changed.snapshots.pop_back(); }},
        {.name = "result_graph_exterior_weight",
         .place = "result graph exterior_weights item 0",
         .change = [](stepped_solve_result& changed) { changed.result.graph.exterior_weights[0] = 2; }},
        {.name = "result_graph_loop_count",
         .place = "result graph loop 0 count",
         .change = [](stepped_solve_result& changed) { changed.result.graph.loops[0].count += 1; }},
        {.name = "completeness",
         .place = "complete",
         .change = [](stepped_solve_result& changed) { changed.result.complete = false; }},
        {.name = "normalisation_centre",
         .place = "normalisation centre x",
         .change = [](stepped_solve_result& changed) { changed.result.normalisation.centre.x += 1; }},
        {.name = "loop_map_reversed",
         .place = "loop map 0 reversed",
         .change = [](stepped_solve_result& changed) { changed.result.loop_maps[0].reversed = true; }},
        {.name = "loop_map_vertex_removed",
         .place = "loop map 0 vertex_to_node item 0",
         .change = [](stepped_solve_result& changed) { changed.result.loop_maps[0].vertex_to_node[0] = std::nullopt; }},
        {.name = "first_failed_snapshot",
         .place = "first failed snapshot",
         .change = [](stepped_solve_result& changed) { changed.first_failed_snapshot = 0; }},
        {.name = "diagnostic_added",
         .place = "diagnostic count",
         .change = [](stepped_solve_result& changed) { changed.result.diagnostics.push_back(make_causality()); }},
        {.name = "diagnostic_removed",
         .place = "diagnostic count",
         .change = [](stepped_solve_result& changed) { changed.result.diagnostics.clear(); }},
        {.name = "diagnostic_kind",
         .place = "diagnostic 0 kind",
         .change =
             [](stepped_solve_result& changed) {
                 changed.result.diagnostics[0].kind = skeleton_solver::diagnostic_kind::step_failure;
             }},
        {.name = "diagnostic_oracle",
         .place = "diagnostic 0 oracle",
         .change =
             [](stepped_solve_result& changed) {
                 changed.result.diagnostics[0].causality->oracle = skeleton_solver::causality_oracle::offset;
             }},
        {.name = "diagnostic_element_kind",
         .place = "diagnostic 0 element kind",
         .change =
             [](stepped_solve_result& changed) {
                 changed.result.diagnostics[0].causality->element_id = skeleton_solver::edge_id{1};
             }},
        {.name = "diagnostic_element",
         .place = "diagnostic 0 element",
         .change =
             [](stepped_solve_result& changed) {
                 changed.result.diagnostics[0].causality->element_id = skeleton_solver::node_id{2};
             }},
        {.name = "diagnostic_magnitude",
         .place = "diagnostic 0 magnitude",
         .change = [](stepped_solve_result& changed) { changed.result.diagnostics[0].causality->magnitude = 0.25; }},
        {.name = "diagnostic_causality_removed",
         .place = "diagnostic 0 causality",
         .change = [](stepped_solve_result& changed) { changed.result.diagnostics[0].causality = std::nullopt; }},
    };
}

std::vector<refused_row> make_refused_rows()
{
    using skeleton_solver::input_refusal;
    return {
        {.name = "kind",
         .places = {"refusal kind"},
         .change = [](input_refusal& changed) { changed.kind = skeleton_solver::refusal_kind::weight_ratio; }},
        {.name = "loop",
         .places = {"refusal loop"},
         .change = [](input_refusal& changed) { changed.loop = skeleton_solver::loop_index{0}; }},
        {.name = "loop_removed",
         .places = {"refusal loop"},
         .change = [](input_refusal& changed) { changed.loop = std::nullopt; }},
        {.name = "index_kind",
         .places = {"refusal index kind"},
         .change = [](input_refusal& changed) { changed.index = skeleton_solver::input_vertex_index{2}; }},
        {.name = "index",
         .places = {"refusal index"},
         .change = [](input_refusal& changed) { changed.index = skeleton_solver::input_edge_index{3}; }},
        {.name = "index_removed",
         .places = {"refusal index kind", "refusal index"},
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
    EXPECT_TRUE(differences[0].starts_with(row.place + ": actual ")) << differences[0];
}

void check_refused(refused_row const& row)
{
    skeleton_solver_oracle::case_record const expected = make_refused_record();
    skeleton_solver::stepped_solve_outcome actual = expected.outcome;
    row.change(std::get<skeleton_solver::input_refusal>(actual));
    std::vector<std::string> const differences = skeleton_solver_oracle::find_outcome_differences(actual, expected);
    ASSERT_EQ(differences.size(), row.places.size());
    for (std::size_t at = 0; at < differences.size(); ++at)
    {
        EXPECT_TRUE(differences[at].starts_with(row.places[at] + ": actual ")) << differences[at];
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
}
}
