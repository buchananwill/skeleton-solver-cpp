#include "solve_stages_causality_checks.h"

#include "same_bits.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
void compare_violation(skeleton_solver::diagnostic const& actual, expected_violation const& expected,
                       magnitude_comparison comparison);

expected_violation make_edge_violation(skeleton_solver::causality_oracle oracle, skeleton_solver::edge_id id,
                                       double magnitude)
{
    return expected_violation{.oracle = oracle, .element = id, .magnitude = magnitude};
}

expected_violation make_node_violation(skeleton_solver::causality_oracle oracle, skeleton_solver::node_id id,
                                       double magnitude)
{
    return expected_violation{.oracle = oracle, .element = id, .magnitude = magnitude};
}

void expect_violations(std::vector<skeleton_solver::diagnostic> const& actual,
                       std::vector<expected_violation> const& expected, magnitude_comparison comparison)
{
    ASSERT_EQ(actual.size(), expected.size());
    for (std::size_t index = 0; index < expected.size(); ++index)
    {
        SCOPED_TRACE("violation " + std::to_string(index));
        compare_violation(actual[index], expected[index], comparison);
    }
}

void compare_violation(skeleton_solver::diagnostic const& actual, expected_violation const& expected,
                       magnitude_comparison comparison)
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
    switch (comparison)
    {
    case magnitude_comparison::same_bits:
        EXPECT_TRUE(have_same_number("magnitude", "expected", found.magnitude, expected.magnitude));
        break;
    case magnitude_comparison::near_decimal:
        EXPECT_NEAR(found.magnitude, expected.magnitude, 1e-12);
        break;
    }
}
}
