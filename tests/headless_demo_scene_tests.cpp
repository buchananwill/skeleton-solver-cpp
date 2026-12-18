#include "demo_scenes.h"
#include "picture_reading.h"
#include "suites.h"
#include "test_registry.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <limits>
#include <skeleton_solver_demo/scene.h>
#include <skeleton_solver_demo/svg.h>
#include <string>
#include <vector>

namespace skeleton_solver_tests
{
namespace detail
{
void check_ids_out_of_range();
void check_result_classes();
void check_step_classes();
void check_stub_beyond_basis();
void check_region();
void check_region_unfilled();
void check_failed_ground();
void check_page_layout();
void check_long_report_layout();
}

void add_headless_demo_scene_tests()
{
    add_test("skeleton.headless_demo.broken.ids_out_of_range", detail::check_ids_out_of_range);
    add_test("skeleton.headless_demo.classes.result", detail::check_result_classes);
    add_test("skeleton.headless_demo.classes.steps", detail::check_step_classes);
    add_test("skeleton.headless_demo.classes.stub_beyond_basis", detail::check_stub_beyond_basis);
    add_test("skeleton.headless_demo.classes.region", detail::check_region);
    add_test("skeleton.headless_demo.classes.region_unfilled", detail::check_region_unfilled);
    add_test("skeleton.headless_demo.classes.failed_ground", detail::check_failed_ground);
    add_test("skeleton.headless_demo.page.layout", [] {
        detail::check_page_layout();
        detail::check_long_report_layout();
    });
}

namespace detail
{
void check_ids_out_of_range()
{
    skeleton_solver_demo::scene drawn = make_square_scene();
    skeleton_solver::stepped_solve_result& stepped = get_stepped(drawn);
    stepped.result.graph.interior_edges[0].edge_id = skeleton_solver::edge_id{99};
    stepped.result.graph.edges[5].target = skeleton_solver::node_id{99};
    stepped.result.graph.edges[6].source = skeleton_solver::node_id{-1};
    skeleton_solver::causality_oracle const oracle = skeleton_solver::causality_oracle::offset;
    stepped.result.diagnostics[0].causality = skeleton_solver::causality_detail{
        .oracle = oracle, .element_id = skeleton_solver::node_id{99}, .magnitude = 1.0};
    stepped.result.diagnostics[1].causality = skeleton_solver::causality_detail{
        .oracle = oracle, .element_id = skeleton_solver::edge_id{99}, .magnitude = 1.0};
    stepped.first_failed_snapshot = 7U;
    drawn_page const page = draw_page(drawn);
    ASSERT_EQ(page.panels.size(), 3U);
    EXPECT_EQ(page.panels[0].label, "result, not drawn 6");
    EXPECT_TRUE(find_circles(page.panels[0], "mark").empty());
    EXPECT_EQ(page.panels[2].ground, failed_ground::absent);
}

void check_result_classes()
{
    drawn_page const page = draw_page(make_square_scene());
    ASSERT_EQ(page.panels.size(), 3U);
    drawn_panel const& large = page.panels[0];
    EXPECT_EQ(large.label, "result");
    EXPECT_EQ(count_lines(large), (class_counts{{"outline", 4}, {"skeleton", 2}, {"unresolved", 1}, {"culled", 1}}));
    EXPECT_EQ(find_lines(large, "skeleton"), (line_list{{1000, 9000, 5000, 5000}, {9000, 9000, 5000, 5000}}));
    EXPECT_EQ(find_lines(large, "unresolved"), (line_list{{9000, 1000, 8800, 1100}}));
    EXPECT_EQ(find_circles(large, "vertex"), (centre_list{{1000, 9000}, {9000, 9000}, {9000, 1000}, {1000, 1000}}));
    EXPECT_EQ(find_circles(large, "mark"), (centre_list{{5000, 5000}, {9000, 9000}}));
    EXPECT_EQ(page.report,
              (std::vector<std::string>{"solved, incomplete, first failed step 1",
                                        "diagnostic 0: causality_violation, clearance, node 4, magnitude 5e-01",
                                        "diagnostic 1: causality_violation, offset, edge 5, magnitude 1.5e+00",
                                        "diagnostic 2: step_failure"}));
}

// A culled edge without a target is not drawn and not counted.
void check_step_classes()
{
    drawn_page const page = draw_page(make_square_scene());
    ASSERT_EQ(page.panels.size(), 3U);
    EXPECT_EQ(page.panels[1].label, "step 0");
    EXPECT_EQ(count_lines(page.panels[1]), (class_counts{{"outline", 4}, {"skeleton", 1}, {"open", 2}}));
    EXPECT_EQ(find_lines(page.panels[1], "open"), (line_list{{9000, 9000, 8800, 8800}, {9000, 1000, 8800, 1100}}));
    EXPECT_EQ(count_lines(page.panels[2]),
              (class_counts{{"outline", 4}, {"skeleton", 1}, {"new", 1}, {"open", 1}, {"culled", 1}}));
    EXPECT_EQ(find_lines(page.panels[2], "new"), (line_list{{9000, 9000, 5000, 5000}}));
}

// A basis beyond 2, or not finite, makes its stub a dot.
void check_stub_beyond_basis()
{
    double const undefined = std::numeric_limits<double>::quiet_NaN();
    for (auto const& component : {3.0, -3.0, undefined})
    {
        skeleton_solver_demo::scene drawn = make_square_scene();
        get_stepped(drawn).snapshots[0].edges[6].basis = {.x = component, .y = 0};
        drawn_page const page = draw_page(drawn);
        ASSERT_EQ(page.panels.size(), 3U);
        EXPECT_EQ(find_lines(page.panels[1], "open"), (line_list{{9000, 9000, 8800, 8800}, {9000, 1000, 9000, 1000}}))
            << component;
    }
}

void check_region()
{
    drawn_page const page = draw_page(make_refused_scene(
        {make_square_loop(), {{.x = 1, .y = 1}, {.x = 1, .y = 2}, {.x = 2, .y = 2}}},
        {.kind = skeleton_solver::refusal_kind::loop_conflict, .loop = {}, .index = {}, .detail = {}}));
    ASSERT_EQ(page.panels.size(), 1U);
    EXPECT_EQ(page.panels[0].region.value, "M1000 9000L9000 9000L9000 1000L1000 1000ZM3000 7000L3000 5000L5000 5000Z");
}

// A hole that cannot be drawn leaves the whole region unfilled, so that it is not painted as region.
void check_region_unfilled()
{
    double const undefined = std::numeric_limits<double>::quiet_NaN();
    drawn_page const page = draw_page(make_refused_scene(
        {make_square_loop(), {{.x = undefined, .y = 1}, {.x = 1, .y = 2}, {.x = 2, .y = 2}}},
        {.kind = skeleton_solver::refusal_kind::non_finite_vertex, .loop = {}, .index = {}, .detail = {}}));
    ASSERT_EQ(page.panels.size(), 1U);
    EXPECT_TRUE(page.panels[0].region.value.empty());
    EXPECT_EQ(count_lines(page.panels[0]), (class_counts{{"outline", 4}, {"hole", 1}}));
}

// The region is drawn over the ground, and the style sheet gives it a red shade there.
void check_failed_ground()
{
    std::string const picture = skeleton_solver_demo::draw_svg(make_square_scene());
    drawn_page const page = parse_picture(picture);
    ASSERT_EQ(page.panels.size(), 3U);
    EXPECT_EQ(page.panels[1].ground, failed_ground::absent);
    EXPECT_EQ(page.panels[2].ground, failed_ground::below_region);
    EXPECT_EQ(page.panels[2].region.value, "M1000 9000L9000 9000L9000 1000L1000 1000Z");
    EXPECT_NE(picture.find("\npath.outline{fill:#f0f0f0;stroke:none}\n"), std::string::npos);
    EXPECT_NE(picture.find("\n.failed~path.outline{fill:#f0d0d0}\n"), std::string::npos);
}

// Six steps fill one row of five and start a second.
void check_page_layout()
{
    skeleton_solver_demo::scene drawn = make_square_scene();
    skeleton_solver::stepped_solve_result& stepped = get_stepped(drawn);
    skeleton_solver::graph const last = stepped.snapshots.back();
    stepped.snapshots.resize(6, last);
    std::string const picture = skeleton_solver_demo::draw_svg(drawn);
    drawn_page const page = parse_picture(picture);
    ASSERT_EQ(page.panels.size(), 7U);
    EXPECT_NE(picture.find(R"(viewBox="0 0 1280 1192")"), std::string::npos);
    EXPECT_EQ(page.panels[0].origin, (panel_origin{{0, 0}}));
    EXPECT_EQ(page.panels[0].label_at, (label_position{{4, 656}}));
    EXPECT_EQ(page.panels[1].origin, (panel_origin{{20, 672}}));
    EXPECT_EQ(page.panels[2].origin, (panel_origin{{270, 672}}));
    EXPECT_EQ(page.panels[5].origin, (panel_origin{{1020, 672}}));
    EXPECT_EQ(page.panels[6].origin, (panel_origin{{20, 932}}));
    EXPECT_EQ(page.panels[6].label_at, (label_position{{24, 1186}}));
}

// A report of 41 lines ends its key below the large panel, and the steps start under the key.
void check_long_report_layout()
{
    skeleton_solver_demo::scene drawn = make_square_scene();
    get_stepped(drawn).result.diagnostics.assign(
        40, {.kind = skeleton_solver::diagnostic_kind::step_failure, .detail = {}, .causality = {}});
    drawn_page const page = draw_page(drawn);
    ASSERT_EQ(page.panels.size(), 3U);
    EXPECT_EQ(page.panels[1].origin, (panel_origin{{20, 852}}));
}
}
}
