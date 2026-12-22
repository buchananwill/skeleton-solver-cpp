#pragma once

#include "picture_reading.h"

#include <optional>
#include <span>
#include <string>

namespace skeleton_solver
{
struct edge;
struct graph;
}

namespace skeleton_solver_oracle
{
struct case_input;
}

namespace skeleton_solver_tests::detail
{
// Headless demo decision 21's table of classes, as the render rows count it, keyed by each class's spelling.
[[nodiscard]] class_counts count_input_edges(skeleton_solver_oracle::case_input const& input);
// Adds the class of each interior edge drawn: `stub` is that of a live edge without a target, and `before` holds the
// edges of the step before, from step 1.
void add_interior_edges(class_counts& counts, skeleton_solver::graph const& graph, std::string const& stub,
                        std::optional<std::span<skeleton_solver::edge const>> before);
}
