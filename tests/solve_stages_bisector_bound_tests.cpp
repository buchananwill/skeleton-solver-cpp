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

#include <limits>
#include <optional>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::clockwise_parent_id;
using skeleton_solver::edge_id;
using skeleton_solver::node_id;
using skeleton_solver::vector2;
using skeleton_solver::widdershins_parent_id;
using skeleton_solver::detail::get_edge;
using skeleton_solver::detail::get_interior_edge;
using skeleton_solver::detail::get_node;
using skeleton_solver::detail::make_solver_state;
using skeleton_solver::detail::sine_bar;
using skeleton_solver::detail::solver_state;

constexpr double not_a_number = std::numeric_limits<double>::quiet_NaN();

// The state before a birth, and the life that the birth's bound scan gives it: none where no wall bounds it.
struct bisector_bound_row
{
    std::string name;
    solver_state scene;
    std::optional<double> expected;
};

void check_bisector_bound(bisector_bound_row const& row);

[[nodiscard]] std::vector<bisector_bound_row> make_bisector_bound_rows();
[[nodiscard]] std::vector<bisector_bound_row> make_bisector_max_offset_rows();
[[nodiscard]] solver_state make_wide_rectangle_state();
[[nodiscard]] solver_state make_state_with_interior_edge();
[[nodiscard]] solver_state make_state_with_wall_through_the_source();
[[nodiscard]] solver_state make_state_with_earlier_later_wall();
[[nodiscard]] solver_state make_state_with_zero_rate();
[[nodiscard]] solver_state make_state_with_negative_rate();
[[nodiscard]] solver_state make_state_with_node_at(solver_state scene, node_id node, vector2 position);
[[nodiscard]] solver_state make_state_with_wall_basis(solver_state scene, edge_id wall, vector2 basis);
[[nodiscard]] solver_state make_state_with_wall_ends(solver_state scene, edge_id wall, node_id source, node_id target);

void add_bisector_bound_rows()
{
    for (bisector_bound_row const& row : make_bisector_bound_rows())
    {
        add_test("skeleton.solve_stages.bisectors.bound." + row.name, [row] { check_bisector_bound(row); });
    }
    for (bisector_bound_row const& row : make_bisector_max_offset_rows())
    {
        add_test("skeleton.solve_stages.bisectors.max_offset." + row.name, [row] { check_bisector_bound(row); });
    }
}

void check_bisector_bound(bisector_bound_row const& row)
{
    solver_state state = row.scene;
    edge_id const id = skeleton_solver::detail::create_bisector(state, make_corner_bisection());
    EXPECT_EQ(get_interior_edge(state.graph, id).edge_id.value, id.value);
    expect_max_offset_near(get_interior_edge(state.graph, id).max_offset, row.expected);
}

// Events 13. The 4 x 2 rectangle (0, 0), (0, 2), (4, 2), (4, 0): from its corner 0 the bisector runs along y = x and
// meets wall 1 at (2, 2), after travelling 2 * sqrt(2) at the rate 0.707, so at the time 2. Each edit leaves a state in
// which a different test of the scan decides. A wall of a solver-built graph always has a target (SSC.D262), so the
// scan's guard for a wall without one has no row (CT.R15 gap).
std::vector<bisector_bound_row> make_bisector_bound_rows()
{
    solver_state const wide = make_wide_rectangle_state();
    return {
        {.name = "both_rays_ahead_bounds_at_two", .scene = wide, .expected = 2.0},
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
             make_state_with_wall_ends(make_state_with_node_at(wide, node_id{1}, point(4, 6)), edge_id{0}, node_id{3},
                                       node_id{1}),
             edge_id{1}, point(-1, 0)),
         .expected = std::nullopt},
        // Wall 3, the widdershins parent, runs left along y = 2 from node 2 to node 1, where the bisector meets it
        // ahead of both ends; the other walls are made to miss.
        {.name = "widdershins_parent_is_skipped",
         .scene = make_state_with_wall_basis(make_state_with_wall_ends(wide, edge_id{3}, node_id{2}, node_id{1}),
                                             edge_id{1}, point(-1, 0)),
         .expected = std::nullopt},
        {.name = "wall_with_nan_basis_is_skipped",
         .scene = make_state_with_wall_basis(wide, edge_id{1}, point(not_a_number, not_a_number)),
         .expected = std::nullopt},
        {.name = "wall_with_nan_target_position_is_skipped",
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
         .scene = make_state_with_wall_through_the_source(),
         .expected = std::nullopt},
        // An interior edge that would meet the bisector at the time 1 is no wall, so the walls' time 2 stands.
        {.name = "interior_edge_is_no_wall", .scene = make_state_with_interior_edge(), .expected = 2.0}};
}

// Events 14. All the times of one birth are the travel to a hit times one rate over one weight, so they share a sign,
// and a held time that is negative, zero against a larger time, NaN or -0 has no row (CT.R15 gap).
std::vector<bisector_bound_row> make_bisector_max_offset_rows()
{
    return {{.name = "larger_time_keeps_the_held",
             .scene = make_state_with_wall_basis(
                 make_state_with_node_at(make_state_with_node_at(make_wide_rectangle_state(), node_id{2}, point(6, 2)),
                                         node_id{3}, point(6, 10)),
                 edge_id{2}, point(0, 1)),
             .expected = 2.0},
            {.name = "smaller_time_replaces_the_held", .scene = make_state_with_earlier_later_wall(), .expected = 1.0},
            {.name = "zero_is_stored", .scene = make_state_with_zero_rate(), .expected = 0.0},
            {.name = "negative_time_is_ignored", .scene = make_state_with_negative_rate(), .expected = std::nullopt}};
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

// Wall 1 runs along y = 0 from (-2, 0), through the bisector's source.
solver_state make_state_with_wall_through_the_source()
{
    return make_state_with_node_at(make_wide_rectangle_state(), node_id{1}, point(-2, 0));
}

// Wall 1 bounds at the time 2, and wall 2 runs down x = 1 from (1, 2) to (1, 0) and bounds at the time 1, after it.
solver_state make_state_with_earlier_later_wall()
{
    solver_state scene = make_state_with_node_at(make_wide_rectangle_state(), node_id{3}, point(1, 0));
    node_id const top = add_hand_node(scene.graph, point(1, 2));
    return make_state_with_wall_ends(scene, edge_id{2}, top, node_id{3});
}

// The parents' bases (1, 0) and (-1, 0) give the bisector the basis (1, 0), a rate of zero, so every wall that meets
// it, parallel or not, bounds it at the time 0.
solver_state make_state_with_zero_rate()
{
    return make_state_with_wall_basis(make_state_with_wall_basis(make_wide_rectangle_state(), edge_id{0}, point(1, 0)),
                                      edge_id{3}, point(-1, 0));
}

// The parents' bases (1, 0) and (-1, -1e-9) give the bisector the basis (1, 5e-10), a rate of -5e-10, so every wall
// that meets it bounds it at a negative time.
solver_state make_state_with_negative_rate()
{
    solver_state scene = make_state_with_wall_basis(
        make_state_with_wall_basis(make_wide_rectangle_state(), edge_id{0}, point(1, 0)), edge_id{3}, point(-1, -1e-9));
    scene.tolerances.resolution = sine_bar{1e-6};
    return scene;
}

solver_state make_state_with_node_at(solver_state scene, node_id node, vector2 position)
{
    get_node(scene.graph, node).position = position;
    return scene;
}

solver_state make_state_with_wall_basis(solver_state scene, edge_id wall, vector2 basis)
{
    get_edge(scene.graph, wall).basis = basis;
    return scene;
}

solver_state make_state_with_wall_ends(solver_state scene, edge_id wall, node_id source, node_id target)
{
    get_edge(scene.graph, wall).source = source;
    get_edge(scene.graph, wall).target = target;
    return scene;
}
}
