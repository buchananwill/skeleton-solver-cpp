#include "corpus_path.h"
#include "corpus_read.h"
#include "expect_read.h"
#include "picture_reading.h"
#include "replay_source.h"
#include "suites.h"
#include "test_registry.h"

#include <skeleton_solver/graph.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/strong_value.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/panel_view.h>
#include <skeleton_solver_demo/scene.h>
#include <skeleton_solver_demo/source_failure.h>
#include <skeleton_solver_demo/svg.h>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/index_entry.h>
#include <skeleton_solver_oracle/text_record.h>
#include <span>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace skeleton_solver_tests
{
namespace detail
{
using line_start = skeleton_solver::strong_value<struct line_start_tag, std::string>;

void check_rendered_case(skeleton_solver_oracle::index_entry const& entry);
void check_bytes(std::string_view picture);
void check_panels(skeleton_solver_oracle::case_record const& record, drawn_page const& page);
void check_solved_panels(skeleton_solver_oracle::case_record const& record,
                         skeleton_solver::stepped_solve_result const& stepped, drawn_page const& page);
void check_step_panels(class_counts const& inputs, skeleton_solver::stepped_solve_result const& stepped,
                       drawn_page const& page);
[[nodiscard]] class_counts count_input_edges(skeleton_solver_oracle::case_input const& input);
void add_interior_edges(class_counts& counts, skeleton_solver::graph const& graph, std::string const& stub,
                        std::optional<std::span<skeleton_solver::edge const>> before);
[[nodiscard]] std::string expect_live_class(skeleton_solver::graph const& graph, std::size_t at,
                                            std::optional<std::span<skeleton_solver::edge const>> before);
void check_report(std::string_view case_text, drawn_page const& page);
// Checks what a record of the case asks of the report, and says whether it is a diagnostic's.
[[nodiscard]] bool check_report_record(std::vector<std::string_view> const& tokens, drawn_page const& page);
// Whether the line is the start given, alone or followed by a comma and more.
[[nodiscard]] bool starts_report_line(std::string_view line, line_start const& start);
void check_fit(skeleton_solver_demo::scene const& drawn, drawn_page const& page);
void check_points_inside(skeleton_solver_demo::scene const& drawn);
void check_loops_inside(skeleton_solver_demo::panel_view view,
                        std::vector<std::vector<skeleton_solver::vector2>> const& loops);
void check_stepped_inside(skeleton_solver_demo::panel_view view, skeleton_solver::stepped_solve_result const& stepped);
void check_nodes_inside(skeleton_solver_demo::panel_view view, skeleton_solver::graph const& drawn_graph);
void check_inside(skeleton_solver_demo::panel_view view, skeleton_solver::vector2 point);
[[nodiscard]] double find_larger_extent(std::vector<std::array<int, 2>> const& points);
}

// A green row says that a record was drawn, never that it is right.
void add_headless_demo_tests()
{
    for (auto const& entry : detail::read_committed_index())
    {
        add_test("skeleton.headless_demo.render." + skeleton_solver_oracle::make_case_id(entry),
                 [entry] { detail::check_rendered_case(entry); });
    }
}

namespace detail
{
void check_rendered_case(skeleton_solver_oracle::index_entry const& entry)
{
    std::string const relative = skeleton_solver_oracle::make_case_path(entry);
    std::variant<skeleton_solver_demo::scene, skeleton_solver_demo::source_failure> const read =
        skeleton_solver_demo::read_replay_scene(make_corpus_path(relative));
    std::optional<std::string> const case_text = read_oracle_file(relative);
    bool const is_unread = !std::holds_alternative<skeleton_solver_demo::scene>(read) || !case_text;
    if (is_unread)
    {
        ADD_FAILURE() << relative << " was not read";
        return;
    }
    std::optional<skeleton_solver_oracle::case_record> const record =
        expect_read(skeleton_solver_oracle::read_case(*case_text));
    if (!record)
    {
        return;
    }
    auto const& drawn = std::get<skeleton_solver_demo::scene>(read);
    std::string const picture = skeleton_solver_demo::draw_svg(drawn);
    EXPECT_TRUE(picture == skeleton_solver_demo::draw_svg(drawn)) << "a second drawing gave other bytes";
    check_bytes(picture);
    drawn_page const page = parse_picture(picture);
    check_panels(*record, page);
    if (page.panels.empty())
    {
        return;
    }
    check_report(*case_text, page);
    check_fit(drawn, page);
}

void check_bytes(std::string_view picture)
{
    bool const is_ascii_with_lf =
        std::ranges::all_of(picture, [](char byte) { return byte == '\n' || (byte >= ' ' && byte <= '~'); });
    EXPECT_TRUE(is_ascii_with_lf);
    EXPECT_TRUE(picture.ends_with("</svg>\n"));
}

void check_panels(skeleton_solver_oracle::case_record const& record, drawn_page const& page)
{
    if (std::holds_alternative<skeleton_solver::stepped_solve_result>(record.outcome))
    {
        check_solved_panels(record, std::get<skeleton_solver::stepped_solve_result>(record.outcome), page);
        return;
    }
    auto const& refusal = std::get<skeleton_solver::input_refusal>(record.outcome);
    ASSERT_EQ(page.panels.size(), 1U);
    EXPECT_EQ(count_lines(page.panels[0]), count_input_edges(record.input));
    EXPECT_EQ(find_circles(page.panels[0], "mark").size(), refusal.index ? 1U : 0U);
}

void check_solved_panels(skeleton_solver_oracle::case_record const& record,
                         skeleton_solver::stepped_solve_result const& stepped, drawn_page const& page)
{
    ASSERT_EQ(page.panels.size(), stepped.snapshots.size() + 1);
    class_counts const inputs = count_input_edges(record.input);
    class_counts large = inputs;
    add_interior_edges(large, stepped.result.graph, "unresolved", std::nullopt);
    EXPECT_EQ(count_lines(page.panels[0]), large);
    std::ptrdiff_t const marked = std::ranges::count_if(
        stepped.result.diagnostics, [](auto const& diagnostic) { return diagnostic.causality.has_value(); });
    EXPECT_EQ(find_circles(page.panels[0], "mark").size(), static_cast<std::size_t>(marked));
    check_step_panels(inputs, stepped, page);
}

void check_step_panels(class_counts const& inputs, skeleton_solver::stepped_solve_result const& stepped,
                       drawn_page const& page)
{
    std::optional<std::span<skeleton_solver::edge const>> before;
    for (std::size_t step = 0; step < stepped.snapshots.size(); ++step)
    {
        drawn_panel const& panel = page.panels[step + 1];
        class_counts expected = inputs;
        add_interior_edges(expected, stepped.snapshots[step], "open", before);
        EXPECT_EQ(count_lines(panel), expected) << "step " << step;
        EXPECT_TRUE(find_circles(panel, "mark").empty()) << "step " << step;
        EXPECT_TRUE(panel.label.starts_with("step " + std::to_string(step))) << panel.label;
        EXPECT_EQ(panel.ground != failed_ground::absent, stepped.first_failed_snapshot == step) << "step " << step;
        before = std::span{stepped.snapshots[step].edges};
    }
}

class_counts count_input_edges(skeleton_solver_oracle::case_input const& input)
{
    class_counts counts;
    for (std::size_t place = 0; place < input.loops.size(); ++place)
    {
        counts[place == 0 ? "outline" : "hole"] += static_cast<int>(input.loops[place].vertices.size());
    }
    return counts;
}

// The spec's table of classes, over a record whose ids the reader has held to their ranges.
void add_interior_edges(class_counts& counts, skeleton_solver::graph const& graph, std::string const& stub,
                        std::optional<std::span<skeleton_solver::edge const>> before)
{
    for (auto const& interior : graph.interior_edges)
    {
        auto const at = static_cast<std::size_t>(interior.edge_id.value);
        bool const has_target = graph.edges[at].target.has_value();
        bool const is_culled_with_target = interior.culled && has_target;
        if (is_culled_with_target)
        {
            ++counts["culled"];
        }
        else if (!interior.culled)
        {
            ++counts[has_target ? expect_live_class(graph, at, before) : stub];
        }
    }
}

std::string expect_live_class(skeleton_solver::graph const& graph, std::size_t at,
                              std::optional<std::span<skeleton_solver::edge const>> before)
{
    bool const is_new = before && !(at < before->size() && (*before)[at].target == graph.edges[at].target);
    return is_new ? "new" : "skeleton";
}

// The kinds as the case file itself spells them.
void check_report(std::string_view case_text, drawn_page const& page)
{
    ASSERT_FALSE(page.report.empty());
    std::optional<std::vector<skeleton_solver_oracle::text_record>> const records = expect_read(
        skeleton_solver_oracle::read_records(case_text, skeleton_solver_oracle::file_format{"skeleton_case 1"}));
    if (!records)
    {
        return;
    }
    std::size_t diagnostic_count = 0;
    for (auto const& record : *records)
    {
        if (check_report_record(skeleton_solver_oracle::split_tokens(record.text), page))
        {
            ++diagnostic_count;
        }
    }
    EXPECT_EQ(page.report.size(), diagnostic_count + 1);
}

bool check_report_record(std::vector<std::string_view> const& tokens, drawn_page const& page)
{
    if (tokens.size() < 3)
    {
        return false;
    }
    bool const is_refusal = tokens[0] == "outcome" && tokens[1] == "refused";
    if (is_refusal)
    {
        line_start const refused{"refused " + std::string{tokens[2]}};
        EXPECT_TRUE(starts_report_line(page.report[0], refused)) << page.report[0];
    }
    if (tokens[0] != "diagnostic")
    {
        return false;
    }
    line_start const diagnostic{"diagnostic " + std::string{tokens[1]} + ": " + std::string{tokens[2]}};
    bool const is_reported = std::ranges::any_of(
        page.report, [&diagnostic](std::string const& line) { return starts_report_line(line, diagnostic); });
    EXPECT_TRUE(is_reported) << diagnostic.value;
    return true;
}

bool starts_report_line(std::string_view line, line_start const& start)
{
    bool const is_followed_by_more = line.starts_with(start.value + ",");
    return line == start.value || is_followed_by_more;
}

void check_fit(skeleton_solver_demo::scene const& drawn, drawn_page const& page)
{
    centre_list const vertices = find_circles(page.panels[0], "vertex");
    ASSERT_FALSE(vertices.empty());
    // The view is fitted to every loop, so any vertex away from the first gives the picture an extent.
    skeleton_solver::vector2 const first = drawn.loops[0][0];
    bool const has_extent = std::ranges::any_of(drawn.loops, [first](auto const& loop) {
        return std::ranges::any_of(
            loop, [first](skeleton_solver::vector2 vertex) { return vertex.x != first.x || vertex.y != first.y; });
    });
    if (has_extent)
    {
        EXPECT_NEAR(find_larger_extent(vertices), 8000.0, 1.0);
    }
    check_points_inside(drawn);
}

void check_points_inside(skeleton_solver_demo::scene const& drawn)
{
    std::optional<skeleton_solver_demo::panel_view> const view = skeleton_solver_demo::fit_view(drawn);
    ASSERT_TRUE(view.has_value());
    check_loops_inside(*view, drawn.loops);
    if (std::holds_alternative<skeleton_solver::stepped_solve_result>(drawn.outcome))
    {
        check_stepped_inside(*view, std::get<skeleton_solver::stepped_solve_result>(drawn.outcome));
    }
}

void check_loops_inside(skeleton_solver_demo::panel_view view,
                        std::vector<std::vector<skeleton_solver::vector2>> const& loops)
{
    for (auto const& loop : loops)
    {
        for (auto const& vertex : loop)
        {
            check_inside(view, vertex);
        }
    }
}

void check_stepped_inside(skeleton_solver_demo::panel_view view, skeleton_solver::stepped_solve_result const& stepped)
{
    for (auto const& snapshot : stepped.snapshots)
    {
        check_nodes_inside(view, snapshot);
    }
    check_nodes_inside(view, stepped.result.graph);
}

void check_nodes_inside(skeleton_solver_demo::panel_view view, skeleton_solver::graph const& drawn_graph)
{
    for (auto const& node : drawn_graph.nodes)
    {
        check_inside(view, node.position);
    }
}

void check_inside(skeleton_solver_demo::panel_view view, skeleton_solver::vector2 point)
{
    std::optional<skeleton_solver_demo::panel_point> const mapped = skeleton_solver_demo::map_point(view, point);
    if (!mapped)
    {
        ADD_FAILURE() << "not mapped: " << point.x << ' ' << point.y;
        return;
    }
    bool const is_inside = mapped->x >= 0 && mapped->x <= 10000 && mapped->y >= 0 && mapped->y <= 10000;
    EXPECT_TRUE(is_inside) << point.x << ' ' << point.y;
}

double find_larger_extent(std::vector<std::array<int, 2>> const& points)
{
    auto const by_x = [](std::array<int, 2> const& point) { return point[0]; };
    auto const by_y = [](std::array<int, 2> const& point) { return point[1]; };
    int const width =
        (*std::ranges::max_element(points, {}, by_x))[0] - (*std::ranges::min_element(points, {}, by_x))[0];
    int const height =
        (*std::ranges::max_element(points, {}, by_y))[1] - (*std::ranges::min_element(points, {}, by_y))[1];
    return (std::max)(width, height);
}
}
}
