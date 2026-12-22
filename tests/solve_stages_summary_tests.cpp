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
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::diagnostic;
using skeleton_solver::diagnostic_kind;
using skeleton_solver::graph;
using skeleton_solver::detail::make_diagnostic;
using skeleton_solver::detail::step_failure_kind;

void check_gathered_order();
void check_resolved_graph_has_no_unresolved_report();
void check_completeness();
[[nodiscard]] graph make_graph_with_one_bisector();

void add_summary_rows()
{
    add_test("skeleton.solve_stages.pipeline.diagnostics_are_gathered_in_order", check_gathered_order);
    add_test("skeleton.solve_stages.pipeline.no_unresolved_report_when_resolved",
             check_resolved_graph_has_no_unresolved_report);
    add_test("skeleton.solve_stages.pipeline.completeness", check_completeness);
}

// The square with one bisector from node 0, which has no target.
graph make_graph_with_one_bisector()
{
    return make_square_state_with_bisectors(1).graph;
}

void check_gathered_order()
{
    std::vector<diagnostic> const gathered = skeleton_solver::detail::gather_diagnostics(
        {.boundary =
             skeleton_solver::detail::boundary_reports{{make_diagnostic(diagnostic_kind::winding_normalised, {})}},
         .failures = {step_failure_kind::no_pair_event, step_failure_kind::step_limit_reached},
         .solver = skeleton_solver::detail::solver_reports{{make_diagnostic(diagnostic_kind::coaxial_completion, {})}},
         .causality =
             skeleton_solver::detail::causality_reports{{make_diagnostic(diagnostic_kind::causality_violation, {})}}},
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
    std::array<diagnostic, 1> const informing{make_diagnostic(diagnostic_kind::causality_violation, {})};
    std::array<diagnostic, 2> const blocking{make_diagnostic(diagnostic_kind::causality_violation, {}),
                                             make_diagnostic(diagnostic_kind::step_failure, {})};
    EXPECT_TRUE(skeleton_solver::detail::is_complete({}, solved));
    EXPECT_TRUE(skeleton_solver::detail::is_complete(informing, solved));
    EXPECT_FALSE(skeleton_solver::detail::is_complete(blocking, solved));
    EXPECT_FALSE(skeleton_solver::detail::is_complete({}, graph{}));
}
}
