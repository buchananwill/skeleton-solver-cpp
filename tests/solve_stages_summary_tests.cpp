#include "boundary_checks.h"
#include "diagnostic_construction.h"
#include "solve_stages_checks.h"
#include "solve_stages_rows.h"
#include "solve_summary.h"
#include "step_failure.h"
#include "test_registry.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>

#include <gtest/gtest.h>

#include <array>
#include <utility>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::diagnostic;
using skeleton_solver::diagnostic_kind;
using skeleton_solver::graph;
using skeleton_solver::detail::boundary_reports;
using skeleton_solver::detail::causality_reports;
using skeleton_solver::detail::holed_reports;
using skeleton_solver::detail::make_diagnostic;
using skeleton_solver::detail::solve_reports;
using skeleton_solver::detail::solver_reports;
using skeleton_solver::detail::step_failure_kind;

void check_gathered_order();
void check_resolved_graph_has_no_unresolved_report();
void check_completeness();
void check_findings_follow_every_report();
void check_gathered_kinds(solve_reports reports, graph const& solved, std::vector<diagnostic_kind> const& expected);
void check_complete_reads_the_findings();
void check_complete_beside_an_unculled_self_loop();
[[nodiscard]] graph make_graph_with_one_bisector();
[[nodiscard]] graph make_resolved_graph();
[[nodiscard]] holed_reports make_holed_findings();
[[nodiscard]] solve_reports make_reports_with_findings(std::vector<step_failure_kind> failures,
                                                       std::vector<diagnostic> solver);
[[nodiscard]] solve_reports make_informing_reports(std::vector<step_failure_kind> failures, holed_reports holed);

void add_summary_rows()
{
    add_test("skeleton.solve_stages.pipeline.diagnostics_are_gathered_in_order", check_gathered_order);
    add_test("skeleton.solve_stages.pipeline.no_unresolved_report_when_resolved",
             check_resolved_graph_has_no_unresolved_report);
    add_test("skeleton.solve_stages.pipeline.completeness", check_completeness);
    add_test("skeleton.solve_stages.holed_guard.findings_follow_every_report", check_findings_follow_every_report);
    add_test("skeleton.solve_stages.holed_guard.nothing_pushed_beside_a_step_failure", [] {
        check_gathered_kinds(make_reports_with_findings({step_failure_kind::no_pair_event}, {}), make_resolved_graph(),
                             {diagnostic_kind::step_failure});
    });
    add_test("skeleton.solve_stages.holed_guard.nothing_pushed_beside_a_ring_refusal", [] {
        check_gathered_kinds(
            make_reports_with_findings({}, {make_diagnostic(diagnostic_kind::multi_ring_step_refused, {})}),
            make_resolved_graph(), {diagnostic_kind::multi_ring_step_refused});
    });
    add_test("skeleton.solve_stages.holed_guard.nothing_pushed_beside_simultaneous_rings", [] {
        check_gathered_kinds(
            make_reports_with_findings({}, {make_diagnostic(diagnostic_kind::simultaneous_across_rings, {})}),
            make_resolved_graph(), {diagnostic_kind::simultaneous_across_rings});
    });
    add_test("skeleton.solve_stages.holed_guard.push_follows_unresolved_edges", [] {
        check_gathered_kinds(make_reports_with_findings({}, {}), make_graph_with_one_bisector(),
                             {diagnostic_kind::unresolved_edges});
    });
    add_test("skeleton.solve_stages.holed_guard.nothing_pushed_with_no_interior_edge",
             [] { check_gathered_kinds(make_reports_with_findings({}, {}), graph{}, {}); });
    add_test("skeleton.solve_stages.holed_guard.complete_reads_the_findings", check_complete_reads_the_findings);
    add_test("skeleton.solve_stages.holed_guard.complete_beside_an_unculled_self_loop",
             check_complete_beside_an_unculled_self_loop);
}

// The square with one bisector from node 0, which has no target.
graph make_graph_with_one_bisector()
{
    return make_square_state_with_bisectors(1).graph;
}

// The square with that bisector given a target, so that nothing is unresolved.
graph make_resolved_graph()
{
    graph solved = make_graph_with_one_bisector();
    connect_hand_edge(solved, skeleton_solver::edge_id{4}, skeleton_solver::node_id{2});
    return solved;
}

// One finding that blocks nothing and one that blocks.
holed_reports make_holed_findings()
{
    return holed_reports{{make_diagnostic(diagnostic_kind::holed_unculled_self_loop, {}),
                          make_diagnostic(diagnostic_kind::holed_topology_violation, {})}};
}

solve_reports make_reports_with_findings(std::vector<step_failure_kind> failures, std::vector<diagnostic> solver)
{
    return solve_reports{
        .boundary = {},
        .failures = std::move(failures),
        .solver = solver_reports{std::move(solver)},
        .causality = {},
        .holed = make_holed_findings(),
    };
}

// One report from each stage that has only informing ones to give, beside the given failures and findings.
solve_reports make_informing_reports(std::vector<step_failure_kind> failures, holed_reports holed)
{
    return solve_reports{
        .boundary = boundary_reports{{make_diagnostic(diagnostic_kind::winding_normalised, {})}},
        .failures = std::move(failures),
        .solver = solver_reports{{make_diagnostic(diagnostic_kind::coaxial_completion, {})}},
        .causality = causality_reports{{make_diagnostic(diagnostic_kind::causality_violation, {})}},
        .holed = std::move(holed),
    };
}

void check_gathered_order()
{
    std::vector<diagnostic> const gathered = skeleton_solver::detail::gather_diagnostics(
        make_informing_reports({step_failure_kind::no_pair_event, step_failure_kind::step_limit_reached}, {}),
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
    EXPECT_TRUE(list_kinds(skeleton_solver::detail::gather_diagnostics({}, make_resolved_graph())).empty());
}

void check_completeness()
{
    graph const solved = make_graph_with_one_bisector();
    std::array<diagnostic, 1> const informing{make_diagnostic(diagnostic_kind::causality_violation, {})};
    std::array<diagnostic, 2> const blocking{make_diagnostic(diagnostic_kind::causality_violation, {}),
                                             make_diagnostic(diagnostic_kind::step_failure, {})};
    EXPECT_TRUE(skeleton_solver::detail::is_complete({}, solved));
    EXPECT_TRUE(skeleton_solver::detail::is_complete(informing, solved));
    EXPECT_FALSE(skeleton_solver::detail::is_complete(blocking, solved));
    EXPECT_FALSE(skeleton_solver::detail::is_complete({}, graph{}));
}

// Only informing reports precede the findings, so they are pushed, after all of them.
void check_findings_follow_every_report()
{
    check_gathered_kinds(make_informing_reports({}, make_holed_findings()), make_resolved_graph(),
                         {diagnostic_kind::winding_normalised, diagnostic_kind::coaxial_completion,
                          diagnostic_kind::causality_violation, diagnostic_kind::holed_unculled_self_loop,
                          diagnostic_kind::holed_topology_violation});
}

void check_gathered_kinds(solve_reports reports, graph const& solved, std::vector<diagnostic_kind> const& expected)
{
    EXPECT_EQ(list_kinds(skeleton_solver::detail::gather_diagnostics(std::move(reports), solved)), expected);
}

// solve_prepared's own order, `complete` read after the push, is
// holed_driver.scan_2072_is_blocked_by_the_guard_alone's.
void check_complete_reads_the_findings()
{
    graph const solved = make_resolved_graph();
    holed_reports const findings = make_holed_findings();
    EXPECT_TRUE(skeleton_solver::detail::is_complete({}, solved));
    EXPECT_FALSE(skeleton_solver::detail::is_complete(findings.value, solved));
}

void check_complete_beside_an_unculled_self_loop()
{
    std::array<diagnostic, 1> const self_loop{make_diagnostic(diagnostic_kind::holed_unculled_self_loop, {})};
    EXPECT_TRUE(skeleton_solver::detail::is_complete(self_loop, make_resolved_graph()));
}
}
