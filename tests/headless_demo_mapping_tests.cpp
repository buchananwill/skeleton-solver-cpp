#include "demo_scenes.h"
#include "picture_reading.h"
#include "suites.h"
#include "test_registry.h"

#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <array>
#include <limits>
#include <optional>
#include <skeleton_solver_demo/panel_view.h>
#include <skeleton_solver_demo/scene.h>
#include <skeleton_solver_demo/svg.h>
#include <string>
#include <vector>

namespace skeleton_solver_tests
{
namespace detail
{
void check_worked_example();
void check_no_extent();
void check_no_finite_vertex();
void check_overflowing_extent();
void check_undrawable_vertex();
void check_far_node();
void check_outside_node();
void check_moved_bytes(point_change const& change);
void check_scaled_bytes(double factor);
[[nodiscard]] skeleton_solver_demo::scene make_square_with_centre(skeleton_solver::vector2 centre);
}

void add_headless_demo_mapping_tests()
{
    add_test("skeleton.headless_demo.mapping.worked_example", detail::check_worked_example);
    add_test("skeleton.headless_demo.mapping.no_extent", detail::check_no_extent);
    add_test("skeleton.headless_demo.mapping.no_finite_vertex", detail::check_no_finite_vertex);
    add_test("skeleton.headless_demo.mapping.overflowing_extent", detail::check_overflowing_extent);
    add_test("skeleton.headless_demo.mapping.undrawable_vertex", detail::check_undrawable_vertex);
    add_test("skeleton.headless_demo.mapping.far_node", detail::check_far_node);
    add_test("skeleton.headless_demo.mapping.outside_node", detail::check_outside_node);
    add_test("skeleton.headless_demo.mapping.translated", [] {
        detail::check_moved_bytes([](skeleton_solver::vector2 point) {
            return skeleton_solver::vector2{.x = point.x + 0x1p40, .y = point.y + 0x1p40};
        });
    });
    add_test("skeleton.headless_demo.mapping.scaled_down", [] { detail::check_scaled_bytes(0x1p-1000); });
    add_test("skeleton.headless_demo.mapping.scaled_up", [] { detail::check_scaled_bytes(0x1p900); });
}

namespace detail
{
void check_worked_example()
{
    std::optional<skeleton_solver_demo::panel_view> const view = skeleton_solver_demo::fit_view(make_square_scene());
    if (!view)
    {
        ADD_FAILURE() << "the square has no view";
        return;
    }
    EXPECT_EQ(view->unit.value, 0.0005);
    std::optional<skeleton_solver_demo::panel_point> const top =
        skeleton_solver_demo::map_point(*view, {.x = 0, .y = 4});
    std::optional<skeleton_solver_demo::panel_point> const bottom =
        skeleton_solver_demo::map_point(*view, {.x = 0, .y = 0});
    bool const is_unmapped = !top || !bottom;
    if (is_unmapped)
    {
        ADD_FAILURE() << "a corner was not mapped";
        return;
    }
    EXPECT_EQ((std::array{top->x, top->y}), (std::array{1000, 1000}));
    EXPECT_EQ((std::array{bottom->x, bottom->y}), (std::array{1000, 9000}));
}

void check_no_extent()
{
    skeleton_solver::vector2 const point{.x = 2, .y = 2};
    drawn_page const page = draw_page(make_refused_scene(
        {{point, point, point}},
        {.kind = skeleton_solver::refusal_kind::outline_without_area, .loop = {}, .index = {}, .detail = {}}));
    ASSERT_EQ(page.panels.size(), 1U);
    EXPECT_EQ(find_circles(page.panels[0], "vertex"), (centre_list(3, {5000, 5000})));
    EXPECT_EQ(find_lines(page.panels[0], "outline"), (line_list(3, {5000, 5000, 5000, 5000})));
}

void check_no_finite_vertex()
{
    skeleton_solver::vector2 const point{.x = std::numeric_limits<double>::quiet_NaN(), .y = 0};
    drawn_page const page = draw_page(make_refused_scene(
        {{point, point, point}},
        {.kind = skeleton_solver::refusal_kind::non_finite_vertex, .loop = {}, .index = {}, .detail = {}}));
    ASSERT_EQ(page.panels.size(), 1U);
    EXPECT_EQ(page.report, (std::vector<std::string>{"refused non_finite_vertex", "no drawable extent"}));
    EXPECT_TRUE(page.panels[0].lines.empty());
    EXPECT_TRUE(page.panels[0].circles.empty());
    EXPECT_TRUE(page.panels[0].region.value.empty());
    EXPECT_EQ(page.panels[0].label, "input");
}

void check_overflowing_extent()
{
    drawn_page const page = draw_page(make_refused_scene(
        {{{.x = -1.7e308, .y = 0}, {.x = 1.7e308, .y = 0}, {.x = 0, .y = 1}}},
        {.kind = skeleton_solver::refusal_kind::extent_out_of_range, .loop = {}, .index = {}, .detail = {}}));
    ASSERT_EQ(page.panels.size(), 1U);
    EXPECT_EQ(page.report, (std::vector<std::string>{"refused extent_out_of_range", "no drawable extent"}));
    EXPECT_TRUE(page.panels[0].lines.empty());
    EXPECT_TRUE(page.panels[0].circles.empty());
    EXPECT_EQ(page.panels[0].label, "input");
}

// Two edges and a dot are lost with the vertex, in every panel.
void check_undrawable_vertex()
{
    skeleton_solver_demo::scene drawn = make_square_scene();
    drawn.loops[0].push_back({.x = std::numeric_limits<double>::quiet_NaN(), .y = 0});
    drawn_page const page = draw_page(drawn);
    ASSERT_EQ(page.panels.size(), 3U);
    EXPECT_EQ(page.panels[0].label, "result, not drawn 3");
    EXPECT_EQ(page.panels[1].label, "step 0, not drawn 3");
    EXPECT_EQ(find_lines(page.panels[0], "outline").size(), 3U);
}

// Three edges reach the centre and a mark rings it.
void check_far_node()
{
    for (auto const& distant : {1e9, std::numeric_limits<double>::infinity()})
    {
        drawn_page const page = draw_page(make_square_with_centre({.x = distant, .y = 2}));
        ASSERT_EQ(page.panels.size(), 3U);
        EXPECT_EQ(page.panels[0].label, "result, not drawn 4") << distant;
        EXPECT_TRUE(find_lines(page.panels[0], "skeleton").empty()) << distant;
    }
}

void check_outside_node()
{
    drawn_page const page = draw_page(make_square_with_centre({.x = 10, .y = 2}));
    ASSERT_EQ(page.panels.size(), 3U);
    EXPECT_EQ(page.panels[0].label, "result, outside 4");
    EXPECT_EQ(find_lines(page.panels[0], "culled"), (line_list{{1000, 1000, 21000, 5000}}));
}

skeleton_solver_demo::scene make_square_with_centre(skeleton_solver::vector2 centre)
{
    skeleton_solver_demo::scene drawn = make_square_scene();
    get_stepped(drawn).result.graph.nodes[4].position = centre;
    return drawn;
}

void check_moved_bytes(point_change const& change)
{
    skeleton_solver_demo::scene moved = make_square_scene();
    change_points(moved, change);
    EXPECT_EQ(skeleton_solver_demo::draw_svg(moved), skeleton_solver_demo::draw_svg(make_square_scene()));
}

void check_scaled_bytes(double factor)
{
    check_moved_bytes([factor](skeleton_solver::vector2 point) {
        return skeleton_solver::vector2{.x = point.x * factor, .y = point.y * factor};
    });
}
}
}
