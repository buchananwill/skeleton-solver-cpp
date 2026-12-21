#include "solve_stages_rate_rows.h"

#include "solve_stages_causality_checks.h"
#include "solve_stages_causality_row.h"
#include "solve_stages_causality_scenes.h"
#include "solve_stages_checks.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <cmath>
#include <cstddef>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::causality_oracle;
using skeleton_solver::clockwise_parent_id;
using skeleton_solver::edge_id;
using skeleton_solver::exterior_id;
using skeleton_solver::graph;
using skeleton_solver::vector2;
using skeleton_solver::widdershins_parent_id;

[[nodiscard]] graph make_scene_with_wall_basis(graph scene, exterior_id wall, vector2 basis);

// Rate (38): a negative rate against the clockwise parent, unless the parents are antiparallel at the resolution.
// The resolution at the floor 1e-6 is about 1.8e-5, so a sine of 1e-6 or 1e-5 lies under it and one of 1e-3 over it.
std::vector<causality_row> make_rate_rows()
{
    constexpr clockwise_parent_id first_wall{edge_id{0}};
    constexpr widdershins_parent_id next_wall{edge_id{1}};
    graph const antiparallel = make_rate_scene(first_wall, widdershins_parent_id{edge_id{2}}, point(-1e-9, 1));
    // At floor 1e-6 the resolution is sqrt(2 * sqrt(2) * 2^-53 / 1e-6), and all three adjacent bases round to unit
    // length.
    constexpr double sine_at_the_bar = 0.000017720566913526075;
    constexpr double cosine_at_the_bar = 0.9999999998429907;
    double const sine_over_the_bar = std::nextafter(sine_at_the_bar, 1.0);
    double const sine_under_the_bar = std::nextafter(sine_at_the_bar, 0.0);
    return {
        {.name = "rate_negative_violates",
         .scene = make_rate_scene(first_wall, next_wall, point(-1, 0)),
         .expected = {make_edge_violation(causality_oracle::rate, edge_id{4}, 1)}},
        {.name = "rate_negative_between_antiparallel_parents_is_clean", .scene = antiparallel, .expected = {}},
        {.name = "rate_negative_between_equal_parents_violates",
         .scene = make_rate_scene(first_wall, widdershins_parent_id{edge_id{0}}, point(-1, 0)),
         .expected = {make_edge_violation(causality_oracle::rate, edge_id{4}, 1)}},
        {.name = "rate_negative_within_the_resolution_is_clean",
         .scene = make_scene_with_wall_basis(antiparallel, exterior_id{2}, point(-1e-6, -1)),
         .expected = {}},
        {.name = "rate_negative_at_a_sine_of_1e_5_is_clean",
         .scene = make_scene_with_wall_basis(antiparallel, exterior_id{2}, point(-1e-5, -1)),
         .expected = {}},
        {.name = "rate_negative_beyond_the_resolution_violates",
         .scene = make_scene_with_wall_basis(antiparallel, exterior_id{2}, point(-1e-3, -1)),
         .expected = {make_edge_violation(causality_oracle::rate, edge_id{4}, 1e-9)}},
        {.name = "rate_positive_is_clean",
         .scene = make_rate_scene(first_wall, widdershins_parent_id{edge_id{3}}, point(1, 0)),
         .expected = {}},
        {.name = "rate_zero_is_clean",
         .scene = make_rate_scene(first_wall, widdershins_parent_id{edge_id{3}}, point(0, 1)),
         .expected = {}},
        {.name = "rate_basis_not_a_number_is_clean_nan",
         .scene = make_rate_scene(first_wall, next_wall, point(not_a_number, 1)),
         .expected = {}},
        {.name = "rate_clockwise_parent_past_the_table_is_skipped",
         .scene = make_rate_scene(clockwise_parent_id{edge_id{99}}, next_wall, point(-1, 0)),
         .expected = {}},
        {.name = "rate_widdershins_parent_past_the_table_is_skipped",
         .scene = make_rate_scene(first_wall, widdershins_parent_id{edge_id{99}}, point(-1, 0)),
         .expected = {}},
        {.name = "rate_negative_zero_is_clean_signed_zero",
         .scene = make_rate_scene(first_wall, next_wall, point(-0.0, 1)),
         .expected = {}},
        {.name = "rate_antiparallel_sine_one_ulp_over_the_bar_violates",
         .scene =
             make_scene_with_wall_basis(antiparallel, exterior_id{2}, point(-sine_over_the_bar, -cosine_at_the_bar)),
         .expected = {make_edge_violation(causality_oracle::rate, edge_id{4}, 1e-9)}},
        {.name = "rate_antiparallel_sine_at_the_bar_violates",
         .scene = make_scene_with_wall_basis(antiparallel, exterior_id{2}, point(-sine_at_the_bar, -cosine_at_the_bar)),
         .expected = {make_edge_violation(causality_oracle::rate, edge_id{4}, 1e-9)}},
        {.name = "rate_antiparallel_sine_one_ulp_under_the_bar_is_clean",
         .scene =
             make_scene_with_wall_basis(antiparallel, exterior_id{2}, point(-sine_under_the_bar, -cosine_at_the_bar)),
         .expected = {}},
    };
}

graph make_scene_with_wall_basis(graph scene, exterior_id wall, vector2 basis)
{
    scene.edges[static_cast<std::size_t>(wall.value)].basis = basis;
    return scene;
}
}
