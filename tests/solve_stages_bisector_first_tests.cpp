#include "bisection.h"
#include "edge_queries.h"
#include "solve_stages_bisector_scenes.h"
#include "solve_stages_checks.h"
#include "solve_stages_link_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "test_registry.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::interior_edge;
using skeleton_solver::vector2;
using skeleton_solver::widdershins_parent_id;
using skeleton_solver::detail::get_edge;
using skeleton_solver::detail::get_interior_edge;
using skeleton_solver::detail::get_node;
using skeleton_solver::detail::make_solver_state;
using skeleton_solver::detail::solver_state;

// A first bisector as the first rings number it, whose clockwise parent is its index.
struct first_bisector
{
    widdershins_parent_id widdershins_parent;
    clockwise_number clockwise_neighbour;
    widdershins_number widdershins_neighbour;
};

struct bisector_first_row
{
    std::string name;
    solver_state scene;
    std::vector<first_bisector> expected;
};

struct bisector_hole_row
{
    std::string name;
    edge_id id;
    vector2 basis;
    bool is_reflex;
    double max_offset;
};

void check_first_bisectors(bisector_first_row const& row);
void check_hole_bisector(bisector_hole_row const& row);

[[nodiscard]] std::vector<bisector_first_row> make_first_bisector_rows();
[[nodiscard]] std::vector<bisector_hole_row> make_hole_bisector_rows();

void add_bisector_first_rows()
{
    for (bisector_first_row const& row : make_first_bisector_rows())
    {
        add_test("skeleton.solve_stages.bisectors.first." + row.name, [row] { check_first_bisectors(row); });
    }
    for (bisector_hole_row const& row : make_hole_bisector_rows())
    {
        add_test("skeleton.solve_stages.bisectors.first." + row.name, [row] { check_hole_bisector(row); });
    }
}

// Events 15: the first bisectors are born in exterior id order, each at its own node, and linked as one ring per loop.
std::vector<bisector_first_row> make_first_bisector_rows()
{
    return {{.name = "square",
             .scene = make_solver_state(make_square_boundary()),
             .expected = {{.widdershins_parent = widdershins_parent_id{edge_id{3}},
                           .clockwise_neighbour = clockwise_number{5},
                           .widdershins_neighbour = widdershins_number{7}},
                          {.widdershins_parent = widdershins_parent_id{edge_id{0}},
                           .clockwise_neighbour = clockwise_number{6},
                           .widdershins_neighbour = widdershins_number{4}},
                          {.widdershins_parent = widdershins_parent_id{edge_id{1}},
                           .clockwise_neighbour = clockwise_number{7},
                           .widdershins_neighbour = widdershins_number{5}},
                          {.widdershins_parent = widdershins_parent_id{edge_id{2}},
                           .clockwise_neighbour = clockwise_number{4},
                           .widdershins_neighbour = widdershins_number{6}}}},
            {.name = "l",
             .scene = make_solver_state(make_l_boundary()),
             .expected = {{.widdershins_parent = widdershins_parent_id{edge_id{5}},
                           .clockwise_neighbour = clockwise_number{7},
                           .widdershins_neighbour = widdershins_number{11}},
                          {.widdershins_parent = widdershins_parent_id{edge_id{0}},
                           .clockwise_neighbour = clockwise_number{8},
                           .widdershins_neighbour = widdershins_number{6}},
                          {.widdershins_parent = widdershins_parent_id{edge_id{1}},
                           .clockwise_neighbour = clockwise_number{9},
                           .widdershins_neighbour = widdershins_number{7}},
                          {.widdershins_parent = widdershins_parent_id{edge_id{2}},
                           .clockwise_neighbour = clockwise_number{10},
                           .widdershins_neighbour = widdershins_number{8}},
                          {.widdershins_parent = widdershins_parent_id{edge_id{3}},
                           .clockwise_neighbour = clockwise_number{11},
                           .widdershins_neighbour = widdershins_number{9}},
                          {.widdershins_parent = widdershins_parent_id{edge_id{4}},
                           .clockwise_neighbour = clockwise_number{6},
                           .widdershins_neighbour = widdershins_number{10}}}},
            {.name = "two_loops",
             .scene = make_solver_state(make_holed_boundary()),
             .expected = {{.widdershins_parent = widdershins_parent_id{edge_id{3}},
                           .clockwise_neighbour = clockwise_number{9},
                           .widdershins_neighbour = widdershins_number{11}},
                          {.widdershins_parent = widdershins_parent_id{edge_id{0}},
                           .clockwise_neighbour = clockwise_number{10},
                           .widdershins_neighbour = widdershins_number{8}},
                          {.widdershins_parent = widdershins_parent_id{edge_id{1}},
                           .clockwise_neighbour = clockwise_number{11},
                           .widdershins_neighbour = widdershins_number{9}},
                          {.widdershins_parent = widdershins_parent_id{edge_id{2}},
                           .clockwise_neighbour = clockwise_number{8},
                           .widdershins_neighbour = widdershins_number{10}},
                          {.widdershins_parent = widdershins_parent_id{edge_id{7}},
                           .clockwise_neighbour = clockwise_number{13},
                           .widdershins_neighbour = widdershins_number{15}},
                          {.widdershins_parent = widdershins_parent_id{edge_id{4}},
                           .clockwise_neighbour = clockwise_number{14},
                           .widdershins_neighbour = widdershins_number{12}},
                          {.widdershins_parent = widdershins_parent_id{edge_id{5}},
                           .clockwise_neighbour = clockwise_number{15},
                           .widdershins_neighbour = widdershins_number{13}},
                          {.widdershins_parent = widdershins_parent_id{edge_id{6}},
                           .clockwise_neighbour = clockwise_number{12},
                           .widdershins_neighbour = widdershins_number{14}}}}};
}

void check_first_bisectors(bisector_first_row const& row)
{
    solver_state state = row.scene;
    int const exterior_count = state.graph.num_exterior_nodes;
    skeleton_solver::detail::initialise_wavefront(state);
    ASSERT_EQ(state.graph.interior_edges.size(), row.expected.size());
    EXPECT_EQ(state.accepted.size(), state.graph.edges.size());
    EXPECT_EQ(state.wavefront.size(), state.graph.edges.size());
    for (std::size_t index = 0; index < row.expected.size(); ++index)
    {
        first_bisector const& want = row.expected[index];
        edge_id const id{exterior_count + static_cast<int>(index)};
        interior_edge const& born = get_interior_edge(state.graph, id);
        EXPECT_EQ(born.edge_id.value, id.value);
        EXPECT_EQ(born.clockwise_parent.value.value, static_cast<int>(index));
        EXPECT_EQ(born.widdershins_parent.value.value, want.widdershins_parent.value.value);
        EXPECT_EQ(get_edge(state.graph, id).source.value, static_cast<int>(index));
        EXPECT_FALSE(state.accepted[skeleton_solver::detail::to_slot(id)]);
        EXPECT_EQ(get_node(state.graph, get_edge(state.graph, id).source).out_edges.value.back().value, id.value);
        expect_links(state, id, want.clockwise_neighbour, want.widdershins_neighbour);
    }
}

// In the rectangle 10 x 8 with the hole (4, 3) to (6, 5), bisector 8 from the corner (0, 0) meets the hole's wall at
// x = 4 at the time 4, before the walls at y = 5 and y = 8, and bisector 12 from the hole's corner (4, 3) runs away
// from the hole, so it is reflex, and meets the outline's wall at y = 0 at the time 3.
std::vector<bisector_hole_row> make_hole_bisector_rows()
{
    return {{.name = "hole_wall_bounds_an_outline_bisector",
             .id = edge_id{8},
             .basis = point(diagonal_unit, diagonal_unit),
             .is_reflex = false,
             .max_offset = 4.0},
            {.name = "hole_corner_points_away_from_the_hole",
             .id = edge_id{12},
             .basis = point(-diagonal_unit, -diagonal_unit),
             .is_reflex = true,
             .max_offset = 3.0}};
}

void check_hole_bisector(bisector_hole_row const& row)
{
    solver_state state = make_solver_state(make_wide_holed_boundary());
    skeleton_solver::detail::initialise_wavefront(state);
    expect_basis_near(get_edge(state.graph, row.id).basis, row.basis);
    EXPECT_EQ(skeleton_solver::detail::is_reflex(state.graph, row.id), row.is_reflex);
    expect_max_offset_near(get_interior_edge(state.graph, row.id).max_offset, row.max_offset);
}
}
