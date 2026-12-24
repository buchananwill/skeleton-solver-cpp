#include "default_floor.h"
#include "edge_queries.h"
#include "flat_rings.h"
#include "geometry_roles.h"
#include "planar_geometry.h"
#include "ring_components.h"
#include "solve_stages_checks.h"
#include "solve_stages_flat_ring_states.h"
#include "solve_stages_layer_link_states.h"
#include "solve_stages_link_states.h"
#include "solve_stages_merge_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "step_failure.h"
#include "test_registry.h"
#include "wavefront_links.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>

// closeFlatRings on upstream's hand-built rings.
namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::node_id;
using skeleton_solver::perceptual_floor_length;
using skeleton_solver::vector2;
using skeleton_solver::detail::close_flat_rings;
using skeleton_solver::detail::layer_reading;
using skeleton_solver::detail::layer_time;
using skeleton_solver::detail::newborn_ids;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_failure_kind;
using skeleton_solver::detail::wall_basis;
using skeleton_solver::detail::wavefront_ring;

// A state and the rings a layer left, in the order the closing reads them.
struct flat_layer
{
    solver_state state;
    std::vector<wavefront_ring> rings;
    layer_reading at;
};

void expect_unchanged_by_closing(flat_layer const& layer, step_failure_kind expected);
void expect_ended_where_they_stand(skeleton_solver::graph const& solved, std::vector<int> const& members);
[[nodiscard]] flat_layer make_lifted_layer(double lift);
void check_lifted_closing(double lift, double sign);
void check_ridge_closing(flat_scene scene);
[[nodiscard]] flat_scene make_ridge_scene_of_older_members();
[[nodiscard]] flat_scene make_ridge_scene_with_p_older_and_moved();
void check_seed_added_closing();
void check_one_node_closing();
void check_refused_candidate();
void check_two_member_ring();
void check_ring_with_area();
void check_accepted_ridge_parent();
void check_non_finite_node();
void check_non_finite_seed();

void add_flat_ring_close_rows()
{
    // m lifted or dropped a quarter floor off y = 2: still flat, of area -0.75 or 0.75 floors, under the bar.
    add_test("skeleton.solve_stages.flat_rings.close.flat_ring_of_negative_area",
             [] { check_lifted_closing(default_floor.value / 4, -1); });
    add_test("skeleton.solve_stages.flat_rings.close.flat_ring_of_positive_area",
             [] { check_lifted_closing(-default_floor.value / 4, 1); });
    add_test("skeleton.solve_stages.flat_rings.close.ridge_is_born_and_members_accepted_then_retired",
             [] { check_ridge_closing(make_ridge_scene()); });
    add_test("skeleton.solve_stages.flat_rings.close.node_without_a_newborn_found_at_its_seed",
             [] { check_ridge_closing(make_ridge_scene_of_older_members()); });
    add_test("skeleton.solve_stages.flat_rings.close.node_without_a_newborn_added_at_its_seed",
             [] { check_seed_added_closing(); });
    add_test("skeleton.solve_stages.flat_rings.close.ring_of_one_node_ends_each_member_where_it_stands",
             [] { check_one_node_closing(); });
    add_test("skeleton.solve_stages.flat_rings.close.no_ring_closed_where_a_later_candidate_fails",
             [] { check_refused_candidate(); });
    add_test("skeleton.solve_stages.flat_rings.close.ring_of_two_members_is_no_candidate",
             [] { check_two_member_ring(); });
    add_test("skeleton.solve_stages.flat_rings.close.ring_with_area_is_no_candidate", [] { check_ring_with_area(); });
    add_test("skeleton.solve_stages.flat_rings.close.accepted_parent_from_a_ridge",
             [] { check_accepted_ridge_parent(); });
    add_test("skeleton.solve_stages.flat_rings.close.non_finite_node_from_a_node", [] { check_non_finite_node(); });
    add_test("skeleton.solve_stages.flat_rings.close.non_finite_node_from_a_seed", [] { check_non_finite_seed(); });
}

// A refusal closes no ring: the graph, the acceptance and every ring's links are as they were.
void expect_unchanged_by_closing(flat_layer const& layer, step_failure_kind expected)
{
    solver_state state = layer.state;
    expect_failure(close_flat_rings(state, layer.rings, layer.at), expected);
    expect_same_graph_and_acceptance(state, layer.state);
    for (wavefront_ring const& ring : layer.rings)
    {
        expect_live(state, list_ids(ring.value));
    }
}

// Each member ends at its own source node and is culled.
void expect_ended_where_they_stand(skeleton_solver::graph const& solved, std::vector<int> const& members)
{
    for (int const member : members)
    {
        auto const index = static_cast<std::size_t>(member);
        EXPECT_EQ(target_of(solved, index), solved.edges[index].source.value) << "member " << member;
        EXPECT_TRUE(skeleton_solver::detail::get_interior_edge(solved, edge_id{member}).culled) << "member " << member;
    }
}

// The base ring linked as one ring with m moved by `lift` off y = 2, read as the rings among its members.
flat_layer make_lifted_layer(double lift)
{
    solver_state state = make_flat_state(make_base_walls(), make_flat_tolerances(default_floor));
    wavefront_ring const ring = add_base_members(state, {point(2, 2), point(5, 2 + lift), point(8, 2)});
    link_ring(state, list_ids(ring.value));
    std::vector<wavefront_ring> rings = skeleton_solver::detail::find_rings_among(state, ring.value);
    return flat_layer{.state = std::move(state), .rings = std::move(rings), .at = make_newborn_reading(1, ring)};
}

// The area's sign is read for no candidate: a and b end at m's node, and m ends where it stands and is culled.
void check_lifted_closing(double lift, double sign)
{
    flat_layer layer = make_lifted_layer(lift);
    std::vector<vector2> const positions{point(2, 2), point(5, 2 + lift), point(8, 2)};
    double const area = skeleton_solver::detail::compute_signed_area(positions);
    EXPECT_TRUE(area * sign > 0) << "the ring's area has the row's sign";
    std::vector<edge_id> const closed = expect_values(close_flat_rings(layer.state, layer.rings, layer.at));
    std::vector<int> closed_numbers = list_ids(closed);
    std::ranges::sort(closed_numbers);
    EXPECT_EQ(closed_numbers, (std::vector<int>{5, 6, 7}));
    skeleton_solver::graph const& solved = layer.state.graph;
    node_id const m_source = solved.edges[6].source;
    EXPECT_EQ(target_of(solved, 5), m_source.value) << "a";
    EXPECT_EQ(target_of(solved, 6), m_source.value) << "m";
    EXPECT_EQ(target_of(solved, 7), m_source.value) << "b";
    EXPECT_FALSE(solved.interior_edges[0].culled) << "a";
    EXPECT_TRUE(solved.interior_edges[1].culled) << "m";
    EXPECT_FALSE(solved.interior_edges[2].culled) << "b";
    EXPECT_EQ(solved.edges.size(), 8U) << "no ridge is born";
}

// p1, q1, q2 and p2 end at their own nodes and are culled; the ridge {T | B} runs from P's node to Q's, and no node is
// added.
void check_ridge_closing(flat_scene scene)
{
    link_ring(scene.state, list_ids(scene.ring.value));
    std::vector<wavefront_ring> const rings{scene.ring};
    std::size_t const node_count = scene.state.graph.nodes.size();
    std::vector<edge_id> const closed = expect_values(close_flat_rings(scene.state, rings, scene.at));
    EXPECT_EQ(list_ids(closed), (std::vector<int>{4, 5, 6, 7}));
    skeleton_solver::graph const& solved = scene.state.graph;
    ASSERT_EQ(solved.edges.size(), 9U);
    EXPECT_EQ(solved.nodes.size(), node_count);
    node_id const p_node = solved.edges[4].source;
    node_id const q_node = solved.edges[5].source;
    expect_ended_where_they_stand(solved, {4, 5, 6, 7});
    skeleton_solver::interior_edge const& ridge = solved.interior_edges[4];
    EXPECT_EQ(ridge.edge_id.value, 8);
    EXPECT_EQ(ridge.clockwise_parent.value.value, 0);
    EXPECT_EQ(ridge.widdershins_parent.value.value, 1);
    EXPECT_FALSE(ridge.culled);
    EXPECT_EQ(solved.edges[8].source, p_node);
    EXPECT_EQ(target_of(solved, 8), q_node.value);
    for (int const id : {4, 5, 6, 7, 8})
    {
        EXPECT_TRUE(scene.state.accepted[static_cast<std::size_t>(id)]) << "edge " << id << " accepted";
    }
    expect_retired(scene.state, {4, 5, 6, 7});
}

// No member newborn: each older member, running along its clockwise wall, stands at its source, so each seed finds its
// source node.
flat_scene make_ridge_scene_of_older_members()
{
    flat_scene scene = make_ridge_scene();
    return flat_scene{.state = std::move(scene.state),
                      .ring = scene.ring,
                      .at = layer_reading{.time = layer_time{1}, .newborn = newborn_ids{}}};
}

// q1 and q2 are newborn at Q (8, 2). p1 {T | W1} and p2 {W1 | B} are older, each born on its clockwise wall at time 0,
// from (2, 3) and (1, 2), and each at (2, 2) at time 1, where no node stands.
flat_scene make_ridge_scene_with_p_older_and_moved()
{
    solver_state state = make_flat_state({make_front_wall(point(0, 2), wall_basis{make_east()}),
                                          make_front_wall(point(10, 2), wall_basis{make_west()}),
                                          make_front_wall(point(2, 0), wall_basis{make_north()}),
                                          make_front_wall(point(8, 0), wall_basis{make_south()})},
                                         make_flat_tolerances(default_floor));
    node_id const p1_source = add_hand_node(state.graph, point(2, 3));
    node_id const p2_source = add_hand_node(state.graph, point(1, 2));
    edge_id const p1 =
        add_hand_bisector(state, hand_bisector{.source = p1_source,
                                               .clockwise_parent = skeleton_solver::clockwise_parent_id{edge_id{0}},
                                               .widdershins_parent = skeleton_solver::widdershins_parent_id{edge_id{2}},
                                               .basis = point(0, -1)});
    edge_id const q1 = add_flat_member(state, point(8, 2), clockwise_parent_number{3}, widdershins_parent_number{0});
    edge_id const q2 = add_flat_member(state, point(8, 2), clockwise_parent_number{1}, widdershins_parent_number{3});
    edge_id const p2 =
        add_hand_bisector(state, hand_bisector{.source = p2_source,
                                               .clockwise_parent = skeleton_solver::clockwise_parent_id{edge_id{2}},
                                               .widdershins_parent = skeleton_solver::widdershins_parent_id{edge_id{1}},
                                               .basis = point(1, 0)});
    return flat_scene{.state = std::move(state),
                      .ring = wavefront_ring{{p1, q1, q2, p2}},
                      .at = layer_reading{.time = layer_time{1}, .newborn = newborn_ids{{q1, q2}}}};
}

// P's node, with no newborn member, is added at its seed, and p1 and p2 end there, away from their sources, unculled;
// Q's is q1's source, where q1 and q2 are culled. The ridge runs from the added node to Q's.
void check_seed_added_closing()
{
    flat_scene scene = make_ridge_scene_with_p_older_and_moved();
    link_ring(scene.state, list_ids(scene.ring.value));
    std::vector<wavefront_ring> const rings{scene.ring};
    std::size_t const added_node = scene.state.graph.nodes.size();
    std::vector<edge_id> const closed = expect_values(close_flat_rings(scene.state, rings, scene.at));
    EXPECT_EQ(list_ids(closed), (std::vector<int>{4, 5, 6, 7}));
    skeleton_solver::graph const& solved = scene.state.graph;
    ASSERT_EQ(solved.nodes.size(), added_node + 1);
    ASSERT_EQ(solved.edges.size(), 9U);
    expect_same_vector(solved.nodes[added_node].position, point(2, 2), "the added node");
    int const added_number = static_cast<int>(added_node);
    EXPECT_EQ(target_of(solved, 4), added_number) << "p1";
    EXPECT_EQ(target_of(solved, 7), added_number) << "p2";
    EXPECT_FALSE(skeleton_solver::detail::get_interior_edge(solved, edge_id{4}).culled) << "p1";
    EXPECT_FALSE(skeleton_solver::detail::get_interior_edge(solved, edge_id{7}).culled) << "p2";
    expect_ended_where_they_stand(solved, {5, 6});
    EXPECT_EQ(solved.edges[8].source.value, added_number) << "the ridge's source";
    EXPECT_EQ(target_of(solved, 8), solved.edges[5].source.value) << "the ridge's target";
    expect_retired(scene.state, {4, 5, 6, 7});
}

// A ring of one node has no stretch: every member ends at the one node, its own source, and is culled, level or not,
// and nothing is born.
void check_one_node_closing()
{
    flat_scene scene = make_one_node_scene();
    link_ring(scene.state, list_ids(scene.ring.value));
    std::vector<wavefront_ring> const rings{scene.ring};
    std::size_t const node_count = scene.state.graph.nodes.size();
    std::vector<edge_id> const closed = expect_values(close_flat_rings(scene.state, rings, scene.at));
    EXPECT_EQ(list_ids(closed), (std::vector<int>{8, 9, 10}));
    skeleton_solver::graph const& solved = scene.state.graph;
    EXPECT_EQ(solved.nodes.size(), node_count);
    EXPECT_EQ(solved.edges.size(), 11U) << "no ridge is born";
    expect_ended_where_they_stand(solved, {8, 9, 10});
    for (int const id : {8, 9, 10})
    {
        EXPECT_TRUE(scene.state.accepted[static_cast<std::size_t>(id)]) << "edge " << id << " accepted";
    }
    expect_retired(scene.state, {8, 9, 10});
}

// The base ring passes, then a ring with a and b swapped fails against its wall and one of 3-floor stretches under
// the bar; the first failure is named and the base ring is not closed.
void check_refused_candidate()
{
    solver_state state = make_flat_state(make_base_walls(), make_flat_tolerances(default_floor));
    double const short_step = 3 * default_floor.value;
    std::vector<wavefront_ring> rings{
        add_base_members(state, {point(2, 2), point(5, 2), point(8, 2)}),
        add_base_members(state, {point(8, 2), point(5, 2), point(2, 2)}),
        add_base_members(state, {point(20, 2), point(20 + short_step, 2), point(20 + 2 * short_step, 2)})};
    std::vector<edge_id> newborn;
    for (wavefront_ring const& ring : rings)
    {
        link_ring(state, list_ids(ring.value));
        newborn.insert(newborn.end(), ring.value.begin(), ring.value.end());
    }
    flat_layer const layer{.state = std::move(state),
                           .rings = std::move(rings),
                           .at = layer_reading{.time = layer_time{1}, .newborn = newborn_ids{std::move(newborn)}}};
    expect_unchanged_by_closing(layer, step_failure_kind::flat_segment_against_wall);
}

// a and b alone would fail, b running along no stretch of its parents, but a ring of two is never tested.
void check_two_member_ring()
{
    flat_scene scene = make_base_line();
    wavefront_ring const pair{{scene.ring.value[0], scene.ring.value[2]}};
    link_ring(scene.state, list_ids(pair.value));
    solver_state const before = scene.state;
    std::vector<wavefront_ring> const rings{pair};
    EXPECT_TRUE(expect_values(close_flat_rings(scene.state, rings, scene.at)).empty());
    expect_same_graph_and_acceptance(scene.state, before);
    expect_live(scene.state, list_ids(pair.value));
}

// The triangle P (0, 0), Q (0, 4), R (4, 0), of area 8, is no candidate.
void check_ring_with_area()
{
    solver_state state = make_flat_state({make_front_wall(point(0, 0), wall_basis{make_north()}),
                                          make_front_wall(point(0, 4), wall_basis{point(1, -1)}),
                                          make_front_wall(point(4, 0), wall_basis{make_west()})},
                                         make_flat_tolerances(default_floor));
    wavefront_ring const ring = add_walk(state, {{.at = point(0, 0), .clockwise = clockwise_parent_number{0}},
                                                 {.at = point(0, 4), .clockwise = clockwise_parent_number{1}},
                                                 {.at = point(4, 0), .clockwise = clockwise_parent_number{2}}});
    link_ring(state, list_ids(ring.value));
    solver_state const before = state;
    std::vector<wavefront_ring> const rings{ring};
    EXPECT_TRUE(expect_values(close_flat_rings(state, rings, make_newborn_reading(1, ring))).empty());
    expect_same_graph_and_acceptance(state, before);
    expect_live(state, list_ids(ring.value));
}

// The ridge's wall T is accepted, so its birth fails once the members have ended where they stand and been culled:
// no ridge is born, nothing is accepted and no member is retired.
void check_accepted_ridge_parent()
{
    flat_scene scene = make_ridge_scene();
    link_ring(scene.state, list_ids(scene.ring.value));
    accept_hand_edge(scene.state, edge_id{0});
    std::vector<bool> const accepted_before = scene.state.accepted;
    std::vector<wavefront_ring> const rings{scene.ring};
    expect_failure(close_flat_rings(scene.state, rings, scene.at), step_failure_kind::accepted_parent);
    skeleton_solver::graph const& solved = scene.state.graph;
    EXPECT_EQ(solved.edges.size(), 8U) << "no ridge is born";
    expect_ended_where_they_stand(solved, {4, 5, 6, 7});
    EXPECT_EQ(scene.state.accepted, accepted_before) << "nothing is accepted";
    expect_live(scene.state, list_ids(scene.ring.value));
}

// At an infinite floor the newborn member x at (inf, 2) and the two finite ones fall in one node, x's source, and
// ending x, the first member, there finds no finite node before anything changes. At any finite floor every node of a
// flat ring is finite.
void check_non_finite_node()
{
    solver_state state =
        make_flat_state(make_base_walls(), make_flat_tolerances(perceptual_floor_length{positive_infinity}));
    node_id const distant = add_hand_node(state.graph, point(positive_infinity, 2));
    wavefront_ring const ring{
        {add_flat_member(state, distant, clockwise_parent_number{base_t1}, widdershins_parent_number{base_b}),
         add_flat_member(state, point(5, 2), clockwise_parent_number{base_b}, widdershins_parent_number{base_t2}),
         add_flat_member(state, point(8, 2), clockwise_parent_number{base_t2}, widdershins_parent_number{base_t1})}};
    link_ring(state, list_ids(ring.value));
    flat_layer const layer{.state = std::move(state), .rings = {ring}, .at = make_newborn_reading(1, ring)};
    expect_unchanged_by_closing(layer, step_failure_kind::non_finite_node);
}

// The same at an infinite floor with no member newborn and none level, on walls each perpendicular to the next: x,
// which stands where its source does, at (inf, 2), seeds the one node, and placing a node at that seed fails.
void check_non_finite_seed()
{
    solver_state state = make_ridge_state(make_flat_tolerances(perceptual_floor_length{positive_infinity}));
    node_id const distant = add_hand_node(state.graph, point(positive_infinity, 2));
    wavefront_ring const ring{
        {add_flat_member(state, distant, clockwise_parent_number{0}, widdershins_parent_number{2}),
         add_flat_member(state, point(5, 2), clockwise_parent_number{3}, widdershins_parent_number{0}),
         add_flat_member(state, point(8, 2), clockwise_parent_number{1}, widdershins_parent_number{3})}};
    link_ring(state, list_ids(ring.value));
    flat_layer const layer{.state = std::move(state),
                           .rings = {ring},
                           .at = layer_reading{.time = layer_time{1}, .newborn = newborn_ids{}}};
    expect_unchanged_by_closing(layer, step_failure_kind::non_finite_node);
}
}
