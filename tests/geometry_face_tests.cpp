#include "exterior_graph.h"
#include "geometry_rows.h"
#include "geometry_scenes.h"
#include "skeleton_faces.h"
#include "solve_stages_checks.h"
#include "test_registry.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/geometry_error.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

// The faces are written out by hand: each node of a parentage walk is the far end of the one face edge there, or of the
// smallest counter-clockwise turn where several leave, and each node of a geometric walk the neighbour after the
// arrival in angular order.
namespace skeleton_solver_tests::detail
{
using skeleton_solver::clockwise_parent_id;
using skeleton_solver::edge_id;
using skeleton_solver::exterior_id;
using skeleton_solver::geometry_error_kind;
using skeleton_solver::graph;
using skeleton_solver::node_id;
using skeleton_solver::vector2;
using skeleton_solver::widdershins_parent_id;
using skeleton_solver::detail::face_trace;

inline constexpr std::string_view face_prefix = "skeleton.geometry.stages.faces.";

// An interior edge that reaches its target, between two parent walls.
struct face_arc
{
    node_id source;
    node_id target;
    clockwise_parent_id clockwise_parent;
    widdershins_parent_id widdershins_parent;
};

struct face_row
{
    std::string_view name;
    graph scene;
    exterior_id wall;
    face_trace expected;
};

edge_id add_unreached_arc(graph& scene, node_id source, clockwise_parent_id clockwise,
                          widdershins_parent_id widdershins);
void add_face_arc(graph& scene, face_arc arc);
[[nodiscard]] graph add_face_arcs(graph scene, std::vector<face_arc> const& arcs);
[[nodiscard]] graph make_square_face_scene(std::vector<face_arc> const& arcs);
[[nodiscard]] std::vector<face_arc> make_square_spokes();
[[nodiscard]] graph make_square_spur_scene(vector2 spur_end);
[[nodiscard]] graph make_square_spur_scene_with_unbounding_edges();
[[nodiscard]] graph make_lower_square_turn_scene(vector2 spur_end);
[[nodiscard]] graph make_l_face_scene();
[[nodiscard]] graph make_two_wall_scene(std::vector<vector2> const& positions,
                                        std::vector<std::array<int, 2>> const& ends);
[[nodiscard]] std::vector<vector2> make_coincident_positions(int count);
[[nodiscard]] face_trace make_face(std::vector<int> const& nodes);
[[nodiscard]] std::vector<int> list_face_nodes(std::vector<node_id> const& face);
[[nodiscard]] std::vector<face_row> make_square_face_rows();
[[nodiscard]] std::vector<face_row> make_l_face_rows();
[[nodiscard]] std::vector<face_row> make_choice_face_rows();
[[nodiscard]] std::vector<face_row> make_fallback_face_rows();
[[nodiscard]] std::vector<face_row> make_bound_face_rows();
void expect_face_trace(face_trace const& traced, face_trace const& expected);
void add_face_row(face_row const& row);

void add_face_rows()
{
    for (auto const& rows : {make_square_face_rows(), make_l_face_rows(), make_choice_face_rows(),
                             make_fallback_face_rows(), make_bound_face_rows()})
    {
        for (auto const& row : rows)
        {
            add_face_row(row);
        }
    }
}

// An interior edge the solver never terminated, so without a target.
edge_id add_unreached_arc(graph& scene, node_id source, clockwise_parent_id clockwise,
                          widdershins_parent_id widdershins)
{
    edge_id const id{static_cast<int>(scene.edges.size())};
    scene.edges.push_back(skeleton_solver::edge{.source = source, .target = std::nullopt, .basis = point(0, 0)});
    scene.interior_edges.push_back(skeleton_solver::interior_edge{.edge_id = id,
                                                                  .clockwise_parent = clockwise,
                                                                  .widdershins_parent = widdershins,
                                                                  .length = skeleton_solver::length{1},
                                                                  .max_offset = std::nullopt,
                                                                  .culled = false});
    return id;
}

void add_face_arc(graph& scene, face_arc arc)
{
    edge_id const id = add_unreached_arc(scene, arc.source, arc.clockwise_parent, arc.widdershins_parent);
    connect_hand_edge(scene, id, arc.target);
}

graph add_face_arcs(graph scene, std::vector<face_arc> const& arcs)
{
    for (auto const& arc : arcs)
    {
        add_face_arc(scene, arc);
    }
    return scene;
}

// The square (0, 0), (0, 2), (2, 2), (2, 0) with its centre (1, 1) as node 4.
graph make_square_face_scene(std::vector<face_arc> const& arcs)
{
    graph scene = make_exterior_square_graph();
    add_hand_node(scene, point(1, 1));
    return add_face_arcs(std::move(scene), arcs);
}

// Edges 4 to 7: from corner i to the centre, between walls i and i - 1, as the square's skeleton has them.
std::vector<face_arc> make_square_spokes()
{
    return {face_arc{.source = node_id{0},
                     .target = node_id{4},
                     .clockwise_parent = clockwise_parent_id{edge_id{0}},
                     .widdershins_parent = widdershins_parent_id{edge_id{3}}},
            face_arc{.source = node_id{1},
                     .target = node_id{4},
                     .clockwise_parent = clockwise_parent_id{edge_id{1}},
                     .widdershins_parent = widdershins_parent_id{edge_id{0}}},
            face_arc{.source = node_id{2},
                     .target = node_id{4},
                     .clockwise_parent = clockwise_parent_id{edge_id{2}},
                     .widdershins_parent = widdershins_parent_id{edge_id{1}}},
            face_arc{.source = node_id{3},
                     .target = node_id{4},
                     .clockwise_parent = clockwise_parent_id{edge_id{3}},
                     .widdershins_parent = widdershins_parent_id{edge_id{2}}}};
}

// The square's skeleton with edge 8 from the centre to node 5 at `spur_end`, naming wall 0.
graph make_square_spur_scene(vector2 spur_end)
{
    graph scene = make_square_face_scene(make_square_spokes());
    node_id const spur = add_hand_node(scene, spur_end);
    add_face_arc(scene, face_arc{.source = node_id{4},
                                 .target = spur,
                                 .clockwise_parent = clockwise_parent_id{edge_id{0}},
                                 .widdershins_parent = widdershins_parent_id{edge_id{3}}});
    return scene;
}

// The spur to (0.5, 1) with a self-loop at its end and an edge from its end without a target, both naming wall 0.
graph make_square_spur_scene_with_unbounding_edges()
{
    graph scene = make_square_spur_scene(point(0.5, 1));
    add_face_arc(scene, face_arc{.source = node_id{5},
                                 .target = node_id{5},
                                 .clockwise_parent = clockwise_parent_id{edge_id{0}},
                                 .widdershins_parent = widdershins_parent_id{edge_id{3}}});
    add_unreached_arc(scene, node_id{5}, clockwise_parent_id{edge_id{0}}, widdershins_parent_id{edge_id{3}});
    return scene;
}

// The square (0, 0), (2, 0), (2, -2), (0, -2) with its centre (1, -1) as node 4, its spokes as the square's, and edge 8
// from node 1 to node 5 at `spur_end`, naming wall 0, so that the walk arrives at node 1 along the line y = 0.
graph make_lower_square_turn_scene(vector2 spur_end)
{
    graph scene = skeleton_solver::detail::make_exterior_graph(
        make_boundary({point(0, 0), point(2, 0), point(2, -2), point(0, -2)}, {{.start = exterior_id{0}, .count = 4}}));
    add_hand_node(scene, point(1, -1));
    node_id const spur = add_hand_node(scene, spur_end);
    scene = add_face_arcs(std::move(scene), make_square_spokes());
    add_face_arc(scene, face_arc{.source = node_id{1},
                                 .target = spur,
                                 .clockwise_parent = clockwise_parent_id{edge_id{0}},
                                 .widdershins_parent = widdershins_parent_id{edge_id{3}}});
    return scene;
}

// The L (0, 0), (0, 4), (2, 4), (2, 2), (4, 2), (4, 0), whose arms meet at (1, 1) with its reflex corner's bisector:
// nodes 6 (1, 3), 7 (3, 1) and 8 (1, 1), edges 6 to 11 from the corners and the ridges 12 and 13.
graph make_l_face_scene()
{
    graph scene = skeleton_solver::detail::make_exterior_graph(make_l_boundary());
    node_id const upper = add_hand_node(scene, point(1, 3));
    node_id const right = add_hand_node(scene, point(3, 1));
    node_id const meeting = add_hand_node(scene, point(1, 1));
    return add_face_arcs(std::move(scene), {face_arc{.source = node_id{0},
                                                     .target = meeting,
                                                     .clockwise_parent = clockwise_parent_id{edge_id{0}},
                                                     .widdershins_parent = widdershins_parent_id{edge_id{5}}},
                                            face_arc{.source = node_id{1},
                                                     .target = upper,
                                                     .clockwise_parent = clockwise_parent_id{edge_id{1}},
                                                     .widdershins_parent = widdershins_parent_id{edge_id{0}}},
                                            face_arc{.source = node_id{2},
                                                     .target = upper,
                                                     .clockwise_parent = clockwise_parent_id{edge_id{2}},
                                                     .widdershins_parent = widdershins_parent_id{edge_id{1}}},
                                            face_arc{.source = node_id{3},
                                                     .target = meeting,
                                                     .clockwise_parent = clockwise_parent_id{edge_id{3}},
                                                     .widdershins_parent = widdershins_parent_id{edge_id{2}}},
                                            face_arc{.source = node_id{4},
                                                     .target = right,
                                                     .clockwise_parent = clockwise_parent_id{edge_id{4}},
                                                     .widdershins_parent = widdershins_parent_id{edge_id{3}}},
                                            face_arc{.source = node_id{5},
                                                     .target = right,
                                                     .clockwise_parent = clockwise_parent_id{edge_id{5}},
                                                     .widdershins_parent = widdershins_parent_id{edge_id{4}}},
                                            face_arc{.source = upper,
                                                     .target = meeting,
                                                     .clockwise_parent = clockwise_parent_id{edge_id{2}},
                                                     .widdershins_parent = widdershins_parent_id{edge_id{0}}},
                                            face_arc{.source = right,
                                                     .target = meeting,
                                                     .clockwise_parent = clockwise_parent_id{edge_id{5}},
                                                     .widdershins_parent = widdershins_parent_id{edge_id{3}}}});
}

// Walls 0 (node 0 to node 1) and 1 (node 1 to node 0), nodes at `positions`, and an edge naming wall 0 for each of
// `ends`, in order.
graph make_two_wall_scene(std::vector<vector2> const& positions, std::vector<std::array<int, 2>> const& ends)
{
    graph scene{.nodes = {},
                .edges = {},
                .interior_edges = {},
                .exterior_weights = {1, 1},
                .loops = {{.start = exterior_id{0}, .count = 2}},
                .num_exterior_nodes = 2};
    for (auto const& position : positions)
    {
        add_hand_node(scene, position);
    }
    for (int wall = 0; wall < 2; ++wall)
    {
        scene.edges.push_back(
            skeleton_solver::edge{.source = node_id{wall}, .target = std::nullopt, .basis = point(0, 0)});
        connect_hand_edge(scene, edge_id{wall}, node_id{1 - wall});
    }
    for (auto const& joined : ends)
    {
        add_face_arc(scene, face_arc{.source = node_id{joined[0]},
                                     .target = node_id{joined[1]},
                                     .clockwise_parent = clockwise_parent_id{edge_id{0}},
                                     .widdershins_parent = widdershins_parent_id{edge_id{1}}});
    }
    return scene;
}

// Nodes that all lie at the origin, where every angle ties, so each node keeps its neighbours in insertion order.
std::vector<vector2> make_coincident_positions(int count)
{
    return std::vector<vector2>(static_cast<std::size_t>(count), point(0, 0));
}

face_trace make_face(std::vector<int> const& nodes)
{
    std::vector<node_id> face;
    std::ranges::transform(nodes, std::back_inserter(face), [](int node) { return node_id{node}; });
    return face;
}

std::vector<int> list_face_nodes(std::vector<node_id> const& face)
{
    std::vector<int> listed;
    std::ranges::transform(face, std::back_inserter(listed), [](node_id node) { return node.value; });
    return listed;
}

std::vector<face_row> make_square_face_rows()
{
    graph const scene = make_square_face_scene(make_square_spokes());
    return {
        {.name = "square.wall_0", .scene = scene, .wall = exterior_id{0}, .expected = make_face({0, 1, 4})},
        {.name = "square.wall_1", .scene = scene, .wall = exterior_id{1}, .expected = make_face({1, 2, 4})},
        {.name = "square.wall_2", .scene = scene, .wall = exterior_id{2}, .expected = make_face({2, 3, 4})},
        {.name = "square.wall_3", .scene = scene, .wall = exterior_id{3}, .expected = make_face({3, 0, 4})},
    };
}

std::vector<face_row> make_l_face_rows()
{
    graph const scene = make_l_face_scene();
    return {
        {.name = "l.wall_0", .scene = scene, .wall = exterior_id{0}, .expected = make_face({0, 1, 6, 8})},
        {.name = "l.wall_1", .scene = scene, .wall = exterior_id{1}, .expected = make_face({1, 2, 6})},
        {.name = "l.wall_2", .scene = scene, .wall = exterior_id{2}, .expected = make_face({2, 3, 8, 6})},
        {.name = "l.wall_3", .scene = scene, .wall = exterior_id{3}, .expected = make_face({3, 4, 7, 8})},
        {.name = "l.wall_4", .scene = scene, .wall = exterior_id{4}, .expected = make_face({4, 5, 7})},
        {.name = "l.wall_5", .scene = scene, .wall = exterior_id{5}, .expected = make_face({5, 0, 8, 7})},
    };
}

// Arrived at the centre from node 1 at 3 pi / 4, the spur to (0.5, 1) turns pi / 4 and the spoke to node 0 pi / 2, and
// a spur to (0.5, 0.5) turns as far as that spoke; arrived at the lower square's node 1 from node 0 at pi, the spoke
// turns pi / 4 and a spur along y = 0 turns 0, or -2 pi where its y is -0, which the raise takes to 2 pi.
std::vector<face_row> make_choice_face_rows()
{
    return {
        {.name = "smallest_turn_then_turn_back",
         .scene = make_square_spur_scene(point(0.5, 1)),
         .wall = exterior_id{0},
         .expected = make_face({0, 1, 4, 5, 4})},
        {.name = "equal_turns_keep_first",
         .scene = make_square_spur_scene(point(0.5, 0.5)),
         .wall = exterior_id{0},
         .expected = make_face({0, 1, 4})},
        {.name = "zero_turn_raised_to_full_turn",
         .scene = make_lower_square_turn_scene(point(1, 0)),
         .wall = exterior_id{0},
         .expected = make_face({0, 1, 4})},
        {.name = "minus_two_pi_turn_raised_twice",
         .scene = make_lower_square_turn_scene(point(1, -0.0)),
         .wall = exterior_id{0},
         .expected = make_face({0, 1, 4})},
        {.name = "unreached_edge_and_self_loop_bound_nothing",
         .scene = make_square_spur_scene_with_unbounding_edges(),
         .wall = exterior_id{0},
         .expected = make_face({0, 1, 4, 5, 4})},
    };
}

// Wall 0's parentage names edges 5, 6 and 7 alone and wall 2's edges 4, 5 and 7 alone, so each walk turns about the
// centre without returning and the geometric walk gives the square's face, with no neighbour from a self-loop at the
// centre or an edge without a target.
std::vector<face_row> make_fallback_face_rows()
{
    std::vector<face_arc> const looping_parents{
        face_arc{.source = node_id{0},
                 .target = node_id{4},
                 .clockwise_parent = clockwise_parent_id{edge_id{3}},
                 .widdershins_parent = widdershins_parent_id{edge_id{2}}},
        face_arc{.source = node_id{1},
                 .target = node_id{4},
                 .clockwise_parent = clockwise_parent_id{edge_id{1}},
                 .widdershins_parent = widdershins_parent_id{edge_id{0}}},
        face_arc{.source = node_id{2},
                 .target = node_id{4},
                 .clockwise_parent = clockwise_parent_id{edge_id{0}},
                 .widdershins_parent = widdershins_parent_id{edge_id{1}}},
        face_arc{.source = node_id{3},
                 .target = node_id{4},
                 .clockwise_parent = clockwise_parent_id{edge_id{0}},
                 .widdershins_parent = widdershins_parent_id{edge_id{2}}},
    };
    std::vector<face_arc> const looping_parents_with_self_loop{
        face_arc{.source = node_id{0},
                 .target = node_id{4},
                 .clockwise_parent = clockwise_parent_id{edge_id{2}},
                 .widdershins_parent = widdershins_parent_id{edge_id{1}}},
        face_arc{.source = node_id{1},
                 .target = node_id{4},
                 .clockwise_parent = clockwise_parent_id{edge_id{2}},
                 .widdershins_parent = widdershins_parent_id{edge_id{0}}},
        face_arc{.source = node_id{2},
                 .target = node_id{4},
                 .clockwise_parent = clockwise_parent_id{edge_id{1}},
                 .widdershins_parent = widdershins_parent_id{edge_id{0}}},
        face_arc{.source = node_id{3},
                 .target = node_id{4},
                 .clockwise_parent = clockwise_parent_id{edge_id{3}},
                 .widdershins_parent = widdershins_parent_id{edge_id{2}}},
        face_arc{.source = node_id{4},
                 .target = node_id{4},
                 .clockwise_parent = clockwise_parent_id{edge_id{0}},
                 .widdershins_parent = widdershins_parent_id{edge_id{1}}},
    };
    graph unbounding = make_square_face_scene(looping_parents_with_self_loop);
    add_unreached_arc(unbounding, node_id{4}, clockwise_parent_id{edge_id{0}}, widdershins_parent_id{edge_id{1}});
    return {
        {.name = "fallback.parentage_past_bound_walks_geometry",
         .scene = make_square_face_scene(looping_parents),
         .wall = exterior_id{0},
         .expected = make_face({0, 1, 4})},
        {.name = "fallback.adjacency_skips_unreached_edge_and_self_loop",
         .scene = unbounding,
         .wall = exterior_id{2},
         .expected = make_face({2, 3, 4})},
    };
}

// Seven nodes bound each walk at 2 * 7 + 8 = 22: the placed scenes' parentage walks close at 22 and 23 nodes, the
// second falling back to a geometric walk that passes the bound, and the coincident scenes' geometric walks, which
// parentage never starts as node 0 has no interior edge, close at 22 and 23.
std::vector<face_row> make_bound_face_rows()
{
    return {
        {.name = "fallback.parentage_at_bound_closes",
         .scene = make_two_wall_scene(
             {point(3, 4), point(6, 3), point(0, 4), point(5, 6), point(1, 6), point(4, 2), point(1, 0)}, {{4, 5},
                                                                                                           {1, 2},
                                                                                                           {1, 3},
                                                                                                           {2, 5},
                                                                                                           {3, 6},
                                                                                                           {1, 5},
                                                                                                           {3, 4},
                                                                                                           {2, 6},
                                                                                                           {2, 4},
                                                                                                           {5, 6},
                                                                                                           {3, 5},
                                                                                                           {1, 4},
                                                                                                           {4, 6},
                                                                                                           {2, 3},
                                                                                                           {5, 0}}),
         .wall = exterior_id{0},
         .expected = make_face({0, 1, 2, 3, 6, 4, 5, 2, 1, 5, 3, 1, 4, 3, 2, 4, 6, 2, 5, 6, 3, 5})},
        {.name = "fallback.parentage_one_past_bound_falls_back",
         .scene = make_two_wall_scene(
             {point(1, 1), point(0, 5), point(6, 0), point(0, 4), point(5, 6), point(5, 2), point(1, 0)}, {{1, 6},
                                                                                                           {4, 6},
                                                                                                           {1, 3},
                                                                                                           {1, 2},
                                                                                                           {5, 6},
                                                                                                           {1, 4},
                                                                                                           {3, 5},
                                                                                                           {4, 5},
                                                                                                           {2, 3},
                                                                                                           {2, 6},
                                                                                                           {3, 4},
                                                                                                           {3, 6},
                                                                                                           {2, 5},
                                                                                                           {6, 0},
                                                                                                           {1, 5}}),
         .wall = exterior_id{0},
         .expected = geometry_error_kind::untraceable_face},
        {.name = "fallback.walk_at_bound_closes",
         .scene = make_two_wall_scene(make_coincident_positions(7), {{2, 5},
                                                                     {4, 5},
                                                                     {3, 5},
                                                                     {1, 2},
                                                                     {1, 4},
                                                                     {1, 5},
                                                                     {2, 3},
                                                                     {3, 4},
                                                                     {1, 6},
                                                                     {2, 6},
                                                                     {5, 6},
                                                                     {2, 4},
                                                                     {1, 3},
                                                                     {4, 6},
                                                                     {3, 6}}),
         .wall = exterior_id{0},
         .expected = make_face({0, 1, 2, 3, 4, 2, 5, 4, 1, 5, 6, 4, 5, 3, 2, 6, 5, 2, 1, 4, 3, 1})},
        {.name = "fallback.walk_past_bound_untraceable",
         .scene = make_two_wall_scene(make_coincident_positions(7), {{3, 4},
                                                                     {1, 6},
                                                                     {1, 3},
                                                                     {1, 4},
                                                                     {1, 2},
                                                                     {3, 5},
                                                                     {3, 6},
                                                                     {4, 5},
                                                                     {2, 6},
                                                                     {2, 3},
                                                                     {5, 6},
                                                                     {2, 4},
                                                                     {1, 5},
                                                                     {4, 6},
                                                                     {2, 5}}),
         .wall = exterior_id{0},
         .expected = geometry_error_kind::untraceable_face},
    };
}

void expect_face_trace(face_trace const& traced, face_trace const& expected)
{
    ASSERT_EQ(traced.index(), expected.index()) << "a face where an error was expected, or an error where a face was";
    if (std::holds_alternative<geometry_error_kind>(expected))
    {
        EXPECT_EQ(static_cast<int>(std::get<geometry_error_kind>(traced)),
                  static_cast<int>(std::get<geometry_error_kind>(expected)));
        return;
    }
    EXPECT_EQ(list_face_nodes(std::get<std::vector<node_id>>(traced)),
              list_face_nodes(std::get<std::vector<node_id>>(expected)));
}

void add_face_row(face_row const& row)
{
    add_test(std::string{face_prefix} + std::string{row.name},
             [row] { expect_face_trace(skeleton_solver::detail::trace_face(row.scene, row.wall), row.expected); });
}
}
