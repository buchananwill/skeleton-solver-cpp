#pragma once

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>

#include <variant>
#include <vector>

// The comparison of the stage rows of skeleton.solve_stages.causality.
namespace skeleton_solver_tests::detail
{
// A magnitude is compared bit for bit, or within a fixed 1e-12 for a decimal that has no binary form.
enum class magnitude_comparison { same_bits, near_decimal };

struct expected_violation
{
    skeleton_solver::causality_oracle oracle{};
    std::variant<skeleton_solver::edge_id, skeleton_solver::node_id> element;
    double magnitude{}; // a NaN stands for any NaN
};

[[nodiscard]] expected_violation make_edge_violation(skeleton_solver::causality_oracle oracle,
                                                     skeleton_solver::edge_id id, double magnitude);
[[nodiscard]] expected_violation make_node_violation(skeleton_solver::causality_oracle oracle,
                                                     skeleton_solver::node_id id, double magnitude);

void expect_violations(std::vector<skeleton_solver::diagnostic> const& actual,
                       std::vector<expected_violation> const& expected, magnitude_comparison comparison);
}
