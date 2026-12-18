#include "demo_scenes.h"
#include "picture_reading.h"
#include "suites.h"
#include "test_registry.h"

#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/strong_value.h>

#include <gtest/gtest.h>

#include <array>
#include <optional>
#include <skeleton_solver_demo/scene.h>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver_tests
{
namespace detail
{
using refusal_place = std::variant<skeleton_solver::input_vertex_index, skeleton_solver::input_edge_index>;
using refusal_line = skeleton_solver::strong_value<struct refusal_line_tag, std::string>;

struct refusal_row
{
    std::string name;
    std::optional<skeleton_solver::loop_index> loop;
    std::optional<refusal_place> index;
    centre_list marks;
    refusal_line report;
};

[[nodiscard]] std::vector<refusal_row> make_refusal_rows();
[[nodiscard]] drawn_page draw_refusal(std::optional<skeleton_solver::loop_index> loop,
                                      std::optional<refusal_place> index);
void check_refusal(refusal_row const& row);
void check_refused_beyond();
}

void add_headless_demo_refusal_tests()
{
    for (auto const& row : detail::make_refusal_rows())
    {
        add_test("skeleton.headless_demo.refusal." + row.name, [row] { detail::check_refusal(row); });
    }
    add_test("skeleton.headless_demo.refusal.index_beyond", detail::check_refused_beyond);
}

namespace detail
{
std::vector<refusal_row> make_refusal_rows()
{
    std::string const refused = "refused weight_change_without_corner";
    return {{.name = "vertex_index",
             .loop = std::nullopt,
             .index = skeleton_solver::input_vertex_index{2},
             .marks = {{9000, 1000}},
             .report = refusal_line{refused + ", vertex 2"}},
            {.name = "edge_index",
             .loop = skeleton_solver::loop_index{0},
             .index = skeleton_solver::input_edge_index{3},
             .marks = {{1000, 1000}},
             .report = refusal_line{refused + ", loop 0, edge 3"}},
            {.name = "hole_vertex_index",
             .loop = skeleton_solver::loop_index{1},
             .index = skeleton_solver::input_vertex_index{0},
             .marks = {{3000, 7000}},
             .report = refusal_line{refused + ", loop 1, vertex 0"}},
            {.name = "no_index",
             .loop = skeleton_solver::loop_index{1},
             .index = std::nullopt,
             .marks = {},
             .report = refusal_line{refused + ", loop 1"}}};
}

// The square and a triangular hole, refused at the place given.
drawn_page draw_refusal(std::optional<skeleton_solver::loop_index> loop, std::optional<refusal_place> index)
{
    skeleton_solver_demo::scene const refused =
        make_refused_scene({make_square_loop(), {{.x = 1, .y = 1}, {.x = 1, .y = 2}, {.x = 2, .y = 2}}},
                           {.kind = skeleton_solver::refusal_kind::weight_change_without_corner,
                            .loop = loop,
                            .index = index,
                            .detail = {}});
    return draw_page(refused);
}

void check_refusal(refusal_row const& row)
{
    drawn_page const page = draw_refusal(row.loop, row.index);
    ASSERT_EQ(page.panels.size(), 1U);
    EXPECT_EQ(find_circles(page.panels[0], "mark"), row.marks);
    EXPECT_EQ(count_lines(page.panels[0]), (class_counts{{"outline", 4}, {"hole", 3}}));
    EXPECT_EQ(page.panels[0].label, "input");
    EXPECT_EQ(page.report, (std::vector<std::string>{row.report.value}));
}

void check_refused_beyond()
{
    using skeleton_solver::input_vertex_index;
    using skeleton_solver::loop_index;
    std::vector<std::pair<loop_index, input_vertex_index>> const beyond{{loop_index{0}, input_vertex_index{4}},
                                                                        {loop_index{0}, input_vertex_index{-1}},
                                                                        {loop_index{2}, input_vertex_index{0}},
                                                                        {loop_index{-1}, input_vertex_index{0}}};
    for (auto const& [loop, vertex] : beyond)
    {
        drawn_page const page = draw_refusal(loop, refusal_place{vertex});
        ASSERT_EQ(page.panels.size(), 1U);
        EXPECT_EQ(page.panels[0].label, "input, not drawn 1") << loop.value << ' ' << vertex.value;
        EXPECT_TRUE(find_circles(page.panels[0], "mark").empty()) << loop.value << ' ' << vertex.value;
    }
}
}
}
