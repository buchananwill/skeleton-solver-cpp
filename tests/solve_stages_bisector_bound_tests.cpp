#include "bisection.h"
#include "edge_queries.h"
#include "geometry_roles.h"
#include "solve_stages_bisector_scenes.h"
#include "solve_stages_checks.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "test_registry.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::clockwise_parent_id;
using skeleton_solver::edge_id;
using skeleton_solver::exterior_id;
using skeleton_solver::node_id;
using skeleton_solver::vector2;
using skeleton_solver::widdershins_parent_id;
using skeleton_solver::detail::bisection;
using skeleton_solver::detail::clockwise_basis;
using skeleton_solver::detail::get_edge;
using skeleton_solver::detail::get_interior_edge;
using skeleton_solver::detail::get_node;
using skeleton_solver::detail::make_solver_state;
using skeleton_solver::detail::sine_bar;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::to_edge_id;
using skeleton_solver::detail::widdershins_basis;

// The state before a birth, and the life that the birth's bound scan gives it: none where no wall bounds it.
struct bisector_bound_row
{
    std::string name;
    solver_state scene;
    std::optional<double> expected;
    bisection born{make_corner_bisection()};
};

void check_bound(bisector_bound_row const& row);

[[nodiscard]] std::vector<bisector_bound_row> make_bound_rows();
[[nodiscard]] std::vector<bisector_bound_row> make_max_offset_rows();
[[nodiscard]] solver_state make_wide_rectangle_state();
[[nodiscard]] solver_state make_state_with_interior_edge();
[[nodiscard]] solver_state make_state_with_earlier_later_wall();
[[nodiscard]] bisector_bound_row make_nan_source_offset_row();
[[nodiscard]] solver_state make_state_with_node_at(solver_state scene, node_id node, vector2 position);
[[nodiscard]] solver_state make_state_with_wall_basis(solver_state scene, exterior_id wall, vector2 basis);
[[nodiscard]] solver_state make_state_with_wall_ends(solver_state scene, exterior_id wall, node_id source,
                                                     node_id target);

void add_bisector_bound_rows()
{
    for (bisector_bound_row const& row : make_bound_rows())
    {
        add_test("skeleton.solve_stages.bisectors.bound." + row.name, [row] { check_bound(row); });
    }
    for (bisector_bound_row const& row : make_max_offset_rows())
    {
        add_test("skeleton.solve_stages.bisectors.max_offset." + row.name, [row] { check_bound(row); });
    }
}

void check_bound(bisector_bound_row const& row)
{
    solver_state state = row.scene;
    edge_id const id = skeleton_solver::detail::create_bisector(state, row.born);
    EXPECT_EQ(get_interior_edge(state.graph, id).edge_id.value, id.value);
    expect_max_offset_near(get_interior_edge(state.graph, id).max_offset, row.expected);
}

// Events 13: in the 4 x 2 rectangle (0, 0), (0, 2), (4, 2), (4, 0) the bisector from corner 0 runs along y = x and
// meets wall 1 at (2, 2) at the time 2, and each edit leaves a state in which a different test of the scan decides.
std::vector<bisector_bound_row> make_bound_rows()
{
    solver_state const wide = make_wide_rectangle_state();
    return {
        {.name = "both_rays_ahead_bounds_at_two", .scene = wide, .expected = 2.0},
        // Wall 1's basis keeps it along y = 2 while its target moves to (6, 4), so the ray from the target is met at
        // the time 4 and the ray from the source at the time 2.
        {.name = "bound_is_the_travel_to_the_source_ray",
         .scene = make_state_with_node_at(wide, node_id{2}, point(6, 4)),
         .expected = 2.0},
        {.name = "source_ray_behind_leaves_unbounded",
         .scene = make_state_with_node_at(wide, node_id{1}, point(3, 2)),
         .expected = std::nullopt},
        // Wall 1 would end at (1, 2) and wall 2, running down from there, at (1, 1.5): the bisector is past both ends.
        {.name = "target_ray_behind_leaves_unbounded",
         .scene =
             make_state_with_node_at(make_state_with_node_at(wide, node_id{2}, point(1, 2)), node_id{3}, point(1, 1.5)),
         .expected = std::nullopt},
        // Wall 0, the clockwise parent, runs up x = 4 from node 3 to node 1 at (4, 6), where the bisector meets it
        // ahead of both ends; the other walls are made to miss.
        {.name = "clockwise_parent_is_skipped",
         .scene = make_state_with_wall_basis(
             make_state_with_wall_ends(make_state_with_node_at(wide, node_id{1}, point(4, 6)), exterior_id{0},
                                       node_id{3}, node_id{1}),
             exterior_id{1}, point(-1, 0)),
         .expected = std::nullopt},
        // Wall 3, the widdershins parent, runs left along y = 2 from node 2 to node 1, where the bisector meets it
        // ahead of both ends; the other walls are made to miss.
        {.name = "widdershins_parent_is_skipped",
         .scene = make_state_with_wall_basis(make_state_with_wall_ends(wide, exterior_id{3}, node_id{2}, node_id{1}),
                                             exterior_id{1}, point(-1, 0)),
         .expected = std::nullopt},
        {.name = "wall_with_nan_basis_is_skipped_nan",
         .scene = make_state_with_wall_basis(wide, exterior_id{1}, point(not_a_number, not_a_number)),
         .expected = std::nullopt},
        {.name = "wall_with_nan_target_position_is_skipped_nan",
         .scene = make_state_with_node_at(wide, node_id{2}, point(not_a_number, not_a_number)),
         .expected = std::nullopt},
        // The hit lies exactly on an end of wall 1 or on the bisector's own source, where the distance is zero.
        {.name = "hit_at_the_wall_source_leaves_unbounded",
         .scene = make_state_with_node_at(wide, node_id{1}, point(2, 2)),
         .expected = std::nullopt},
        {.name = "hit_at_the_wall_target_leaves_unbounded",
         .scene = make_state_with_node_at(wide, node_id{2}, point(2, 2)),
         .expected = std::nullopt},
        {.name = "hit_at_the_bisector_source_leaves_unbounded",
         .scene = make_state_with_node_at(wide, node_id{1}, point(-2, 0)),
         .expected = std::nullopt},
        // An interior edge that would meet the bisector at the time 1 is no wall, so the walls' time 2 stands.
        {.name = "interior_edge_is_no_wall", .scene = make_state_with_interior_edge(), .expected = 2.0}};
}

// Events 14: a held +0 against an offered -0, which `minimum` orders, has no row as no input builds a time of -0
// (CT.R15 gap, ISSUE-max-offset-signed-zero-untested).
std::vector<bisector_bound_row> make_max_offset_rows()
{
    return {{.name = "larger_time_keeps_the_held",
             .scene = make_state_with_wall_basis(
                 make_state_with_node_at(make_state_with_node_at(make_wide_rectangle_state(), node_id{2}, point(6, 2)),
                                         node_id{3}, point(6, 10)),
                 exterior_id{2}, point(0, 1)),
             .expected = 2.0},
            {.name = "smaller_time_replaces_the_held", .scene = make_state_with_earlier_later_wall(), .expected = 1.0},
            // The parents' bases give the bisector the basis (1, 0), a rate of zero, so each wall that meets it bounds
            // it at the time 0.
            {.name = "zero_is_stored",
             .scene = make_state_with_parent_bases(make_wide_rectangle_state(), clockwise_basis{point(1, 0)},
                                                   widdershins_basis{point(-1, 0)}, sine_bar{1e-6}),
             .expected = 0.0},
            // Here the basis is (1, 5e-10) and the rate -5e-10, so each wall that meets it offers a negative time.
            {.name = "negative_time_is_ignored",
             .scene = make_state_with_parent_bases(make_wide_rectangle_state(), clockwise_basis{point(1, 0)},
                                                   widdershins_basis{point(-1, -1e-9)}, sine_bar{1e-6}),
             .expected = std::nullopt},
            make_nan_source_offset_row()};
}

// A secondary birth takes its source offset from its parent's source, node 0, whose position is NaN.
bisector_bound_row make_nan_source_offset_row()
{
    solver_state scene =
        make_state_with_node_at(make_wide_rectangle_state(), node_id{0}, point(not_a_number, not_a_number));
    bisection born = make_corner_bisection();
    born.source = add_hand_node(scene.graph, point(0, 0));
    return {
        .name = "nan_source_offset_is_stored_nan", .scene = std::move(scene), .expected = not_a_number, .born = born};
}

solver_state make_wide_rectangle_state()
{
    solver_state scene = make_solver_state(make_square_boundary());
    get_node(scene.graph, node_id{2}).position = point(4, 2);
    get_node(scene.graph, node_id{3}).position = point(4, 0);
    return scene;
}

// The interior edge 4 runs from (2, 0) up and left to (0, 2), crossing the bisector at (1, 1).
solver_state make_state_with_interior_edge()
{
    solver_state scene = make_wide_rectangle_state();
    node_id const source = add_hand_node(scene.graph, point(2, 0));
    edge_id const run = add_hand_bisector(scene, hand_bisector{.source = source,
                                                               .clockwise_parent = clockwise_parent_id{edge_id{0}},
                                                               .widdershins_parent = widdershins_parent_id{edge_id{3}},
                                                               .basis = point(-diagonal_unit, diagonal_unit)});
    connect_hand_edge(scene.graph, run, node_id{1});
    return scene;
}

// Wall 1 bounds at the time 2, and wall 2 runs down x = 1 from (1, 2) to (1, 0) and bounds at the time 1, after it.
solver_state make_state_with_earlier_later_wall()
{
    solver_state scene = make_state_with_node_at(make_wide_rectangle_state(), node_id{3}, point(1, 0));
    node_id const top = add_hand_node(scene.graph, point(1, 2));
    return make_state_with_wall_ends(scene, exterior_id{2}, top, node_id{3});
}

solver_state make_state_with_node_at(solver_state scene, node_id node, vector2 position)
{
    get_node(scene.graph, node).position = position;
    return scene;
}

solver_state make_state_with_wall_basis(solver_state scene, exterior_id wall, vector2 basis)
{
    scene.graph = make_scene_with_wall_basis(std::move(scene.graph), wall, basis);
    return scene;
}

solver_state make_state_with_wall_ends(solver_state scene, exterior_id wall, node_id source, node_id target)
{
    get_edge(scene.graph, to_edge_id(wall)).source = source;
    get_edge(scene.graph, to_edge_id(wall)).target = target;
    return scene;
}
}
