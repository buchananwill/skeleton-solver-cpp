#include "boundary_checks.h"
#include "default_floor.h"
#include "solve_invariants.h"
#include "solve_stages_checks.h"
#include "solve_stages_rows.h"
#include "test_registry.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/hole.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/solve_skeleton.h>
#include <skeleton_solver/solve_skeleton_stepped.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/outcome_comparison.h>
#include <span>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::diagnostic_kind;
using skeleton_solver::graph;
using skeleton_solver::solve_result;
using skeleton_solver::stepped_solve_outcome;
using skeleton_solver::stepped_solve_result;
using skeleton_solver::vector2;

// The centre is where two bisectors cross, so it carries their rounding.
inline constexpr double crossing_rounding = 1e-12;

void check_stepped_result_is_the_solve();
void check_second_solve_is_identical();
void check_refusal_is_returned();
void check_solved_l();
void check_snapshots_are_in_caller_space();
void check_holed_input();
void check_boundary_diagnostics_come_first();
[[nodiscard]] std::optional<stepped_solve_result> solve_stepped_outline(std::vector<vector2> const& outline,
                                                                        std::span<skeleton_solver::hole const> holes);
[[nodiscard]] std::optional<stepped_solve_result> solve_holed_square(std::vector<vector2> const& inner);
void expect_sound(solve_result const& result);
void expect_identical(stepped_solve_outcome const& actual, stepped_solve_outcome const& expected);

void add_pipeline_rows()
{
    add_test("skeleton.solve_stages.pipeline.stepped_result_is_the_solve", check_stepped_result_is_the_solve);
    add_test("skeleton.solve_stages.pipeline.second_solve_is_identical", check_second_solve_is_identical);
    add_test("skeleton.solve_stages.pipeline.refusal_is_returned_with_no_snapshot", check_refusal_is_returned);
    add_test("skeleton.solve_stages.pipeline.l_is_complete", check_solved_l);
    add_test("skeleton.solve_stages.pipeline.snapshots_are_in_caller_space", check_snapshots_are_in_caller_space);
    add_test("skeleton.solve_stages.pipeline.holed_input_is_refused_at_its_first_step", check_holed_input);
    add_test("skeleton.solve_stages.pipeline.boundary_diagnostics_come_first", check_boundary_diagnostics_come_first);
}

std::optional<stepped_solve_result> solve_stepped_outline(std::vector<vector2> const& outline,
                                                          std::span<skeleton_solver::hole const> holes)
{
    stepped_solve_outcome outcome = skeleton_solver::solve_skeleton_stepped(outline, make_holed_options(holes));
    if (!std::holds_alternative<stepped_solve_result>(outcome))
    {
        fail_wrong_alternative("a refusal where a solve was expected");
        return std::nullopt;
    }
    return std::get<stepped_solve_result>(std::move(outcome));
}

std::optional<stepped_solve_result> solve_holed_square(std::vector<vector2> const& inner)
{
    std::array<skeleton_solver::hole, 1> const holes{{{.vertices = inner, .weights = {}}}};
    return solve_stepped_outline(make_holed_square_outline(), holes);
}

void expect_sound(solve_result const& result)
{
    EXPECT_EQ(find_unsoundness(result, default_floor), std::vector<std::string>{});
}

void expect_identical(stepped_solve_outcome const& actual, stepped_solve_outcome const& expected)
{
    EXPECT_EQ(skeleton_solver_oracle::find_outcome_differences(
                  actual, skeleton_solver_oracle::case_record{.input = {}, .outcome = expected}),
              std::vector<std::string>{});
}

void check_stepped_result_is_the_solve()
{
    std::optional<stepped_solve_result> const stepped = solve_stepped_outline(make_l_outline(), {});
    skeleton_solver::solve_outcome const plain = skeleton_solver::solve_skeleton(make_l_outline());
    bool const is_unsolved = !stepped || !std::holds_alternative<solve_result>(plain);
    if (is_unsolved)
    {
        fail_wrong_alternative("a refusal where a solve was expected");
        return;
    }
    expect_sound(stepped->result);
    expect_sound(std::get<solve_result>(plain));
    expect_identical(stepped_solve_result{.snapshots = stepped->snapshots,
                                          .result = std::get<solve_result>(plain),
                                          .first_failed_snapshot = stepped->first_failed_snapshot},
                     *stepped);
}

void check_second_solve_is_identical()
{
    std::optional<stepped_solve_result> const first = solve_stepped_outline(make_l_outline(), {});
    std::optional<stepped_solve_result> const second = solve_stepped_outline(make_l_outline(), {});
    bool const is_unsolved = !first || !second;
    if (is_unsolved)
    {
        return;
    }
    expect_sound(first->result);
    expect_sound(second->result);
    expect_identical(*second, *first);
}

void check_refusal_is_returned()
{
    std::vector<vector2> const two_points{point(0, 0), point(1, 1)};
    skeleton_solver::input_refusal const expected =
        make_expected_refusal(skeleton_solver::refusal_kind::too_few_vertices, skeleton_solver::loop_index{0});
    expect_refused_as(skeleton_solver::solve_skeleton(two_points), expected);
    expect_refused_as(skeleton_solver::solve_skeleton_stepped(two_points), expected);
}

void check_solved_l()
{
    std::optional<stepped_solve_result> const solved = solve_stepped_outline(make_l_outline(), {});
    if (!solved)
    {
        return;
    }
    expect_sound(solved->result);
    EXPECT_TRUE(solved->result.complete);
    EXPECT_EQ(list_kinds(solved->result.diagnostics), std::vector<diagnostic_kind>{});
    EXPECT_EQ(solved->first_failed_snapshot, std::nullopt);
    ASSERT_GE(solved->snapshots.size(), 2U);
    graph const& initial = solved->snapshots.front();
    EXPECT_EQ(initial.interior_edges.size(), 6U);
    for (skeleton_solver::interior_edge const& first : initial.interior_edges)
    {
        EXPECT_EQ(target_of(initial, static_cast<std::size_t>(first.edge_id.value)), -1);
    }
    expect_same_graph(solved->snapshots.back(), solved->result.graph);
}

// The square solves to one node at its centre; in unit space its corners would be at a half.
void check_snapshots_are_in_caller_space()
{
    std::vector<vector2> const outline = make_square_outline();
    std::optional<stepped_solve_result> const solved = solve_stepped_outline(outline, {});
    if (!solved)
    {
        return;
    }
    expect_sound(solved->result);
    for (graph const& snapshot : solved->snapshots)
    {
        ASSERT_GE(snapshot.nodes.size(), outline.size());
        for (std::size_t at = 0; at < outline.size(); ++at)
        {
            expect_same_vector(snapshot.nodes[at].position, outline[at], "an exterior node");
        }
    }
    bool const has_centre = std::ranges::any_of(solved->result.graph.nodes, [](skeleton_solver::node const& each) {
        bool const is_central_x = std::abs(each.position.x - 1) < crossing_rounding;
        bool const is_central_y = std::abs(each.position.y - 1) < crossing_rounding;
        return is_central_x && is_central_y;
    });
    EXPECT_TRUE(has_centre);
}

void check_holed_input()
{
    std::optional<stepped_solve_result> const solved = solve_holed_square(make_square_hole());
    if (!solved)
    {
        return;
    }
    EXPECT_EQ(list_kinds(solved->result.diagnostics),
              (std::vector<diagnostic_kind>{diagnostic_kind::step_failure, diagnostic_kind::multi_ring_step_refused,
                                            diagnostic_kind::unresolved_edges}));
    EXPECT_FALSE(solved->result.complete);
    EXPECT_EQ(solved->first_failed_snapshot, std::optional<std::size_t>{1U});
    ASSERT_EQ(solved->snapshots.size(), 2U);
    EXPECT_EQ(solved->snapshots.front().interior_edges.size(), 8U);
    expect_same_graph(solved->snapshots.back(), solved->result.graph);
}

// The hole is wound as the outline is, so the boundary stage turns it and says so.
void check_boundary_diagnostics_come_first()
{
    std::vector<vector2> inner = make_square_hole();
    std::ranges::reverse(inner);
    std::optional<stepped_solve_result> const solved = solve_holed_square(inner);
    if (!solved)
    {
        return;
    }
    EXPECT_EQ(
        list_kinds(solved->result.diagnostics),
        (std::vector<diagnostic_kind>{diagnostic_kind::winding_normalised, diagnostic_kind::step_failure,
                                      diagnostic_kind::multi_ring_step_refused, diagnostic_kind::unresolved_edges}));
}
}
