#include "edge_queries.h"
#include "ring_components.h"
#include "solve_stages_checks.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "step_failure.h"
#include "test_registry.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::vector2;
using skeleton_solver::detail::layer_reading;
using skeleton_solver::detail::layer_time;
using skeleton_solver::detail::measured_ring;
using skeleton_solver::detail::newborn_ids;
using skeleton_solver::detail::ring_component;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_failure_kind;
using skeleton_solver::detail::wavefront_ring;

using id_groups = std::vector<std::vector<int>>;

enum class corner_order { clockwise, widdershins };

struct listed_component
{
    std::vector<int> outer;
    id_groups inner;
};

void check_newborn_at_source();
void check_older_at_wavefront_vertex();
void check_antiparallel_parents_at_source();
void check_area_at_bar_is_degenerate();
void check_area_over_bar_is_not_degenerate();
void check_area_is_degenerate_nan();
void check_nan_ring_of_four_crosses();
void check_ring_of_two_unclassified();
void check_crossing_before_area();
void check_refused_ring_by_ring();
void check_outer_on_negative_area();
void check_witness_is_clockwise_parent_source();
void check_witness_beside_later_outer();
void check_witness_beside_outer_outside_it();
void check_least_area_container();
void check_first_container_on_tie();
void check_witness_in_no_outer_ring();
void check_order_follows_rings();

[[nodiscard]] solver_state make_vertex_state();
[[nodiscard]] solver_state make_component_state();
[[nodiscard]] wavefront_ring add_newborn_ring(solver_state& state, std::vector<vector2> const& positions, int parent);
[[nodiscard]] layer_reading read_all_as_newborn(solver_state const& state);
[[nodiscard]] std::vector<listed_component> list_components(std::vector<ring_component> const& components);
void expect_components(solver_state const& state, std::vector<wavefront_ring> const& rings,
                       std::vector<listed_component> const& expected);
void expect_components_refused(solver_state const& state, std::vector<wavefront_ring> const& rings,
                               step_failure_kind expected);
[[nodiscard]] std::vector<vector2> make_wound_rectangle(vector2 low, vector2 high, corner_order order);

void add_component_rows()
{
    add_test("skeleton.solve_stages.components.newborn_at_source", check_newborn_at_source);
    add_test("skeleton.solve_stages.components.older_at_wavefront_vertex", check_older_at_wavefront_vertex);
    add_test("skeleton.solve_stages.components.antiparallel_parents_at_source", check_antiparallel_parents_at_source);
    add_test("skeleton.solve_stages.components.area_at_bar_is_degenerate", check_area_at_bar_is_degenerate);
    add_test("skeleton.solve_stages.components.area_over_bar_is_not_degenerate", check_area_over_bar_is_not_degenerate);
    add_test("skeleton.solve_stages.components.area_is_degenerate_nan", check_area_is_degenerate_nan);
    add_test("skeleton.solve_stages.components.nan_ring_of_four_reads_as_crossing", check_nan_ring_of_four_crosses);
    add_test("skeleton.solve_stages.components.ring_of_two_unclassified", check_ring_of_two_unclassified);
    add_test("skeleton.solve_stages.components.crossing_before_area", check_crossing_before_area);
    add_test("skeleton.solve_stages.components.refused_ring_by_ring", check_refused_ring_by_ring);
    add_test("skeleton.solve_stages.components.outer_on_negative_area", check_outer_on_negative_area);
    add_test("skeleton.solve_stages.components.witness_is_clockwise_parent_source",
             check_witness_is_clockwise_parent_source);
    add_test("skeleton.solve_stages.components.witness_beside_later_outer", check_witness_beside_later_outer);
    add_test("skeleton.solve_stages.components.witness_beside_outer_outside_it", check_witness_beside_outer_outside_it);
    add_test("skeleton.solve_stages.components.least_area_container", check_least_area_container);
    add_test("skeleton.solve_stages.components.first_container_on_tie", check_first_container_on_tie);
    add_test("skeleton.solve_stages.components.witness_in_no_outer_ring", check_witness_in_no_outer_ring);
    add_test("skeleton.solve_stages.components.order_follows_rings", check_order_follows_rings);
}

// The square of walls 0 to 3, wall 0 of weight 0.5 running (0, 1) from node 0 at (0, 0), and wall 2 running (0, -1).
// Bisector 4 is newborn's stand-in and 5 an older one, both from a node at (2, 0) with basis (1, 0) and clockwise
// parent wall 0, and 6 leaves node 0 along (0, 1) between walls 0 and 2.
solver_state make_vertex_state()
{
    solver_state state = skeleton_solver::detail::make_solver_state(
        make_boundary(make_square_outline(), {{.start = skeleton_solver::exterior_id{0}, .count = 4}}, {0.5, 1, 1, 1}));
    skeleton_solver::node_id const off_wall = add_hand_node(state.graph, point(2, 0));
    hand_bisector const secondary{.source = off_wall,
                                  .clockwise_parent = skeleton_solver::clockwise_parent_id{edge_id{0}},
                                  .widdershins_parent = skeleton_solver::widdershins_parent_id{edge_id{3}},
                                  .basis = point(1, 0)};
    add_hand_bisector(state, secondary);
    add_hand_bisector(state, secondary);
    add_hand_bisector(state, hand_bisector{.source = skeleton_solver::node_id{0},
                                           .clockwise_parent = skeleton_solver::clockwise_parent_id{edge_id{0}},
                                           .widdershins_parent = skeleton_solver::widdershins_parent_id{edge_id{2}},
                                           .basis = point(0, 1)});
    return state;
}

// The holed boundary, whose hole's nodes 4 and 5 stand at (2, 2) and (4, 2), with no bisector yet.
solver_state make_component_state()
{
    return skeleton_solver::detail::make_solver_state(make_holed_boundary());
}

wavefront_ring add_newborn_ring(solver_state& state, std::vector<vector2> const& positions, int parent)
{
    std::vector<edge_id> ids;
    for (vector2 const position : positions)
    {
        ids.push_back(add_hand_bisector(
            state, hand_bisector{.source = add_hand_node(state.graph, position),
                                 .clockwise_parent = skeleton_solver::clockwise_parent_id{edge_id{parent}},
                                 .widdershins_parent = skeleton_solver::widdershins_parent_id{edge_id{parent}},
                                 .basis = point(1, 0)}));
    }
    return wavefront_ring{ids};
}

// Every bisector newborn, so each ring's polygon is its members' source positions.
layer_reading read_all_as_newborn(solver_state const& state)
{
    std::vector<edge_id> ids;
    for (int id = state.graph.num_exterior_nodes; id < static_cast<int>(state.graph.edges.size()); ++id)
    {
        ids.push_back(edge_id{id});
    }
    return layer_reading{.time = layer_time{0}, .newborn = newborn_ids{ids}};
}

std::vector<listed_component> list_components(std::vector<ring_component> const& components)
{
    std::vector<listed_component> listed;
    for (ring_component const& component : components)
    {
        listed.push_back(listed_component{
            .outer = list_ids(component.outer.value),
            .inner = list_id_groups(component.inner, [](wavefront_ring const& ring) { return ring.value; })});
    }
    return listed;
}

void expect_components(solver_state const& state, std::vector<wavefront_ring> const& rings,
                       std::vector<listed_component> const& expected)
{
    std::vector<listed_component> const listed = list_components(
        expect_values(skeleton_solver::detail::find_ring_components(state, rings, read_all_as_newborn(state))));
    ASSERT_EQ(listed.size(), expected.size());
    for (std::size_t index = 0; index < listed.size(); ++index)
    {
        EXPECT_EQ(listed[index].outer, expected[index].outer) << "outer of component " << index;
        EXPECT_EQ(listed[index].inner, expected[index].inner) << "inner of component " << index;
    }
}

void expect_components_refused(solver_state const& state, std::vector<wavefront_ring> const& rings,
                               step_failure_kind expected)
{
    expect_failure(skeleton_solver::detail::find_ring_components(state, rings, read_all_as_newborn(state)), expected);
}

// A rectangle's corners from `low`, whose signed area is negative where they run clockwise.
std::vector<vector2> make_wound_rectangle(vector2 low, vector2 high, corner_order order)
{
    if (order == corner_order::clockwise)
    {
        return {low, point(low.x, high.y), high, point(high.x, low.y)};
    }
    return {low, point(high.x, low.y), high, point(low.x, high.y)};
}

// Node 8 24: a newborn bisector stands at its source, and the same bisector unborn in the layer at its vertex.
void check_newborn_at_source()
{
    solver_state const state = make_vertex_state();
    layer_reading const at{.time = layer_time{6}, .newborn = newborn_ids{{edge_id{4}}}};
    std::vector<vector2> const polygon =
        skeleton_solver::detail::find_ring_polygon(state, wavefront_ring{{edge_id{4}, edge_id{5}}}, at);
    ASSERT_EQ(polygon.size(), 2U);
    expect_same_vector(polygon[0], point(2, 0), "newborn bisector");
    expect_same_vector(polygon[1], point(3, 0), "older bisector");
}

// Born at offset 2 from wall 0 of weight 0.5, so at time 4; by time 6 it travels 2 * 0.5 along (1, 0), whose sine
// against the wall is 1.
void check_older_at_wavefront_vertex()
{
    solver_state const state = make_vertex_state();
    expect_same_vector(skeleton_solver::detail::find_wavefront_vertex(state, edge_id{5}, layer_time{6}), point(3, 0),
                       "vertex");
}

void check_antiparallel_parents_at_source()
{
    solver_state const state = make_vertex_state();
    expect_same_vector(skeleton_solver::detail::find_wavefront_vertex(state, edge_id{6}, layer_time{6}), point(0, 0),
                       "vertex");
}

// Node 8 25: the triangle's area is -6 and its perimeter 12, so at floor 1 the bar is exactly 6.
void check_area_at_bar_is_degenerate()
{
    solver_state state = make_component_state();
    state.tolerances.floor = skeleton_solver::perceptual_floor_length{1};
    wavefront_ring const ring = add_newborn_ring(state, {point(0, 0), point(0, 4), point(3, 0)}, 0);
    measured_ring const measured = skeleton_solver::detail::measure_ring_area(state, ring, read_all_as_newborn(state));
    expect_bits(measured.area, -6, "area");
    EXPECT_TRUE(measured.is_degenerate);
    expect_components_refused(state, {ring}, step_failure_kind::ring_without_area);
}

void check_area_over_bar_is_not_degenerate()
{
    solver_state state = make_component_state();
    state.tolerances.floor = skeleton_solver::perceptual_floor_length{0.5};
    wavefront_ring const ring = add_newborn_ring(state, {point(0, 0), point(0, 4), point(3, 0)}, 0);
    measured_ring const measured = skeleton_solver::detail::measure_ring_area(state, ring, read_all_as_newborn(state));
    ASSERT_EQ(measured.polygon.size(), 3U);
    expect_same_vector(measured.polygon[1], point(0, 4), "second vertex");
    expect_bits(measured.area, -6, "area");
    EXPECT_FALSE(measured.is_degenerate);
}

void check_area_is_degenerate_nan()
{
    solver_state state = make_component_state();
    wavefront_ring const ring = add_newborn_ring(state, {point(0, 0), point(0, 4), point(not_a_number, 0)}, 0);
    measured_ring const measured = skeleton_solver::detail::measure_ring_area(state, ring, read_all_as_newborn(state));
    EXPECT_TRUE(measured.is_degenerate);
    expect_components_refused(state, {ring}, step_failure_kind::ring_without_area);
}

// A NaN vertex lies on both of a ring of four's pairs of edges that do not touch, and upstream's rejection lets a NaN
// parameter through as a hit away from the ends, so the crossing is read before the NaN area.
void check_nan_ring_of_four_crosses()
{
    solver_state state = make_component_state();
    wavefront_ring const ring =
        add_newborn_ring(state, {point(0, 0), point(0, 4), point(not_a_number, 4), point(4, 0)}, 0);
    measured_ring const measured = skeleton_solver::detail::measure_ring_area(state, ring, read_all_as_newborn(state));
    EXPECT_TRUE(measured.is_degenerate);
    expect_components_refused(state, {ring}, step_failure_kind::ring_crosses_itself);
}

// Node 8 31: two points have no area, and the ring is still its own component.
void check_ring_of_two_unclassified()
{
    solver_state state = make_component_state();
    wavefront_ring const corridor = add_newborn_ring(state, {point(1, 1), point(1, 1)}, 0);
    expect_components(state, {corridor}, {{.outer = {8, 9}, .inner = {}}});
}

// Node 8 32: the bow-tie's lobes cancel to no area, and its crossing is read first.
void check_crossing_before_area()
{
    solver_state state = make_component_state();
    wavefront_ring const bow_tie = add_newborn_ring(state, {point(0, 0), point(2, 2), point(2, 0), point(0, 2)}, 0);
    expect_components_refused(state, {bow_tie}, step_failure_kind::ring_crosses_itself);
}

void check_refused_ring_by_ring()
{
    solver_state state = make_component_state();
    wavefront_ring const flat = add_newborn_ring(state, {point(0, 0), point(1, 0), point(2, 0)}, 0);
    wavefront_ring const bow_tie = add_newborn_ring(state, {point(0, 0), point(2, 2), point(2, 0), point(0, 2)}, 0);
    expect_components_refused(state, {flat, bow_tie}, step_failure_kind::ring_without_area);
    expect_components_refused(state, {bow_tie, flat}, step_failure_kind::ring_crosses_itself);
}

// The inner ring comes first, and its witness at hole node 4, (2, 2), lies in the clockwise ring.
void check_outer_on_negative_area()
{
    solver_state state = make_component_state();
    wavefront_ring const inner =
        add_newborn_ring(state, make_wound_rectangle(point(1, 1), point(5, 5), corner_order::widdershins), 4);
    wavefront_ring const outer =
        add_newborn_ring(state, make_wound_rectangle(point(-1, -1), point(7, 7), corner_order::clockwise), 0);
    expect_components(state, {inner, outer}, {{.outer = {12, 13, 14, 15}, .inner = {{8, 9, 10, 11}}}});
}

// Node 8 33: the first member's clockwise parent is wall 5, whose source (4, 2) lies only in the second outer ring; the
// second member's wall 4 starts at (2, 2), which lies only in the first.
void check_witness_is_clockwise_parent_source()
{
    solver_state state = make_component_state();
    wavefront_ring const left =
        add_newborn_ring(state, make_wound_rectangle(point(1, 1), point(2.5, 3), corner_order::clockwise), 0);
    wavefront_ring const inner =
        add_newborn_ring(state, make_wound_rectangle(point(10, 10), point(11, 11), corner_order::widdershins), 4);
    wavefront_ring const right =
        add_newborn_ring(state, make_wound_rectangle(point(3, 1), point(5, 3), corner_order::clockwise), 0);
    skeleton_solver::detail::get_interior_edge(state.graph, inner.value.front()).clockwise_parent =
        skeleton_solver::clockwise_parent_id{edge_id{5}};
    expect_components(
        state, {left, inner, right},
        {{.outer = {8, 9, 10, 11}, .inner = {}}, {.outer = {16, 17, 18, 19}, .inner = {{12, 13, 14, 15}}}});
}

// The first outer ring holds the witness (2, 2) well inside; the second has it on its left edge.
void check_witness_beside_later_outer()
{
    solver_state state = make_component_state();
    wavefront_ring const holding =
        add_newborn_ring(state, make_wound_rectangle(point(-1, -1), point(7, 7), corner_order::clockwise), 0);
    wavefront_ring const beside =
        add_newborn_ring(state, make_wound_rectangle(point(2, 1), point(3, 3), corner_order::clockwise), 0);
    wavefront_ring const inner =
        add_newborn_ring(state, make_wound_rectangle(point(10, 10), point(11, 11), corner_order::widdershins), 4);
    expect_components_refused(state, {holding, beside, inner}, step_failure_kind::witness_beside_outer_ring);
}

// The second outer ring leaves the witness (2, 2) outside it, 0.0625 from its left edge and within the 0.125 floor.
void check_witness_beside_outer_outside_it()
{
    solver_state state = make_component_state();
    state.tolerances.floor = skeleton_solver::perceptual_floor_length{0.125};
    wavefront_ring const holding =
        add_newborn_ring(state, make_wound_rectangle(point(-1, -1), point(7, 7), corner_order::clockwise), 0);
    wavefront_ring const beside =
        add_newborn_ring(state, make_wound_rectangle(point(2.0625, 1), point(3, 3), corner_order::clockwise), 0);
    wavefront_ring const inner =
        add_newborn_ring(state, make_wound_rectangle(point(10, 10), point(11, 11), corner_order::widdershins), 4);
    expect_components_refused(state, {holding, beside, inner}, step_failure_kind::witness_beside_outer_ring);
}

void check_least_area_container()
{
    solver_state state = make_component_state();
    wavefront_ring const inner =
        add_newborn_ring(state, make_wound_rectangle(point(10, 10), point(11, 11), corner_order::widdershins), 4);
    wavefront_ring const larger =
        add_newborn_ring(state, make_wound_rectangle(point(-1, -1), point(7, 7), corner_order::clockwise), 0);
    wavefront_ring const smaller =
        add_newborn_ring(state, make_wound_rectangle(point(1, 1), point(3, 3), corner_order::clockwise), 0);
    expect_components(
        state, {inner, larger, smaller},
        {{.outer = {12, 13, 14, 15}, .inner = {}}, {.outer = {16, 17, 18, 19}, .inner = {{8, 9, 10, 11}}}});
}

// Both outer rings have area -4 and hold (2, 2) more than the floor from their edges.
void check_first_container_on_tie()
{
    solver_state state = make_component_state();
    wavefront_ring const first =
        add_newborn_ring(state, make_wound_rectangle(point(1, 1), point(3, 3), corner_order::clockwise), 0);
    wavefront_ring const second =
        add_newborn_ring(state, make_wound_rectangle(point(1.5, 1), point(3.5, 3), corner_order::clockwise), 0);
    wavefront_ring const inner =
        add_newborn_ring(state, make_wound_rectangle(point(10, 10), point(11, 11), corner_order::widdershins), 4);
    expect_components(
        state, {first, second, inner},
        {{.outer = {8, 9, 10, 11}, .inner = {{16, 17, 18, 19}}}, {.outer = {12, 13, 14, 15}, .inner = {}}});
}

void check_witness_in_no_outer_ring()
{
    solver_state state = make_component_state();
    wavefront_ring const outer =
        add_newborn_ring(state, make_wound_rectangle(point(20, 20), point(21, 21), corner_order::clockwise), 0);
    wavefront_ring const inner =
        add_newborn_ring(state, make_wound_rectangle(point(10, 10), point(11, 11), corner_order::widdershins), 4);
    expect_components_refused(state, {outer, inner}, step_failure_kind::witness_in_no_outer_ring);
}

// Node 8 34: components in their outer rings' and corridors' order, and two inner rings in the rings' order, which is
// not the order of their ids.
void check_order_follows_rings()
{
    solver_state state = make_component_state();
    wavefront_ring const first_corridor = add_newborn_ring(state, {point(30, 30), point(31, 31)}, 0);
    wavefront_ring const far_outer =
        add_newborn_ring(state, make_wound_rectangle(point(20, 20), point(21, 21), corner_order::clockwise), 0);
    wavefront_ring const late_inner =
        add_newborn_ring(state, make_wound_rectangle(point(12, 12), point(13, 13), corner_order::widdershins), 4);
    wavefront_ring const early_inner =
        add_newborn_ring(state, make_wound_rectangle(point(10, 10), point(11, 11), corner_order::widdershins), 4);
    wavefront_ring const holding =
        add_newborn_ring(state, make_wound_rectangle(point(-1, -1), point(7, 7), corner_order::clockwise), 0);
    wavefront_ring const last_corridor = add_newborn_ring(state, {point(40, 40), point(41, 41)}, 0);
    expect_components(state, {first_corridor, early_inner, far_outer, holding, late_inner, last_corridor},
                      {{.outer = {8, 9}, .inner = {}},
                       {.outer = {10, 11, 12, 13}, .inner = {}},
                       {.outer = {22, 23, 24, 25}, .inner = {{18, 19, 20, 21}, {14, 15, 16, 17}}},
                       {.outer = {26, 27}, .inner = {}}});
}
}
