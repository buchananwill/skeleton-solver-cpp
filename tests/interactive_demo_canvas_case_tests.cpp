#include "corpus_path.h"
#include "corpus_read.h"
#include "headless_demo_class_counts.h"
#include "interactive_demo_rows.h"
#include "interactive_demo_session_rows.h"
#include "picture_reading.h"
#include "replay_source.h"
#include "test_registry.h"

#include <skeleton_solver/graph.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/stepped_solve_result.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <functional>
#include <optional>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/element_class.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/source_failure.h>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/index_entry.h>
#include <span>
#include <string>
#include <string_view>
#include <variant>

namespace skeleton_solver_tests::detail
{
// The suites whose cases the demo renders: the sweeps are left out.
[[nodiscard]] bool is_drawn_suite(std::string_view suite);
void add_case_row(skeleton_solver_oracle::index_entry const& entry);
void add_expected_marks(class_counts& expected, skeleton_solver::solve_result const& result);
void check_canvas_case(skeleton_solver_oracle::index_entry const& entry);
void check_canvas_position(skeleton_solver_demo::session const& shown, skeleton_solver_demo::canvas_view view,
                           skeleton_solver_oracle::case_record const& record);
[[nodiscard]] class_counts count_expected(skeleton_solver_oracle::case_record const& record,
                                          std::optional<skeleton_solver_demo::snapshot_index> step);
[[nodiscard]] class_counts count_drawn(skeleton_solver_demo::canvas_drawing const& drawing);
void check_node_dots(skeleton_solver_demo::canvas_drawing const& drawing, skeleton_solver::graph const& graph,
                     skeleton_solver_demo::canvas_view view);

void add_canvas_case_rows()
{
    for (auto const& entry : read_committed_index())
    {
        add_case_row(entry);
    }
}

bool is_drawn_suite(std::string_view suite)
{
    return suite == "single" || suite == "weighted" || suite == "holed";
}

void add_case_row(skeleton_solver_oracle::index_entry const& entry)
{
    if (is_drawn_suite(entry.suite.value))
    {
        add_test("skeleton.interactive_demo.canvas." + skeleton_solver_oracle::make_case_id(entry),
                 [entry] { check_canvas_case(entry); });
    }
}

// The canvas is far larger than the camera's fit, so that no line is clipped away and none is lost unnoticed.
void check_canvas_case(skeleton_solver_oracle::index_entry const& entry)
{
    std::string const relative = skeleton_solver_oracle::make_case_path(entry);
    std::variant<skeleton_solver_oracle::case_record, skeleton_solver_demo::source_failure> const read =
        skeleton_solver_demo::read_replay_case(make_corpus_path(relative));
    ASSERT_TRUE(std::holds_alternative<skeleton_solver_oracle::case_record>(read)) << relative;
    auto const& record = std::get<skeleton_solver_oracle::case_record>(read);
    skeleton_solver_demo::session shown = make_recorded_session(record);
    std::optional<skeleton_solver_demo::camera> const fitted = skeleton_solver_demo::fit_camera(
        skeleton_solver_demo::get_input(shown),
        {.width = skeleton_solver_demo::canvas_width{1000}, .height = skeleton_solver_demo::canvas_height{1000}});
    ASSERT_TRUE(fitted.has_value());
    skeleton_solver_demo::canvas_view const view{
        .size = {.width = skeleton_solver_demo::canvas_width{1e9}, .height = skeleton_solver_demo::canvas_height{1e9}},
        .camera = *fitted};
    check_canvas_position(shown, view, record);
    if (std::holds_alternative<skeleton_solver::stepped_solve_result>(record.outcome))
    {
        auto const& stepped = std::get<skeleton_solver::stepped_solve_result>(record.outcome);
        for (std::size_t step = 0; step < stepped.snapshots.size(); ++step)
        {
            skeleton_solver_demo::show_step(shown, skeleton_solver_demo::snapshot_index{step});
            check_canvas_position(shown, view, record);
        }
    }
}

void check_canvas_position(skeleton_solver_demo::session const& shown, skeleton_solver_demo::canvas_view view,
                           skeleton_solver_oracle::case_record const& record)
{
    skeleton_solver_demo::canvas_drawing const drawing =
        skeleton_solver_demo::compose_canvas(shown, view, skeleton_solver_demo::id_labels::hidden);
    std::string const position = shown.step ? "step " + std::to_string(shown.step->value) : "result";
    EXPECT_EQ(count_drawn(drawing), count_expected(record, shown.step)) << position;
    EXPECT_EQ(drawing.not_drawn.value, 0) << position;
    std::optional<std::reference_wrapper<skeleton_solver::graph const>> const graph =
        skeleton_solver_demo::get_shown_graph(shown);
    if (graph)
    {
        check_node_dots(drawing, graph->get(), view);
    }
}

// Decision 21's table, the handles of the input's vertices, a skeleton dot for each node that is not an exterior one,
// and at the result a mark for each diagnostic's element.
class_counts count_expected(skeleton_solver_oracle::case_record const& record,
                            std::optional<skeleton_solver_demo::snapshot_index> step)
{
    class_counts expected = count_input_edges(record.input);
    for (auto const& loop : record.input.loops)
    {
        expected["vertex"] += static_cast<int>(loop.vertices.size());
    }
    if (std::holds_alternative<skeleton_solver::input_refusal>(record.outcome))
    {
        // Every refusal among these cases names a vertex, which takes the one mark.
        EXPECT_TRUE(std::get<skeleton_solver::input_refusal>(record.outcome).index.has_value());
        ++expected["mark"];
        return expected;
    }
    auto const& stepped = std::get<skeleton_solver::stepped_solve_result>(record.outcome);
    skeleton_solver::graph const& graph = step ? stepped.snapshots[step->value] : stepped.result.graph;
    std::optional<std::span<skeleton_solver::edge const>> before;
    if (step && step->value > 0)
    {
        before = std::span{stepped.snapshots[step->value - 1].edges};
    }
    add_interior_edges(expected, graph, step ? "open" : "unresolved", before);
    int const interior_nodes = static_cast<int>(graph.nodes.size()) - graph.num_exterior_nodes;
    if (interior_nodes > 0)
    {
        expected["skeleton"] += interior_nodes;
    }
    if (!step)
    {
        add_expected_marks(expected, stepped.result);
    }
    return expected;
}

void add_expected_marks(class_counts& expected, skeleton_solver::solve_result const& result)
{
    std::ptrdiff_t const marked = std::ranges::count_if(
        result.diagnostics, [](auto const& diagnostic) { return diagnostic.causality.has_value(); });
    if (marked > 0)
    {
        expected["mark"] += static_cast<int>(marked);
    }
}

class_counts count_drawn(skeleton_solver_demo::canvas_drawing const& drawing)
{
    class_counts counts;
    for (auto const& stroke : drawing.strokes)
    {
        ++counts[std::string{skeleton_solver_demo::spell(stroke.drawn_as)}];
    }
    for (auto const& dot : drawing.dots)
    {
        ++counts[std::string{skeleton_solver_demo::spell(dot.drawn_as)}];
    }
    return counts;
}

void check_node_dots(skeleton_solver_demo::canvas_drawing const& drawing, skeleton_solver::graph const& graph,
                     skeleton_solver_demo::canvas_view view)
{
    for (auto at = static_cast<std::size_t>(graph.num_exterior_nodes); at < graph.nodes.size(); ++at)
    {
        std::optional<skeleton_solver_demo::canvas_point> const centre =
            skeleton_solver_demo::map_to_canvas(view, graph.nodes[at].position);
        ASSERT_TRUE(centre.has_value());
        bool const has_dot = std::ranges::any_of(drawing.dots, [&centre](skeleton_solver_demo::canvas_dot const& dot) {
            return dot.drawn_as == skeleton_solver_demo::element_class::skeleton && dot.centre.x == centre->x
                   && dot.centre.y == centre->y;
        });
        EXPECT_TRUE(has_dot) << "node " << at;
    }
}
}
