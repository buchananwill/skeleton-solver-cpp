#include "geometry_checks.h"
#include "geometry_rows.h"
#include "geometry_scenes.h"
#include "test_registry.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>

#include <gtest/gtest.h>

#include <limits>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::exterior_id;
using skeleton_solver::graph;
using skeleton_solver::loop;

struct loop_table_row
{
    std::string_view name;
    graph scene;
    bool tiles;
};

[[nodiscard]] std::vector<loop_table_row> make_loop_table_rows();
[[nodiscard]] graph make_square_with_loop_table(std::vector<loop> table);
[[nodiscard]] graph make_square_with_exterior_count(int count);
void add_loop_table_row(loop_table_row const& row);

void add_loop_rows()
{
    for (auto const& row : make_loop_table_rows())
    {
        add_loop_table_row(row);
    }
}

graph make_square_with_loop_table(std::vector<loop> table)
{
    graph scene = make_exterior_square_graph();
    scene.loops = std::move(table);
    return scene;
}

graph make_square_with_exterior_count(int count)
{
    graph scene = make_exterior_square_graph();
    scene.num_exterior_nodes = count;
    return scene;
}

std::vector<loop_table_row> make_loop_table_rows()
{
    return {
        {.name = "one_loop_tiles", .scene = make_exterior_square_graph(), .tiles = true},
        {.name = "two_loops_tile", .scene = make_exterior_holed_graph(), .tiles = true},
        {.name = "empty_graph_empty_table", .scene = graph{}, .tiles = true},
        {.name = "loop_of_no_edge_tiles",
         .scene = make_square_with_loop_table(
             {loop{.start = exterior_id{0}, .count = 4}, loop{.start = exterior_id{4}, .count = 0}}),
         .tiles = true},
        {.name = "table_in_reverse_order_tiles",
         .scene = make_square_with_loop_table(
             {loop{.start = exterior_id{2}, .count = 2}, loop{.start = exterior_id{0}, .count = 2}}),
         .tiles = true},
        {.name = "gap",
         .scene = make_square_with_loop_table(
             {loop{.start = exterior_id{0}, .count = 2}, loop{.start = exterior_id{3}, .count = 1}}),
         .tiles = false},
        {.name = "overlap",
         .scene = make_square_with_loop_table(
             {loop{.start = exterior_id{0}, .count = 3}, loop{.start = exterior_id{2}, .count = 2}}),
         .tiles = false},
        {.name = "empty_table", .scene = make_square_with_loop_table({}), .tiles = false},
        {.name = "loop_past_ids",
         .scene = make_square_with_loop_table({loop{.start = exterior_id{0}, .count = 5}}),
         .tiles = false},
        {.name = "loop_of_no_edge_past_ids",
         .scene = make_square_with_loop_table(
             {loop{.start = exterior_id{0}, .count = 4}, loop{.start = exterior_id{5}, .count = 0}}),
         .tiles = false},
        {.name = "negative_start",
         .scene = make_square_with_loop_table(
             {loop{.start = exterior_id{-1}, .count = 2}, loop{.start = exterior_id{1}, .count = 3}}),
         .tiles = false},
        {.name = "negative_count",
         .scene = make_square_with_loop_table(
             {loop{.start = exterior_id{0}, .count = 4}, loop{.start = exterior_id{4}, .count = -1}}),
         .tiles = false},
        {.name = "exterior_count_negative", .scene = make_square_with_exterior_count(-1), .tiles = false},
        {.name = "exterior_count_past_nodes",
         .scene = make_square_with_exterior_count(std::numeric_limits<int>::max()),
         .tiles = false},
    };
}

void add_loop_table_row(loop_table_row const& row)
{
    add_test(std::string{check_row_prefix} + "loops_tile." + std::string{row.name},
             [row] { EXPECT_EQ(skeleton_solver::detail::do_loops_tile(row.scene), row.tiles); });
}
}
