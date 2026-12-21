#include "interactive_demo_edit_rows.h"

#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/winding_policy.h>

#include <optional>
#include <skeleton_solver_demo/edit.h>
#include <skeleton_solver_demo/solve_input.h>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::input_edge_index;
using skeleton_solver::loop_index;
using skeleton_solver_demo::clear_weights;
using skeleton_solver_demo::edge_weight;
using skeleton_solver_demo::input_loop;
using skeleton_solver_demo::set_weight;

std::vector<edit_row> make_weight_rows()
{
    input_loop const hole{.vertices = {corner_a, corner_b, corner_c}, .weights = {}};
    return {
        {.name = "set_a_weight",
         .start = make_square_input({1, 2, 3, 4}),
         .change = set_weight{.edge = {.loop = loop_index{0}, .edge = input_edge_index{1}}, .weight = edge_weight{9}},
         .expected = make_square_input({1, 9, 3, 4})},
        {.name = "the_first_weight_writes_ones_for_the_other_edges",
         .start = make_square_input({}),
         .change = set_weight{.edge = {.loop = loop_index{0}, .edge = input_edge_index{2}}, .weight = edge_weight{7}},
         .expected = make_square_input({1, 1, 7, 1})},
        {.name = "set_a_weight_in_a_hole_only_writes_that_hole",
         .start = make_loops_input({make_weighted_square_loop({}), hole}),
         .change = set_weight{.edge = {.loop = loop_index{1}, .edge = input_edge_index{0}}, .weight = edge_weight{5}},
         .expected =
             make_loops_input({make_weighted_square_loop({}), {.vertices = hole.vertices, .weights = {5, 1, 1}}})},
        {.name = "set_a_weight_on_an_array_of_the_wrong_length",
         .start = make_square_input({1, 2}),
         .change = set_weight{.edge = {.loop = loop_index{0}, .edge = input_edge_index{0}}, .weight = edge_weight{9}},
         .expected = std::nullopt},
        {.name = "set_a_weight_on_an_edge_beyond_the_last",
         .start = make_square_input({1, 2, 3, 4}),
         .change = set_weight{.edge = {.loop = loop_index{0}, .edge = input_edge_index{4}}, .weight = edge_weight{9}},
         .expected = std::nullopt},
        {.name = "set_a_weight_on_a_negative_edge",
         .start = make_square_input({}),
         .change = set_weight{.edge = {.loop = loop_index{0}, .edge = input_edge_index{-1}}, .weight = edge_weight{9}},
         .expected = std::nullopt},
        {.name = "set_a_weight_in_a_loop_that_is_not_held",
         .start = make_square_input({}),
         .change = set_weight{.edge = {.loop = loop_index{1}, .edge = input_edge_index{0}}, .weight = edge_weight{9}},
         .expected = std::nullopt},
        {.name = "clear_the_weights",
         .start = make_square_input({1, 2, 3, 4}),
         .change = clear_weights{.loop = loop_index{0}},
         .expected = make_square_input({})},
        {.name = "clear_the_weights_of_the_wrong_length",
         .start = make_square_input({1, 2}),
         .change = clear_weights{.loop = loop_index{0}},
         .expected = make_square_input({})},
        {.name = "clear_an_unweighted_loop_stays_unweighted",
         .start = make_square_input({}),
         .change = clear_weights{.loop = loop_index{0}},
         .expected = make_square_input({})},
        {.name = "clear_the_weights_of_a_loop_that_is_not_held",
         .start = make_square_input({1, 2, 3, 4}),
         .change = clear_weights{.loop = loop_index{1}},
         .expected = std::nullopt},
    };
}

std::vector<edit_row> make_option_rows()
{
    using skeleton_solver::noise_floor_length;
    using skeleton_solver::perceptual_floor_length;
    using skeleton_solver::winding_policy;
    return {
        {.name = "set_the_perceptual_floor",
         .start = make_square_input({}),
         .change = skeleton_solver_demo::set_perceptual_floor{.value = perceptual_floor_length{0.5}},
         .expected = make_square_with_options(perceptual_floor_length{0.5}, std::nullopt, winding_policy::normalise)},
        {.name = "clear_the_perceptual_floor",
         .start =
             make_square_with_options(perceptual_floor_length{0.5}, noise_floor_length{0.25}, winding_policy::as_given),
         .change = skeleton_solver_demo::set_perceptual_floor{.value = std::nullopt},
         .expected = make_square_with_options(std::nullopt, noise_floor_length{0.25}, winding_policy::as_given)},
        {.name = "set_the_noise_floor",
         .start = make_square_input({}),
         .change = skeleton_solver_demo::set_noise_floor{.value = noise_floor_length{0.25}},
         .expected = make_square_with_options(std::nullopt, noise_floor_length{0.25}, winding_policy::normalise)},
        {.name = "clear_the_noise_floor",
         .start =
             make_square_with_options(perceptual_floor_length{0.5}, noise_floor_length{0.25}, winding_policy::as_given),
         .change = skeleton_solver_demo::set_noise_floor{.value = std::nullopt},
         .expected = make_square_with_options(perceptual_floor_length{0.5}, std::nullopt, winding_policy::as_given)},
        {.name = "set_the_winding",
         .start = make_square_input({}),
         .change = skeleton_solver_demo::set_winding{.value = winding_policy::as_given},
         .expected = make_square_with_options(std::nullopt, std::nullopt, winding_policy::as_given)},
    };
}
}
