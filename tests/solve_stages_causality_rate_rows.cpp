#include "solve_stages_causality_rate_rows.h"

#include "solve_stages_causality_checks.h"
#include "solve_stages_causality_row.h"
#include "solve_stages_causality_scenes.h"
#include "solve_stages_checks.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <cmath>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::causality_oracle;
using skeleton_solver::clockwise_parent_id;
using skeleton_solver::edge_id;
using skeleton_solver::graph;
using skeleton_solver::vector2;
using skeleton_solver::widdershins_parent_id;

inline constexpr clockwise_parent_id first_wall{edge_id{0}};
inline constexpr widdershins_parent_id next_wall{edge_id{1}};
inline constexpr widdershins_parent_id opposite_wall{edge_id{2}};
inline constexpr widdershins_parent_id previous_wall{edge_id{3}};
// The rate of a bisector whose basis is (-backwards_rate, 1) against wall 0's (0, 1) is -backwards_rate.
inline constexpr double backwards_rate = 1e-9;

// Edge 4 runs backwards at backwards_rate between wall 0 and the opposite wall.
[[nodiscard]] graph make_antiparallel_scene();
// The antiparallel scene with the opposite wall's basis replaced.
[[nodiscard]] graph make_tilted_wall_scene(vector2 basis);

// Rate (38): a negative rate against the clockwise parent, unless the parents are antiparallel at the resolution.
std::vector<causality_row> make_rate_rows()
{
    // At the floor 1e-6 the resolution is sqrt(2 * sqrt(2) * 2^-53 / 1e-6), and each (-sine, -cosine) below has unit
    // length in doubles, so the bar the wall's sine is compared with is the resolution itself.
    constexpr double sine_at_the_bar = 0.000017720566913526075;
    constexpr double cosine_at_the_bar = 0.9999999998429907;
    double const sine_over_the_bar = std::nextafter(sine_at_the_bar, 1.0);
    double const sine_under_the_bar = std::nextafter(sine_at_the_bar, 0.0);
    return {
        {.name = "rate_negative_violates",
         .scene = make_rate_scene(first_wall, next_wall, point(-1, 0)),
         .expected = {make_edge_violation(causality_oracle::rate, edge_id{4}, 1)}},
        {.name = "rate_negative_between_antiparallel_parents_is_clean",
         .scene = make_antiparallel_scene(),
         .expected = {}},
        {.name = "rate_negative_between_equal_parents_violates",
         .scene = make_rate_scene(first_wall, widdershins_parent_id{first_wall.value}, point(-1, 0)),
         .expected = {make_edge_violation(causality_oracle::rate, edge_id{4}, 1)}},
        {.name = "rate_negative_within_the_resolution_is_clean",
         .scene = make_tilted_wall_scene(point(-1e-6, -1)),
         .expected = {}},
        {.name = "rate_negative_at_a_sine_of_1e_5_is_clean",
         .scene = make_tilted_wall_scene(point(-1e-5, -1)),
         .expected = {}},
        {.name = "rate_negative_beyond_the_resolution_violates",
         .scene = make_tilted_wall_scene(point(-1e-3, -1)),
         .expected = {make_edge_violation(causality_oracle::rate, edge_id{4}, backwards_rate)}},
        {.name = "rate_positive_is_clean",
         .scene = make_rate_scene(first_wall, previous_wall, point(1, 0)),
         .expected = {}},
        {.name = "rate_zero_is_clean",
         .scene = make_rate_scene(first_wall, previous_wall, point(0, 1)),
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
         .scene = make_tilted_wall_scene(point(-sine_over_the_bar, -cosine_at_the_bar)),
         .expected = {make_edge_violation(causality_oracle::rate, edge_id{4}, backwards_rate)}},
        {.name = "rate_antiparallel_sine_at_the_bar_violates",
         .scene = make_tilted_wall_scene(point(-sine_at_the_bar, -cosine_at_the_bar)),
         .expected = {make_edge_violation(causality_oracle::rate, edge_id{4}, backwards_rate)}},
        {.name = "rate_antiparallel_sine_one_ulp_under_the_bar_is_clean",
         .scene = make_tilted_wall_scene(point(-sine_under_the_bar, -cosine_at_the_bar)),
         .expected = {}},
    };
}

graph make_antiparallel_scene()
{
    return make_rate_scene(first_wall, opposite_wall, point(-backwards_rate, 1));
}

graph make_tilted_wall_scene(vector2 basis)
{
    return make_scene_with_wall_basis(make_antiparallel_scene(),
                                      skeleton_solver::exterior_id{opposite_wall.value.value}, basis);
}
}
