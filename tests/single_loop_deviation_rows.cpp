#include "case_solve.h"
#include "default_floor.h"
#include "finding_lines.h"
#include "single_loop_rows.h"
#include "solve_case_list.h"
#include "solve_invariants.h"
#include "test_registry.h"

#include <skeleton_solver/graph.h>
#include <skeleton_solver/stepped_solve_result.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/outcome_comparison.h>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::stepped_solve_result;

// Upstream's recorded graph beside the solve's, whose every other bit is held to it.
struct solved_beside_record
{
    stepped_solve_result solve;
    skeleton_solver_oracle::case_record record;
};

void check_regular_27(listed_case const& listed);
void check_positive_zero_basis(listed_case const& listed);
void check_absent_offsets(listed_case const& listed);
[[nodiscard]] std::optional<solved_beside_record> solve_beside_record(listed_case const& listed);

void add_named_deviation_rows(std::vector<listed_case> const& listed)
{
    std::optional<listed_case> const regular = find_listed_case(listed, "sort_regular_27");
    if (regular)
    {
        add_test("skeleton.single_loop.diff_67.regular_27", [checked = *regular] { check_regular_27(checked); });
    }
    std::optional<listed_case> const dumbbell = find_listed_case(listed, "single_asymmetric_dumbbell");
    std::optional<listed_case> const house = find_listed_case(listed, "single_pentagon_house");
    if (dumbbell && house)
    {
        add_test("skeleton.single_loop.diff_70", [basis = *dumbbell, offsets = *house] {
            check_positive_zero_basis(basis);
            check_absent_offsets(offsets);
        });
    }
}

// Upstream's order differs here (DIFF-67), so the record's bits are no expectation.
void check_regular_27(listed_case const& listed)
{
    std::optional<skeleton_solver_oracle::case_record> const record = read_listed_case(listed);
    if (!record)
    {
        return;
    }
    skeleton_solver::stepped_solve_outcome const outcome = solve_case(record->input);
    ASSERT_TRUE(std::holds_alternative<stepped_solve_result>(outcome));
    skeleton_solver::solve_result const& result = std::get<stepped_solve_result>(outcome).result;
    std::vector<std::string> const unsound =
        find_unsoundness(result, record->input.perceptual_floor.value_or(default_floor));
    EXPECT_TRUE(result.complete);
    EXPECT_TRUE(unsound.empty()) << join_findings(unsound);
    std::vector<std::string> const differences = skeleton_solver_oracle::find_outcome_differences(
        solve_case(record->input), skeleton_solver_oracle::case_record{.input = record->input, .outcome = outcome});
    EXPECT_TRUE(differences.empty()) << join_findings(differences);
}

void check_positive_zero_basis(listed_case const& listed)
{
    std::optional<solved_beside_record> const solved = solve_beside_record(listed);
    if (!solved)
    {
        return;
    }
    skeleton_solver::graph const& actual_graph = solved->solve.result.graph;
    skeleton_solver::graph const& recorded_graph = std::get<stepped_solve_result>(solved->record.outcome).result.graph;
    for (std::size_t const edge : std::array<std::size_t, 2>{24, 25})
    {
        ASSERT_LT(edge, actual_graph.edges.size());
        ASSERT_LT(edge, recorded_graph.edges.size());
        double const recorded = recorded_graph.edges[edge].basis.y;
        double const actual = actual_graph.edges[edge].basis.y;
        EXPECT_TRUE(recorded == 0 && std::signbit(recorded)) << "upstream's basis of edge " << edge;
        EXPECT_TRUE(actual == 0 && !std::signbit(actual)) << "the basis of edge " << edge;
    }
}

// Bisectors 7 and 8 of the pentagon house are interior edges 2 and 3 past its five walls.
void check_absent_offsets(listed_case const& listed)
{
    std::optional<solved_beside_record> const solved = solve_beside_record(listed);
    if (!solved)
    {
        return;
    }
    skeleton_solver::graph const& actual_graph = solved->solve.result.graph;
    skeleton_solver::graph const& recorded_graph = std::get<stepped_solve_result>(solved->record.outcome).result.graph;
    for (std::size_t const interior : std::array<std::size_t, 2>{2, 3})
    {
        ASSERT_LT(interior, actual_graph.interior_edges.size());
        ASSERT_LT(interior, recorded_graph.interior_edges.size());
        std::optional<skeleton_solver::offset_time> const recorded = recorded_graph.interior_edges[interior].max_offset;
        EXPECT_TRUE(recorded && std::isinf(recorded->value) && recorded->value > 0) << "interior " << interior;
        EXPECT_FALSE(actual_graph.interior_edges[interior].max_offset.has_value()) << "interior " << interior;
    }
}

std::optional<solved_beside_record> solve_beside_record(listed_case const& listed)
{
    std::optional<skeleton_solver_oracle::case_record> const record = read_listed_case(listed);
    if (!record)
    {
        return std::nullopt;
    }
    skeleton_solver::stepped_solve_outcome const outcome = solve_case(record->input);
    bool const are_both_solved = std::holds_alternative<stepped_solve_result>(outcome)
                                 && std::holds_alternative<stepped_solve_result>(record->outcome);
    if (!are_both_solved)
    {
        ADD_FAILURE() << "a refusal where a solve was expected";
        return std::nullopt;
    }
    std::vector<std::string> const differences = skeleton_solver_oracle::find_outcome_differences(outcome, *record);
    EXPECT_TRUE(differences.empty()) << join_findings(differences);
    return solved_beside_record{.solve = std::get<stepped_solve_result>(outcome), .record = *record};
}
}
