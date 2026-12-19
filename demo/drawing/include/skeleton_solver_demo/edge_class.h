#pragma once

#include <skeleton_solver/graph.h>

#include <optional>
#include <skeleton_solver_demo/element_class.h>
#include <span>

namespace skeleton_solver_demo
{
enum class shown_moment { step, result };

// The edges of the step before, from step 1.
using previous_edges = std::optional<std::span<skeleton_solver::edge const>>;

// Nothing for a culled edge without a target.
[[nodiscard]] std::optional<element_class> classify_interior_edge(skeleton_solver::edge shown,
                                                                  skeleton_solver::interior_edge record,
                                                                  previous_edges before, shown_moment moment);
}
