#include "causality_states.h"

#include "same_bits.h"
#include "solver_state.h"
#include "stage_states.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
void compare_violation(skeleton_solver::diagnostic const& actual, expected_violation const& expected, double tolerance);

arc_parents parents(int clockwise_wall, int widdershins_wall)
{
    return arc_parents{.clockwise = skeleton_solver::clockwise_parent_id{skeleton_solver::edge_id{clockwise_wall}},
                       .widdershins =
                           skeleton_solver::widdershins_parent_id{skeleton_solver::edge_id{widdershins_wall}}};
}

skeleton_solver::edge_id add_hand_arc(skeleton_solver::detail::solver_state& state, skeleton_solver::node_id source,
                                      arc_parents between, skeleton_solver::vector2 basis)
{
    return add_hand_bisector(state, hand_bisector{.source = source,
                                                  .clockwise_parent = between.clockwise,
                                                  .widdershins_parent = between.widdershins,
                                                  .basis = basis});
}

void connect_hand_edge(skeleton_solver::graph& solved, skeleton_solver::edge_id id, skeleton_solver::node_id target)
{
    auto const index = static_cast<std::size_t>(id.value);
    solved.edges[index].target = target;
    auto const source = static_cast<std::size_t>(solved.edges[index].source.value);
    solved.nodes[source].out_edges.value.push_back(id);
    solved.nodes[static_cast<std::size_t>(target.value)].in_edges.value.push_back(id);
}

void expect_violations(std::vector<skeleton_solver::diagnostic> const& actual,
                       std::vector<expected_violation> const& expected, double tolerance)
{
    ASSERT_EQ(actual.size(), expected.size());
    for (std::size_t index = 0; index < expected.size(); ++index)
    {
        SCOPED_TRACE("violation " + std::to_string(index));
        compare_violation(actual[index], expected[index], tolerance);
    }
}

void compare_violation(skeleton_solver::diagnostic const& actual, expected_violation const& expected, double tolerance)
{
    EXPECT_EQ(actual.kind, skeleton_solver::diagnostic_kind::causality_violation);
    EXPECT_FALSE(actual.detail.empty());
    if (!actual.causality)
    {
        ADD_FAILURE() << "the diagnostic carries no causality detail";
        return;
    }
    skeleton_solver::causality_detail const& found = *actual.causality;
    EXPECT_EQ(found.oracle, expected.oracle);
    EXPECT_TRUE(found.element_id == expected.element) << "the element differs, or is of the other kind";
    if (tolerance == 0)
    {
        EXPECT_TRUE(have_same_number("magnitude", "expected", found.magnitude, expected.magnitude));
    }
    else
    {
        EXPECT_NEAR(found.magnitude, expected.magnitude, tolerance);
    }
}
}
