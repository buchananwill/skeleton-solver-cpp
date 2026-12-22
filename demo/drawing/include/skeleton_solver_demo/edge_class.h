#pragma once

#include <optional>
#include <span>

namespace skeleton_solver
{
struct edge;
struct interior_edge;
}

namespace skeleton_solver_demo
{
enum class element_class;

enum class shown_moment { step, result };

// The largest component of a basis that gives the stub of an edge without a target its direction.
inline constexpr double farthest_basis = 2.0;

// The edges of the step before, from step 1.
using previous_edges = std::optional<std::span<skeleton_solver::edge const>>;

// Nothing for a culled edge without a target; an id that names no edge of the step before is newly targeted.
[[nodiscard]] std::optional<element_class> classify_interior_edge(skeleton_solver::edge shown,
                                                                  skeleton_solver::interior_edge record,
                                                                  previous_edges before, shown_moment moment);
}
