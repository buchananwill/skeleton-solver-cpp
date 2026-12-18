#pragma once

#include "skeleton_solver/diagnostic.h"
#include "skeleton_solver/floor_lengths.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/input_refusal.h"
#include "skeleton_solver/loop_map.h"
#include "skeleton_solver/normalisation.h"
#include "skeleton_solver/vector2.h"

#include <cstddef>
#include <span>
#include <variant>
#include <vector>

// boundary-stage.ts
namespace skeleton_solver
{
struct solve_options;

namespace detail
{
// It owns everything it holds: no view into the caller's input survives.
struct prepared_boundary
{
    skeleton_solver::normalisation normalisation; // the one transform of every loop
    std::vector<loop> loops;                      // the loop table, 0 the outline
    std::vector<loop_map> loop_maps;              // by caller loop
    std::vector<vector2> vertices;                // unit space, in exterior id order
    std::vector<double> weights;                  // divided by the slowest, in exterior id order
    std::vector<diagnostic> diagnostics;          // per loop, vertices_canonicalised before winding_normalised
    perceptual_floor_length perceptual_floor;     // the resolved floor
};

using boundary_outcome = std::variant<prepared_boundary, input_refusal>;

// Of loops and of vertices (DIFF-05).
inline constexpr std::size_t max_input_vertices = std::size_t{1} << 20;

[[nodiscard]] boundary_outcome prepare_boundary(std::span<vector2 const> outline, solve_options options);
[[nodiscard]] bool is_valid_perceptual_floor(perceptual_floor_length floor);
}
}
