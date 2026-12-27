#include "boundary.h"
#include "diagnostic_queries.h"
#include "edge_queries.h"
#include "layer.h"
#include "solve_stages_builders.h"
#include "solve_stages_checks.h"
#include "solve_stages_driver_states.h"
#include "solve_stages_link_states.h"
#include "solve_stages_merge_states.h"
#include "solve_stages_rows.h"
#include "solve_stages_scan_2072.h"
#include "solver_state.h"
#include "step_driver.h"
#include "step_failure.h"
#include "step_input.h"
#include "test_registry.h"
#include "wavefront_links.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <array>
#include <string>
#include <variant>
#include <vector>

// dispatch_step's branch of several rings (node 8 4, 5): a ring under three is refused with nothing changed, and every
// other step of several rings goes to the layer; and scan 2072, where the holed guard alone blocks (proof 14).
namespace skeleton_solver_tests::detail
{
using skeleton_solver::diagnostic_kind;
using skeleton_solver::edge_id;
using skeleton_solver::exterior_id;
using skeleton_solver::node_id;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_failure_kind;
using skeleton_solver::detail::step_input;
using skeleton_solver::detail::step_output;

// The split node is a ray's meeting with a wall's offset line, so it carries the rounding of a few operations.
inline constexpr double split_node_rounding = 1e-12;

// The holed boundary's linked state, with the hole's bisectors 12 to 15 relinked as `relinked` says, and the step's
// members in the order given.
struct short_ring_row
{
    std::string name;
    std::vector<ring_numbers> relinked;
    member_numbers members;
};

[[nodiscard]] std::vector<short_ring_row> make_short_ring_rows();
void check_short_ring_is_refused(short_ring_row const& row);
void check_two_rings_reach_the_layer();
void check_three_rings_with_one_of_three_reach_the_layer();
void check_layer_takes_the_rings_the_driver_read();
void check_scan_2072_is_blocked_by_the_guard_alone();
// The square (0, 0) to (10, 10) with a diamond hole round (3, 5), whose left corner's bisector 15 strikes wall 0 first.
[[nodiscard]] skeleton_solver::detail::prepared_boundary make_diamond_hole_boundary();
[[nodiscard]] step_output advance_one_step(solver_state& state, member_numbers const& members);

void add_holed_driver_rows()
{
    for (short_ring_row const& row : make_short_ring_rows())
    {
        add_test("skeleton.solve_stages.holed_driver." + row.name, [row] { check_short_ring_is_refused(row); });
    }
    add_test("skeleton.solve_stages.holed_driver.two_rings_reach_the_layer", check_two_rings_reach_the_layer);
    add_test("skeleton.solve_stages.holed_driver.three_rings_with_one_of_three_reach_the_layer",
             check_three_rings_with_one_of_three_reach_the_layer);
    add_test("skeleton.solve_stages.holed_driver.layer_takes_the_rings_the_driver_read",
             check_layer_takes_the_rings_the_driver_read);
    add_test("skeleton.solve_stages.holed_driver.scan_2072_is_blocked_by_the_guard_alone",
             check_scan_2072_is_blocked_by_the_guard_alone);
}

std::vector<short_ring_row> make_short_ring_rows()
{
    std::vector<ring_numbers> const two_rings_of_two{ring_numbers{{12, 13}}, ring_numbers{{14, 15}}};
    return {
        {.name = "ring_of_two_beside_one_of_four_is_refused",
         .relinked = two_rings_of_two,
         .members = member_numbers{{8, 9, 10, 11, 12, 13}}},
        {.name = "ring_of_two_among_three_rings_is_refused",
         .relinked = two_rings_of_two,
         .members = member_numbers{{8, 9, 10, 11, 12, 13, 14, 15}}},
        {.name = "ring_of_two_read_first_is_refused",
         .relinked = two_rings_of_two,
         .members = member_numbers{{12, 13, 8, 9, 10, 11}}},
        // The rings are 8 to 11, 12 alone, and 13 to 15, a ring of three that alone would go to the layer.
        {.name = "ring_of_one_beside_a_ring_of_three_is_refused",
         .relinked = {ring_numbers{{12}}, ring_numbers{{13, 14, 15}}},
         .members = member_numbers{{8, 9, 10, 11, 12, 13, 14, 15}}},
    };
}

// Refused before anything changes: no memo, no node, no link, and the one refusal's diagnostic (node 8 7's first row).
void check_short_ring_is_refused(short_ring_row const& row)
{
    solver_state state = make_linked_holed_state();
    for (ring_numbers const& ring : row.relinked)
    {
        link_ring(state, ring.value);
    }
    solver_state const before = state;

    step_output const output = advance_one_step(state, row.members);

    EXPECT_EQ(output.failures, (std::vector<step_failure_kind>{step_failure_kind::several_rings}));
    EXPECT_TRUE(output.child_steps.empty());
    EXPECT_TRUE(state.step_members.empty());
    expect_same_graph_and_acceptance(state, before);
    EXPECT_TRUE(state.memo.events.empty());
    for (int number = 8; number < 16; ++number)
    {
        EXPECT_EQ(number_links(state, edge_id{number}), number_links(before, edge_id{number})) << "links of " << number;
    }
    ASSERT_EQ(state.diagnostics.size(), 1U);
    EXPECT_EQ(state.diagnostics[0].kind, diagnostic_kind::multi_ring_step_refused);
    EXPECT_EQ(state.diagnostics[0].detail,
              skeleton_solver::detail::describe_step_failure(step_failure_kind::several_rings));
}

// The layer's split across rings of layer.split_across_rings_joins_them, reached through the driver: the outer ring of
// four and the diamond's of four join at the split node on wall 0.
void check_two_rings_reach_the_layer()
{
    solver_state state = make_initialised_state(make_diamond_hole_boundary());

    step_output const output = advance_one_step(state, member_numbers{{8, 9, 10, 11, 12, 13, 14, 15}});

    EXPECT_TRUE(output.failures.empty());
    EXPECT_EQ(list_step_inputs(output.child_steps),
              (std::vector<std::vector<int>>{{8, 9, 10, 11, 12, 13, 14, 16, 17}}));
    EXPECT_TRUE(state.step_members.empty());
    EXPECT_TRUE(state.diagnostics.empty());
    ASSERT_EQ(state.graph.nodes.size(), 9U);
    ASSERT_EQ(state.graph.edges.size(), 18U);
    expect_vector_near(skeleton_solver::detail::get_node(state.graph, node_id{8}).position,
                       point(0.8284271247461901, 5), split_node_rounding, "the split node");
}

// An outline (0, 0) to (12, 12) round a square hole and a triangular one: rings 11 to 14, 15 to 18 and 19 to 21, the
// last of exactly three. One vertex event planted at the offset 0.5, before every event of the geometry at 1 or later,
// gathers a bisector of each ring, so the layer refuses it unpaired once its event set is final, the memo alone
// changed.
void check_three_rings_with_one_of_three_reach_the_layer()
{
    solver_state state = make_initialised_state(
        make_boundary({point(0, 0), point(0, 12), point(12, 12), point(12, 0), point(2, 2), point(4, 2), point(4, 4),
                       point(2, 4), point(8, 2), point(10, 2), point(9, 4)},
                      {skeleton_solver::loop{.start = exterior_id{0}, .count = 4},
                       skeleton_solver::loop{.start = exterior_id{4}, .count = 4},
                       skeleton_solver::loop{.start = exterior_id{8}, .count = 3}}));
    plant_merge(state, {.distance{0.5}, .position = point(1, 1), .instigator{11}, .target{15}});
    plant_merge(state, {.distance{0.5}, .position = point(1, 1), .instigator{11}, .target{19}});
    solver_state const before = state;

    step_output const output = advance_one_step(state, member_numbers{{11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21}});

    EXPECT_EQ(output.failures, (std::vector<step_failure_kind>{step_failure_kind::merge_across_rings_unpaired}));
    EXPECT_TRUE(output.child_steps.empty());
    expect_same_graph_and_acceptance(state, before);
    ASSERT_EQ(state.diagnostics.size(), 1U);
    EXPECT_EQ(state.diagnostics[0].kind, diagnostic_kind::simultaneous_across_rings);
}

// The hole's bisectors listed first, so that its ring is the first read: the step through the driver is exactly the
// layer handed the rings as one reading of the links gives them (node 8 5).
void check_layer_takes_the_rings_the_driver_read()
{
    member_numbers const members{{12, 13, 14, 15, 8, 9, 10, 11}};
    solver_state driven = make_initialised_state(make_diamond_hole_boundary());
    solver_state handed = driven;

    step_output const output = advance_one_step(driven, members);
    step_input const input = make_step_input(members.value);
    handed.step_members = input.members;
    skeleton_solver::detail::step_result<std::vector<step_input>> const layered = skeleton_solver::detail::handle_layer(
        handed, input, skeleton_solver::detail::find_rings(handed, input.members));
    handed.step_members.clear();

    EXPECT_TRUE(output.failures.empty());
    EXPECT_EQ(list_step_inputs(output.child_steps), list_step_inputs(expect_values(layered)));
    expect_same_graph_and_acceptance(driven, handed);
}

// The guard's finding on scan 2072 is there only if solve_prepared calls the guard, and `complete` is false only if it
// is read after the push (ISSUE-holed-guard-order-unshown).
void check_scan_2072_is_blocked_by_the_guard_alone()
{
    skeleton_solver::stepped_solve_outcome const outcome = solve_scan_2072();
    if (!std::holds_alternative<skeleton_solver::stepped_solve_result>(outcome))
    {
        fail_wrong_alternative("a refusal where a solve was expected");
        return;
    }
    skeleton_solver::solve_result const& result = std::get<skeleton_solver::stepped_solve_result>(outcome).result;

    EXPECT_FALSE(result.complete);
    std::array<diagnostic_kind, 4> const other_blocking{
        diagnostic_kind::step_failure, diagnostic_kind::unresolved_edges, diagnostic_kind::simultaneous_across_rings,
        diagnostic_kind::multi_ring_step_refused};
    for (diagnostic_kind const kind : other_blocking)
    {
        EXPECT_FALSE(has_diagnostic(result.diagnostics, kind)) << "kind " << static_cast<int>(kind);
    }
    EXPECT_TRUE(has_diagnostic(result.diagnostics, diagnostic_kind::holed_time_order_violation));
    ASSERT_GT(result.graph.edges.size(), 29U);
    EXPECT_EQ(target_of(result.graph, 27U), 19);
    EXPECT_EQ(target_of(result.graph, 29U), 19);
}

skeleton_solver::detail::prepared_boundary make_diamond_hole_boundary()
{
    return make_holed_quad_boundary(
        {point(0, 0), point(0, 10), point(10, 10), point(10, 0), point(3, 4), point(4, 5), point(3, 6), point(2, 5)});
}

step_output advance_one_step(solver_state& state, member_numbers const& members)
{
    std::vector<step_input> const inputs{make_step_input(members.value)};
    return skeleton_solver::detail::advance_steps(state, inputs);
}
}
