#include "public_doubles.h"
#include "solve_invariants.h"
#include "solve_stages_causality_row.h"
#include "solve_stages_checks.h"
#include "solve_stages_rows.h"
#include "solve_summary.h"
#include "step_failure.h"
#include "test_registry.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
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
#include <iterator>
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
using skeleton_solver::diagnostic;
using skeleton_solver::diagnostic_kind;
using skeleton_solver::graph;
using skeleton_solver::offset_time;
using skeleton_solver::solve_result;
using skeleton_solver::stepped_solve_outcome;
using skeleton_solver::stepped_solve_result;
using skeleton_solver::vector2;
using skeleton_solver::detail::step_failure_kind;

inline constexpr double unset_number = 123.0;
// The centre is where two bisectors cross, so it carries their rounding.
inline constexpr double crossing_rounding = 1e-12;

void check_stepped_result_is_the_solve();
void check_second_solve_is_identical();
void check_refusal_is_returned();
void check_solved_l();
void check_snapshots_are_in_caller_space();
void check_holed_input();
void check_boundary_diagnostics_come_first();
void check_gathered_order();
void check_resolved_graph_has_no_unresolved_report();
void check_completeness();
void check_settled_graph();
void check_settled_magnitudes();
[[nodiscard]] double read_bound(skeleton_solver::interior_edge const& bounded);
[[nodiscard]] double read_magnitude(diagnostic const& report);
[[nodiscard]] skeleton_solver::causality_detail make_direction_violation(skeleton_solver::edge_id element,
                                                                         double magnitude);
[[nodiscard]] std::optional<stepped_solve_result> solve_stepped_outline(std::vector<vector2> const& outline,
                                                                        std::span<skeleton_solver::hole const> holes);
[[nodiscard]] std::vector<diagnostic_kind> list_kinds(std::span<diagnostic const> reports);
[[nodiscard]] diagnostic make_report(diagnostic_kind kind);
[[nodiscard]] graph make_graph_with_one_bisector();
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
    add_test("skeleton.solve_stages.pipeline.diagnostics_are_gathered_in_order", check_gathered_order);
    add_test("skeleton.solve_stages.pipeline.no_unresolved_report_when_resolved",
             check_resolved_graph_has_no_unresolved_report);
    add_test("skeleton.solve_stages.pipeline.completeness", check_completeness);
    add_test("skeleton.solve_stages.pipeline.public_doubles_of_a_graph", check_settled_graph);
    add_test("skeleton.solve_stages.pipeline.public_doubles_of_magnitudes", check_settled_magnitudes);
}

std::optional<stepped_solve_result> solve_stepped_outline(std::vector<vector2> const& outline,
                                                          std::span<skeleton_solver::hole const> holes)
{
    stepped_solve_outcome outcome = skeleton_solver::solve_skeleton_stepped(
        outline, {.weights = {}, .holes = holes, .perceptual_floor = {}, .noise_floor = {}});
    if (!std::holds_alternative<stepped_solve_result>(outcome))
    {
        fail_wrong_alternative("a refusal where a solve was expected");
        return std::nullopt;
    }
    return std::get<stepped_solve_result>(std::move(outcome));
}

void expect_identical(stepped_solve_outcome const& actual, stepped_solve_outcome const& expected)
{
    skeleton_solver_oracle::case_record const record{.input = {}, .outcome = expected};
    EXPECT_EQ(skeleton_solver_oracle::find_outcome_differences(actual, record), std::vector<std::string>{});
}

void check_stepped_result_is_the_solve()
{
    std::optional<stepped_solve_result> const stepped = solve_stepped_outline(make_l_outline(), {});
    skeleton_solver::solve_outcome const plain = skeleton_solver::solve_skeleton(make_l_outline());
    if (!stepped || !std::holds_alternative<solve_result>(plain))
    {
        fail_wrong_alternative("a refusal where a solve was expected");
        return;
    }
    expect_identical(stepped_solve_result{.snapshots = stepped->snapshots,
                                          .result = std::get<solve_result>(plain),
                                          .first_failed_snapshot = stepped->first_failed_snapshot},
                     *stepped);
}

void check_second_solve_is_identical()
{
    expect_identical(skeleton_solver::solve_skeleton_stepped(make_l_outline()),
                     skeleton_solver::solve_skeleton_stepped(make_l_outline()));
}

void check_refusal_is_returned()
{
    std::vector<vector2> const two_points{point(0, 0), point(1, 1)};
    skeleton_solver::solve_outcome const plain = skeleton_solver::solve_skeleton(two_points);
    stepped_solve_outcome const stepped = skeleton_solver::solve_skeleton_stepped(two_points);
    ASSERT_TRUE(std::holds_alternative<skeleton_solver::input_refusal>(plain));
    ASSERT_TRUE(std::holds_alternative<skeleton_solver::input_refusal>(stepped));
    EXPECT_EQ(std::get<skeleton_solver::input_refusal>(plain).kind, skeleton_solver::refusal_kind::too_few_vertices);
    EXPECT_EQ(std::get<skeleton_solver::input_refusal>(stepped).kind, skeleton_solver::refusal_kind::too_few_vertices);
}

void check_solved_l()
{
    std::optional<stepped_solve_result> const solved = solve_stepped_outline(make_l_outline(), {});
    if (!solved)
    {
        return;
    }
    EXPECT_EQ(find_unsoundness(solved->result, default_floor), std::vector<std::string>{});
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
    EXPECT_EQ(find_unsoundness(solved->result, default_floor), std::vector<std::string>{});
    for (graph const& snapshot : solved->snapshots)
    {
        ASSERT_GE(snapshot.nodes.size(), outline.size());
        for (std::size_t at = 0; at < outline.size(); ++at)
        {
            expect_same_vector(snapshot.nodes[at].position, outline[at], "an exterior node");
        }
    }
    bool const has_centre = std::ranges::any_of(solved->result.graph.nodes, [](skeleton_solver::node const& each) {
        return std::abs(each.position.x - 1) < crossing_rounding && std::abs(each.position.y - 1) < crossing_rounding;
    });
    EXPECT_TRUE(has_centre);
}

void check_holed_input()
{
    std::vector<vector2> const outline{point(0, 0), point(0, 6), point(6, 6), point(6, 0)};
    std::vector<vector2> const inner{point(2, 2), point(4, 2), point(4, 4), point(2, 4)};
    std::array<skeleton_solver::hole, 1> const holes{{{.vertices = inner, .weights = {}}}};
    std::optional<stepped_solve_result> const solved = solve_stepped_outline(outline, holes);
    if (!solved)
    {
        return;
    }
    EXPECT_EQ(list_kinds(solved->result.diagnostics),
              (std::vector<diagnostic_kind>{diagnostic_kind::step_failure, diagnostic_kind::multi_ring_step_refused,
                                            diagnostic_kind::unresolved_edges}));
    EXPECT_FALSE(solved->result.complete);
    EXPECT_EQ(solved->first_failed_snapshot, std::optional<std::size_t>{1});
    ASSERT_EQ(solved->snapshots.size(), 2U);
    EXPECT_EQ(solved->snapshots.front().interior_edges.size(), 8U);
    expect_same_graph(solved->snapshots.back(), solved->result.graph);
}

// The hole is wound as the outline is, so the boundary stage turns it and says so.
void check_boundary_diagnostics_come_first()
{
    std::vector<vector2> const outline{point(0, 0), point(0, 6), point(6, 6), point(6, 0)};
    std::vector<vector2> const inner{point(2, 2), point(2, 4), point(4, 4), point(4, 2)};
    std::array<skeleton_solver::hole, 1> const holes{{{.vertices = inner, .weights = {}}}};
    std::optional<stepped_solve_result> const solved = solve_stepped_outline(outline, holes);
    if (!solved)
    {
        return;
    }
    EXPECT_EQ(
        list_kinds(solved->result.diagnostics),
        (std::vector<diagnostic_kind>{diagnostic_kind::winding_normalised, diagnostic_kind::step_failure,
                                      diagnostic_kind::multi_ring_step_refused, diagnostic_kind::unresolved_edges}));
}

diagnostic make_report(diagnostic_kind kind)
{
    return diagnostic{.kind = kind, .detail = {}, .causality = std::nullopt};
}

std::vector<diagnostic_kind> list_kinds(std::span<diagnostic const> reports)
{
    std::vector<diagnostic_kind> kinds;
    std::ranges::transform(reports, std::back_inserter(kinds), &diagnostic::kind);
    return kinds;
}

// The square with one bisector from node 0, which has no target.
graph make_graph_with_one_bisector()
{
    return make_square_state_with_bisectors(1).graph;
}

void check_gathered_order()
{
    std::vector<diagnostic> const gathered = skeleton_solver::detail::gather_diagnostics(
        {.boundary = skeleton_solver::detail::boundary_reports{{make_report(diagnostic_kind::winding_normalised)}},
         .failures = {step_failure_kind::no_pair_event, step_failure_kind::step_limit_reached},
         .own = skeleton_solver::detail::own_reports{{make_report(diagnostic_kind::coaxial_completion)}},
         .causality = skeleton_solver::detail::causality_reports{{make_report(diagnostic_kind::causality_violation)}}},
        make_graph_with_one_bisector());
    ASSERT_EQ(list_kinds(gathered),
              (std::vector<diagnostic_kind>{diagnostic_kind::winding_normalised, diagnostic_kind::step_failure,
                                            diagnostic_kind::step_failure, diagnostic_kind::coaxial_completion,
                                            diagnostic_kind::causality_violation, diagnostic_kind::unresolved_edges}));
    EXPECT_EQ(gathered[1].detail, skeleton_solver::detail::describe_step_failure(step_failure_kind::no_pair_event));
    EXPECT_EQ(gathered[2].detail,
              skeleton_solver::detail::describe_step_failure(step_failure_kind::step_limit_reached));
}

void check_resolved_graph_has_no_unresolved_report()
{
    graph solved = make_graph_with_one_bisector();
    connect_hand_edge(solved, skeleton_solver::edge_id{4}, skeleton_solver::node_id{2});
    EXPECT_EQ(list_kinds(skeleton_solver::detail::gather_diagnostics({}, solved)), std::vector<diagnostic_kind>{});
}

void check_completeness()
{
    graph const solved = make_graph_with_one_bisector();
    std::array<diagnostic, 1> const informing{make_report(diagnostic_kind::causality_violation)};
    std::array<diagnostic, 2> const blocking{make_report(diagnostic_kind::causality_violation),
                                             make_report(diagnostic_kind::step_failure)};
    EXPECT_TRUE(skeleton_solver::detail::is_complete({}, solved));
    EXPECT_TRUE(skeleton_solver::detail::is_complete(informing, solved));
    EXPECT_FALSE(skeleton_solver::detail::is_complete(blocking, solved));
    EXPECT_FALSE(skeleton_solver::detail::is_complete({}, graph{}));
}

void check_settled_graph()
{
    graph solved = make_square_state_with_bisectors(4).graph;
    solved.nodes[0].position = point(-0.0, -0.0);
    solved.edges[4].basis = point(-0.0, -0.0);
    solved.interior_edges[0].max_offset = offset_time{-0.0};
    solved.interior_edges[1].max_offset = offset_time{positive_infinity};
    solved.interior_edges[2].max_offset = offset_time{not_a_number};
    solved.interior_edges[3].max_offset = offset_time{-1.5};
    skeleton_solver::detail::settle_public_doubles(solved);
    expect_same_vector(solved.nodes[0].position, point(0.0, 0.0), "a position");
    expect_same_vector(solved.edges[4].basis, point(0.0, 0.0), "a basis");
    expect_bits(read_bound(solved.interior_edges[0]), 0.0, "a bound of -0");
    EXPECT_FALSE(solved.interior_edges[1].max_offset.has_value());
    EXPECT_TRUE(std::isnan(read_bound(solved.interior_edges[2])));
    expect_bits(read_bound(solved.interior_edges[3]), -1.5, "a negative bound");
}

// The bound, or a number that no row expects where there is none.
double read_bound(skeleton_solver::interior_edge const& bounded)
{
    return bounded.max_offset.value_or(offset_time{unset_number}).value;
}

double read_magnitude(diagnostic const& report)
{
    return report.causality.value_or(make_direction_violation(skeleton_solver::edge_id{0}, unset_number)).magnitude;
}

skeleton_solver::causality_detail make_direction_violation(skeleton_solver::edge_id element, double magnitude)
{
    return skeleton_solver::causality_detail{
        .oracle = skeleton_solver::causality_oracle::direction, .element_id = element, .magnitude = magnitude};
}

void check_settled_magnitudes()
{
    std::array<diagnostic, 3> reports{make_report(diagnostic_kind::causality_violation),
                                      make_report(diagnostic_kind::causality_violation),
                                      make_report(diagnostic_kind::step_failure)};
    reports[0].causality = make_direction_violation(skeleton_solver::edge_id{4}, -0.0);
    reports[1].causality = make_direction_violation(skeleton_solver::edge_id{5}, 0.25);
    skeleton_solver::detail::settle_public_doubles(std::span<diagnostic>{reports});
    expect_bits(read_magnitude(reports[0]), 0.0, "a magnitude of -0");
    expect_bits(read_magnitude(reports[1]), 0.25, "a positive magnitude");
    EXPECT_FALSE(reports[2].causality.has_value());
}
}
