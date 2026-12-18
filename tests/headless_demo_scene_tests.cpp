#include "demo_scenes.h"
#include "picture_reading.h"
#include "source.h"
#include "suites.h"
#include "test_registry.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <array>
#include <limits>
#include <map>
#include <optional>
#include <skeleton_solver_demo/panel_view.h>
#include <skeleton_solver_demo/scene.h>
#include <skeleton_solver_demo/svg.h>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver_tests
{
namespace detail
{
using line_list = std::vector<std::array<int, 4>>;
using centre_list = std::vector<std::array<int, 2>>;
using place = std::variant<skeleton_solver::input_vertex_index, skeleton_solver::input_edge_index>;

[[nodiscard]] drawn_page draw_page(skeleton_solver_demo::scene const& drawn);
[[nodiscard]] drawn_page draw_refusal(std::optional<skeleton_solver::loop_index> loop, std::optional<place> index);
void add_mapping_rows();
void add_refusal_rows();
void check_worked_example();
void check_no_extent();
void check_overflowing_extent();
void check_undrawable_vertex();
void check_far_node();
void check_outside_node();
void check_moved_bytes(point_change const& change);
void check_ids_out_of_range();
void check_result_classes();
void check_step_classes();
void check_refused_vertex();
void check_refused_edge();
void check_refused_hole_vertex();
void check_refused_without_index();
void check_refused_beyond();
void check_unread_file();
[[nodiscard]] skeleton_solver_demo::scene make_square_with_centre(skeleton_solver::vector2 centre);
}

void add_headless_demo_scene_tests()
{
    detail::add_mapping_rows();
    detail::add_refusal_rows();
    add_test("skeleton.headless_demo.broken.ids_out_of_range", detail::check_ids_out_of_range);
    add_test("skeleton.headless_demo.classes.result", detail::check_result_classes);
    add_test("skeleton.headless_demo.classes.steps", detail::check_step_classes);
    add_test("skeleton.headless_demo.source.unread_file", detail::check_unread_file);
}

namespace detail
{
void add_mapping_rows()
{
    add_test("skeleton.headless_demo.mapping.worked_example", check_worked_example);
    add_test("skeleton.headless_demo.mapping.no_extent", check_no_extent);
    add_test("skeleton.headless_demo.mapping.overflowing_extent", check_overflowing_extent);
    add_test("skeleton.headless_demo.mapping.undrawable_vertex", check_undrawable_vertex);
    add_test("skeleton.headless_demo.mapping.far_node", check_far_node);
    add_test("skeleton.headless_demo.mapping.outside_node", check_outside_node);
    add_test("skeleton.headless_demo.mapping.translated", [] {
        check_moved_bytes([](skeleton_solver::vector2 point) {
            return skeleton_solver::vector2{.x = point.x + 0x1p40, .y = point.y + 0x1p40};
        });
    });
    add_test("skeleton.headless_demo.mapping.scaled_down", [] {
        check_moved_bytes([](skeleton_solver::vector2 point) {
            return skeleton_solver::vector2{.x = point.x * 0x1p-1000, .y = point.y * 0x1p-1000};
        });
    });
    add_test("skeleton.headless_demo.mapping.scaled_up", [] {
        check_moved_bytes([](skeleton_solver::vector2 point) {
            return skeleton_solver::vector2{.x = point.x * 0x1p900, .y = point.y * 0x1p900};
        });
    });
}

void add_refusal_rows()
{
    add_test("skeleton.headless_demo.refusal.vertex_index", check_refused_vertex);
    add_test("skeleton.headless_demo.refusal.edge_index", check_refused_edge);
    add_test("skeleton.headless_demo.refusal.hole_vertex_index", check_refused_hole_vertex);
    add_test("skeleton.headless_demo.refusal.no_index", check_refused_without_index);
    add_test("skeleton.headless_demo.refusal.index_beyond", check_refused_beyond);
}

drawn_page draw_page(skeleton_solver_demo::scene const& drawn)
{
    return parse_picture(skeleton_solver_demo::draw_svg(drawn));
}

// The square and a triangular hole, refused at the place given.
drawn_page draw_refusal(std::optional<skeleton_solver::loop_index> loop, std::optional<place> index)
{
    return draw_page(make_refused_scene({{{.x = 0, .y = 0}, {.x = 4, .y = 0}, {.x = 4, .y = 4}, {.x = 0, .y = 4}},
                                         {{.x = 1, .y = 1}, {.x = 1, .y = 2}, {.x = 2, .y = 2}}},
                                        {.kind = skeleton_solver::refusal_kind::weight_change_without_corner,
                                         .loop = loop,
                                         .index = index,
                                         .detail = {}}));
}

// The spec's worked example: unit 0.0005, (0, 4) maps to (1000, 1000) and (0, 0) to (1000, 9000).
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
    if (!top || !bottom)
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
    EXPECT_EQ(circles_of(page.panels[0], "vertex"), (centre_list(3, {5000, 5000})));
    EXPECT_EQ(lines_of(page.panels[0], "outline"), (line_list(3, {5000, 5000, 5000, 5000})));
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
    EXPECT_EQ(lines_of(page.panels[0], "outline").size(), 3U);
}

// Three edges reach the centre and a mark rings it.
void check_far_node()
{
    for (auto const distant : {1e9, std::numeric_limits<double>::infinity()})
    {
        drawn_page const page = draw_page(make_square_with_centre({.x = distant, .y = 2}));
        ASSERT_EQ(page.panels.size(), 3U);
        EXPECT_EQ(page.panels[0].label, "result, not drawn 4") << distant;
        EXPECT_TRUE(lines_of(page.panels[0], "skeleton").empty()) << distant;
    }
}

void check_outside_node()
{
    drawn_page const page = draw_page(make_square_with_centre({.x = 10, .y = 2}));
    ASSERT_EQ(page.panels.size(), 3U);
    EXPECT_EQ(page.panels[0].label, "result, outside 4");
    EXPECT_EQ(lines_of(page.panels[0], "culled"), (line_list{{1000, 1000, 21000, 5000}}));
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

void check_ids_out_of_range()
{
    skeleton_solver_demo::scene drawn = make_square_scene();
    skeleton_solver::stepped_solve_result& stepped = get_stepped(drawn);
    stepped.result.graph.interior_edges[0].edge_id = skeleton_solver::edge_id{99};
    stepped.result.graph.edges[5].target = skeleton_solver::node_id{99};
    stepped.result.graph.edges[6].source = skeleton_solver::node_id{-1};
    // Each names what the graph does not hold.
    skeleton_solver::causality_oracle const oracle = skeleton_solver::causality_oracle::offset;
    stepped.result.diagnostics[0].causality = skeleton_solver::causality_detail{
        .oracle = oracle, .element_id = skeleton_solver::node_id{99}, .magnitude = 1.0};
    stepped.result.diagnostics[1].causality = skeleton_solver::causality_detail{
        .oracle = oracle, .element_id = skeleton_solver::edge_id{99}, .magnitude = 1.0};
    stepped.first_failed_snapshot = 7U;
    drawn_page const page = draw_page(drawn);
    ASSERT_EQ(page.panels.size(), 3U);
    EXPECT_EQ(page.panels[0].label, "result, not drawn 6");
    EXPECT_TRUE(circles_of(page.panels[0], "mark").empty());
    EXPECT_FALSE(page.panels[2].has_failed_ground);
}

void check_result_classes()
{
    drawn_page const page = draw_page(make_square_scene());
    ASSERT_EQ(page.panels.size(), 3U);
    drawn_panel const& large = page.panels[0];
    EXPECT_EQ(large.label, "result");
    EXPECT_EQ(count_lines(large),
              (std::map<std::string, int>{{"outline", 4}, {"skeleton", 2}, {"unresolved", 1}, {"culled", 1}}));
    EXPECT_EQ(lines_of(large, "skeleton"), (line_list{{1000, 9000, 5000, 5000}, {9000, 9000, 5000, 5000}}));
    EXPECT_EQ(lines_of(large, "unresolved"), (line_list{{9000, 1000, 8800, 1100}}));
    EXPECT_EQ(circles_of(large, "vertex"), (centre_list{{1000, 9000}, {9000, 9000}, {9000, 1000}, {1000, 1000}}));
    EXPECT_EQ(circles_of(large, "mark"), (centre_list{{5000, 5000}, {9000, 9000}}));
    EXPECT_EQ(page.report,
              (std::vector<std::string>{"solved, incomplete, first failed step 1",
                                        "diagnostic 0: causality_violation, clearance, node 4, magnitude 5e-01",
                                        "diagnostic 1: causality_violation, offset, edge 5, magnitude 1.5e+00",
                                        "diagnostic 2: step_failure"}));
}

// A culled edge without a target is not drawn and not counted, and a basis beyond 2 makes its stub a dot.
void check_step_classes()
{
    drawn_page const page = draw_page(make_square_scene());
    ASSERT_EQ(page.panels.size(), 3U);
    EXPECT_EQ(page.panels[1].label, "step 0");
    EXPECT_FALSE(page.panels[1].has_failed_ground);
    EXPECT_EQ(count_lines(page.panels[1]), (std::map<std::string, int>{{"outline", 4}, {"skeleton", 1}, {"open", 2}}));
    EXPECT_EQ(lines_of(page.panels[1], "open"), (line_list{{9000, 9000, 8800, 8800}, {9000, 1000, 8800, 1100}}));
    EXPECT_TRUE(page.panels[2].has_failed_ground);
    EXPECT_EQ(count_lines(page.panels[2]),
              (std::map<std::string, int>{{"outline", 4}, {"skeleton", 1}, {"new", 1}, {"open", 1}, {"culled", 1}}));
    EXPECT_EQ(lines_of(page.panels[2], "new"), (line_list{{9000, 9000, 5000, 5000}}));

    skeleton_solver_demo::scene without_direction = make_square_scene();
    get_stepped(without_direction).snapshots[0].edges[6].basis = {.x = 3, .y = 0};
    drawn_page const dotted = draw_page(without_direction);
    ASSERT_EQ(dotted.panels.size(), 3U);
    EXPECT_EQ(lines_of(dotted.panels[1], "open"), (line_list{{9000, 9000, 8800, 8800}, {9000, 1000, 9000, 1000}}));
}

void check_refused_vertex()
{
    drawn_page const page = draw_refusal(std::nullopt, place{skeleton_solver::input_vertex_index{2}});
    ASSERT_EQ(page.panels.size(), 1U);
    EXPECT_EQ(circles_of(page.panels[0], "mark"), (centre_list{{9000, 1000}}));
    EXPECT_EQ(page.report, (std::vector<std::string>{"refused weight_change_without_corner, vertex 2"}));
}

void check_refused_edge()
{
    drawn_page const page = draw_refusal(skeleton_solver::loop_index{0}, place{skeleton_solver::input_edge_index{3}});
    ASSERT_EQ(page.panels.size(), 1U);
    EXPECT_EQ(circles_of(page.panels[0], "mark"), (centre_list{{1000, 1000}}));
    EXPECT_EQ(page.report, (std::vector<std::string>{"refused weight_change_without_corner, loop 0, edge 3"}));
}

void check_refused_hole_vertex()
{
    drawn_page const page = draw_refusal(skeleton_solver::loop_index{1}, place{skeleton_solver::input_vertex_index{0}});
    ASSERT_EQ(page.panels.size(), 1U);
    EXPECT_EQ(circles_of(page.panels[0], "mark"), (centre_list{{3000, 7000}}));
    EXPECT_EQ(count_lines(page.panels[0]), (std::map<std::string, int>{{"outline", 4}, {"hole", 3}}));
}

void check_refused_without_index()
{
    drawn_page const page = draw_refusal(skeleton_solver::loop_index{1}, std::nullopt);
    ASSERT_EQ(page.panels.size(), 1U);
    EXPECT_TRUE(circles_of(page.panels[0], "mark").empty());
    EXPECT_EQ(page.panels[0].label, "input");
}

void check_refused_beyond()
{
    std::vector<std::pair<int, int>> const beyond{{0, 4}, {0, -1}, {2, 0}, {-1, 0}};
    for (auto const& [loop, vertex] : beyond)
    {
        drawn_page const page =
            draw_refusal(skeleton_solver::loop_index{loop}, place{skeleton_solver::input_vertex_index{vertex}});
        ASSERT_EQ(page.panels.size(), 1U);
        EXPECT_EQ(page.panels[0].label, "input, not drawn 1") << loop << ' ' << vertex;
        EXPECT_TRUE(circles_of(page.panels[0], "mark").empty()) << loop << ' ' << vertex;
    }
}

void check_unread_file()
{
    std::variant<skeleton_solver_demo::scene, skeleton_solver_demo::source_failure> const read =
        skeleton_solver_demo::read_scene("no_such_case.case");
    ASSERT_TRUE(std::holds_alternative<skeleton_solver_demo::source_failure>(read));
    EXPECT_EQ(std::get<skeleton_solver_demo::source_failure>(read).message, "no_such_case.case:0: unreadable_file");
}
}
}
