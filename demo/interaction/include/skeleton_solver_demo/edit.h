#pragma once

#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/strong_value.h>
#include <skeleton_solver/vector2.h>
#include <skeleton_solver/winding_policy.h>

#include <optional>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/solve_input.h>
#include <variant>

namespace skeleton_solver_demo
{
using hole_half_side = skeleton_solver::strong_value<struct hole_half_side_tag, double>;
using edge_weight = skeleton_solver::strong_value<struct edge_weight_tag, double>;

struct move_vertex
{
    loop_vertex vertex;
    skeleton_solver::vector2 position;
};

struct insert_vertex
{
    loop_edge edge;
    skeleton_solver::vector2 position;
};

struct delete_vertex
{
    loop_vertex vertex;
};

struct add_hole
{
    hole_half_side half_side;
    skeleton_solver::vector2 centre;
};

struct delete_hole
{
    skeleton_solver::loop_index loop;
};

struct reverse_loop
{
    skeleton_solver::loop_index loop;
};

struct set_weight
{
    loop_edge edge;
    edge_weight weight;
};

struct clear_weights
{
    skeleton_solver::loop_index loop;
};

struct set_perceptual_floor
{
    std::optional<skeleton_solver::perceptual_floor_length> value;
};

struct set_noise_floor
{
    std::optional<skeleton_solver::noise_floor_length> value;
};

struct set_winding
{
    skeleton_solver::winding_policy value{};
};

using edit = std::variant<move_vertex, insert_vertex, delete_vertex, add_hole, delete_hole, reverse_loop, set_weight,
                          clear_weights, set_perceptual_floor, set_noise_floor, set_winding>;

// Nothing where the edit names what the input does not hold or cannot take.
[[nodiscard]] std::optional<solve_input> apply_edit(solve_input const& input, edit change);
}
