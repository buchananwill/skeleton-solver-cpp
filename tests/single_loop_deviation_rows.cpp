#include "default_floor.h"
#include "finding_lines.h"
#include "repeated_solve.h"
#include "single_loop_rows.h"
#include "solve_case_list.h"
#include "solve_invariants.h"
#include "solved_listed_case.h"
#include "test_registry.h"

#include <skeleton_solver/graph.h>
#include <skeleton_solver/stepped_solve_result.h>

#include <gtest/gtest.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/outcome_comparison.h>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::stepped_solve_result;

void check_regular_27(listed_case const& listed);
void check_positive_zero_basis(listed_case const& listed);
void check_absent_offsets(listed_case const& listed);
// Upstream's recorded graph beside the solve's, whose every other bit is held to it.
[[nodiscard]] std::optional<solved_case> solve_beside_record(listed_case const& listed);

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
    std::optional<solved_case> const solved = solve_listed_case(listed);
    if (!solved)
    {
        return;
    }
    expect_no_findings(
        find_unsoundness(solved->solve.result, solved->record.input.perceptual_floor.value_or(default_floor)),
        "soundness");
    expect_identical_second_solve(solved->record.input, solved->solve);
}

void check_positive_zero_basis(listed_case const& listed)
{
    std::optional<solved_case> const solved = solve_beside_record(listed);
    if (!solved)
    {
        return;
    }
    skeleton_solver::graph const& actual_graph = solved->solve.result.graph;
    skeleton_solver::graph const& recorded_graph = std::get<stepped_solve_result>(solved->record.outcome).result.graph;
    // Upstream records the basis of edges 24 and 25 with a y of -0.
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
    std::optional<solved_case> const solved = solve_beside_record(listed);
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

std::optional<solved_case> solve_beside_record(listed_case const& listed)
{
    std::optional<solved_case> solved = solve_listed_case(listed);
    if (!solved)
    {
        return std::nullopt;
    }
    if (!std::holds_alternative<stepped_solve_result>(solved->record.outcome))
    {
        ADD_FAILURE() << "upstream records a refusal where a solve was expected";
        return std::nullopt;
    }
    expect_no_findings(skeleton_solver_oracle::find_outcome_differences(solved->solve, solved->record),
                       "against the record");
    return solved;
}
}
