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

[[nodiscard]] clockwise_parent_id to_clockwise_parent(int wall);
[[nodiscard]] widdershins_parent_id to_widdershins_parent(int wall);
[[nodiscard]] face_arc make_face_arc(node_id source, node_id target, clockwise_parent_id clockwise,
                                     widdershins_parent_id widdershins);
void add_face_arc(graph& scene, face_arc arc);
[[nodiscard]] graph add_face_arcs(graph scene, std::vector<face_arc> const& arcs);
[[nodiscard]] graph make_square_face_scene(std::vector<face_arc> const& arcs);
[[nodiscard]] std::vector<face_arc> make_square_spokes();
[[nodiscard]] graph make_square_spur_scene(vector2 spur_end);
[[nodiscard]] graph make_l_face_scene();
[[nodiscard]] graph make_coincident_five_clique_scene();
[[nodiscard]] face_trace make_face(std::vector<int> const& nodes);
[[nodiscard]] std::vector<int> list_face_nodes(std::vector<node_id> const& face);
[[nodiscard]] std::vector<face_row> make_square_face_rows();
[[nodiscard]] std::vector<face_row> make_l_face_rows();
[[nodiscard]] std::vector<face_row> make_choice_face_rows();
[[nodiscard]] std::vector<face_row> make_fallback_face_rows();
void expect_face_trace(face_trace const& traced, face_trace const& expected);
void add_face_row(face_row const& row);

void add_face_rows()
{
    for (auto const& rows :
         {make_square_face_rows(), make_l_face_rows(), make_choice_face_rows(), make_fallback_face_rows()})
    {
        for (auto const& row : rows)
        {
            add_face_row(row);
        }
    }
}

clockwise_parent_id to_clockwise_parent(int wall)
{
    return clockwise_parent_id{edge_id{wall}};
}

widdershins_parent_id to_widdershins_parent(int wall)
{
    return widdershins_parent_id{edge_id{wall}};
}

face_arc make_face_arc(node_id source, node_id target, clockwise_parent_id clockwise, widdershins_parent_id widdershins)
{
    return face_arc{
        .source = source, .target = target, .clockwise_parent = clockwise, .widdershins_parent = widdershins};
}

void add_face_arc(graph& scene, face_arc arc)
{
    edge_id const id{static_cast<int>(scene.edges.size())};
    scene.edges.push_back(skeleton_solver::edge{.source = arc.source, .target = std::nullopt, .basis = point(0, 0)});
    scene.interior_edges.push_back(skeleton_solver::interior_edge{.edge_id = id,
                                                                  .clockwise_parent = arc.clockwise_parent,
                                                                  .widdershins_parent = arc.widdershins_parent,
                                                                  .length = skeleton_solver::length{1},
                                                                  .max_offset = std::nullopt,
                                                                  .culled = false});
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
    return {make_face_arc(node_id{0}, node_id{4}, to_clockwise_parent(0), to_widdershins_parent(3)),
            make_face_arc(node_id{1}, node_id{4}, to_clockwise_parent(1), to_widdershins_parent(0)),
            make_face_arc(node_id{2}, node_id{4}, to_clockwise_parent(2), to_widdershins_parent(1)),
            make_face_arc(node_id{3}, node_id{4}, to_clockwise_parent(3), to_widdershins_parent(2))};
}

// The square's skeleton with edge 8 from the centre to node 5 at `spur_end`, naming wall 0.
graph make_square_spur_scene(vector2 spur_end)
{
    graph scene = make_square_face_scene(make_square_spokes());
    node_id const spur = add_hand_node(scene, spur_end);
    add_face_arc(scene, make_face_arc(node_id{4}, spur, to_clockwise_parent(0), to_widdershins_parent(3)));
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
    return add_face_arcs(std::move(scene),
                         {make_face_arc(node_id{0}, meeting, to_clockwise_parent(0), to_widdershins_parent(5)),
                          make_face_arc(node_id{1}, upper, to_clockwise_parent(1), to_widdershins_parent(0)),
                          make_face_arc(node_id{2}, upper, to_clockwise_parent(2), to_widdershins_parent(1)),
                          make_face_arc(node_id{3}, meeting, to_clockwise_parent(3), to_widdershins_parent(2)),
                          make_face_arc(node_id{4}, right, to_clockwise_parent(4), to_widdershins_parent(3)),
                          make_face_arc(node_id{5}, right, to_clockwise_parent(5), to_widdershins_parent(4)),
                          make_face_arc(upper, meeting, to_clockwise_parent(2), to_widdershins_parent(0)),
                          make_face_arc(right, meeting, to_clockwise_parent(5), to_widdershins_parent(3))});
}

// Six nodes at one point: walls 0 (0 to 1) and 1 (1 to 0), and every pair of nodes 1 to 5 joined by an edge naming wall
// 0. Every angle ties, so each node keeps its neighbours in insertion order, and this order makes the geometric walk
// from node 0 pass 2 * 6 + 8 nodes without returning; the parentage walk never returns, as node 0 has no interior edge.
graph make_coincident_five_clique_scene()
{
    graph scene{.nodes = {},
                .edges = {},
                .interior_edges = {},
                .exterior_weights = {1, 1},
                .loops = {{.start = exterior_id{0}, .count = 2}},
                .num_exterior_nodes = 2};
    for (int node = 0; node < 6; ++node)
    {
        add_hand_node(scene, point(0, 0));
    }
    for (int wall = 0; wall < 2; ++wall)
    {
        scene.edges.push_back(
            skeleton_solver::edge{.source = node_id{wall}, .target = std::nullopt, .basis = point(0, 0)});
        connect_hand_edge(scene, edge_id{wall}, node_id{1 - wall});
    }
    std::vector<std::array<int, 2>> const ends{{1, 2}, {1, 3}, {1, 4}, {1, 5}, {2, 3},
                                               {2, 4}, {2, 5}, {3, 4}, {4, 5}, {3, 5}};
    for (auto const& joined : ends)
    {
        add_face_arc(scene, make_face_arc(node_id{joined[0]}, node_id{joined[1]}, to_clockwise_parent(0),
                                          to_widdershins_parent(1)));
    }
    return scene;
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

// At the centre, arrived from node 1 at 3 pi / 4: the spur at (0.5, 1) turns pi / 4 and the spoke to node 0 pi / 2,
// so the later-listed spur is taken; at its end the walk turns back, and the spoke to node 0 then turns pi / 4 against
// the spoke to node 1's 7 pi / 4. A spur at (0.5, 0.5) lies on the spoke to node 0 and turns as far, so strict `<`
// keeps the spoke, listed first.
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
    };
}

// Wall 0's parentage names edges 5, 6 and 7 alone, so the walk from node 1 turns about the centre among nodes 1, 2
// and 3 and never returns to node 0; the geometric walk gives the square's face. On the coincident five-clique, both
// walks pass 2 * 6 + 8 nodes.
std::vector<face_row> make_fallback_face_rows()
{
    std::vector<face_arc> const looping_parents{
        make_face_arc(node_id{0}, node_id{4}, to_clockwise_parent(3), to_widdershins_parent(2)),
        make_face_arc(node_id{1}, node_id{4}, to_clockwise_parent(1), to_widdershins_parent(0)),
        make_face_arc(node_id{2}, node_id{4}, to_clockwise_parent(0), to_widdershins_parent(1)),
        make_face_arc(node_id{3}, node_id{4}, to_clockwise_parent(0), to_widdershins_parent(2)),
    };
    return {
        {.name = "fallback.parentage_past_bound_walks_geometry",
         .scene = make_square_face_scene(looping_parents),
         .wall = exterior_id{0},
         .expected = make_face({0, 1, 4})},
        {.name = "fallback.walk_past_bound_untraceable",
         .scene = make_coincident_five_clique_scene(),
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
