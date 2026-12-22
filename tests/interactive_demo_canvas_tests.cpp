#include "corpus_path.h"
#include "corpus_read.h"
#include "headless_demo_class_counts.h"
#include "interactive_demo_canvas_rows.h"
#include "interactive_demo_rows.h"
#include "picture_reading.h"
#include "replay_source.h"
#include "test_registry.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <limits>
#include <optional>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/element_class.h>
#include <skeleton_solver_demo/element_colour.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/source_failure.h>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/index_entry.h>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using described = std::vector<std::string>;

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
void check_failed_ground_step();
void check_newly_targeted_step();
void check_stubs();
void check_painting_order();
void check_clipping();
void check_not_drawn();
void check_diagnostic_marks();
void check_refused_vertex();
void check_refused_edge();
void check_refused_loop();
void check_without_outcome();
[[nodiscard]] skeleton_solver_demo::canvas_drawing compose_plain(skeleton_solver_demo::session const& shown);
[[nodiscard]] skeleton_solver_demo::canvas_drawing compose_refused(skeleton_solver::input_refusal refusal);

bool is_drawn_suite(std::string_view suite)
{
    return suite == "single" || suite == "weighted" || suite == "holed";
}

void add_canvas_rows()
{
    for (auto const& entry : read_committed_index())
    {
        add_case_row(entry);
    }
    add_test("skeleton.interactive_demo.canvas.failed_ground_on_the_first_failed_snapshot_alone",
             check_failed_ground_step);
    add_test("skeleton.interactive_demo.canvas.newly_targeted_from_step_1", check_newly_targeted_step);
    add_test("skeleton.interactive_demo.canvas.stubs_are_24_points_and_a_basis_without_direction_is_a_dot",
             check_stubs);
    add_test("skeleton.interactive_demo.canvas.painted_in_order", check_painting_order);
    add_test("skeleton.interactive_demo.canvas.lines_are_clipped_to_the_canvas", check_clipping);
    add_test("skeleton.interactive_demo.canvas.what_cannot_be_drawn_is_counted", check_not_drawn);
    add_test("skeleton.interactive_demo.canvas.diagnostics_are_marked_at_the_result_alone", check_diagnostic_marks);
    add_test("skeleton.interactive_demo.canvas.a_refusal_marks_its_vertex", check_refused_vertex);
    add_test("skeleton.interactive_demo.canvas.a_refusal_marks_its_edge", check_refused_edge);
    add_test("skeleton.interactive_demo.canvas.a_refusal_marks_its_loop", check_refused_loop);
    add_test("skeleton.interactive_demo.canvas.no_graph_without_an_outcome", check_without_outcome);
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
    skeleton_solver_demo::session shown = skeleton_solver_demo::make_replay_session(record);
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
    auto const graph = skeleton_solver_demo::get_shown_graph(shown);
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
    for (auto const& diagnostic : result.diagnostics)
    {
        if (diagnostic.causality)
        {
            ++expected["mark"];
        }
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

void check_failed_ground_step()
{
    skeleton_solver_oracle::case_record record = make_canvas_record();
    get_stepped(record).first_failed_snapshot = std::size_t{0};
    skeleton_solver_demo::session shown = make_shown_record(record);
    EXPECT_EQ(compose_plain(shown).ground, skeleton_solver_demo::region_ground::plain);
    skeleton_solver_demo::show_step(shown, skeleton_solver_demo::snapshot_index{0});
    EXPECT_EQ(compose_plain(shown).ground, skeleton_solver_demo::region_ground::failed);

    get_stepped(record).first_failed_snapshot = std::size_t{1};
    skeleton_solver_demo::session beyond = make_shown_record(record);
    skeleton_solver_demo::show_step(beyond, skeleton_solver_demo::snapshot_index{0});
    EXPECT_EQ(compose_plain(beyond).ground, skeleton_solver_demo::region_ground::plain);
}

// Step 1's edge 5 gained its target since step 0, and edge 4 had it already.
void check_newly_targeted_step()
{
    skeleton_solver_oracle::case_record record = make_canvas_record();
    skeleton_solver::stepped_solve_result& stepped = get_stepped(record);
    skeleton_solver::graph second = stepped.snapshots[0];
    second.edges[5].target = skeleton_solver::node_id{4};
    stepped.snapshots.push_back(second);
    skeleton_solver_demo::session shown = make_shown_record(record);
    skeleton_solver_demo::show_step(shown, skeleton_solver_demo::snapshot_index{1});
    EXPECT_EQ(describe_class(compose_plain(shown), skeleton_solver_demo::element_class::newly_targeted),
              (described{"new 100,100 200,200"}));
    skeleton_solver_demo::show_step(shown, std::nullopt);
    EXPECT_TRUE(describe_class(compose_plain(shown), skeleton_solver_demo::element_class::newly_targeted).empty());
}

// The bases are (0, 1), whose stub rises 24 points, (3, 0) and one that is not a number.
void check_stubs()
{
    skeleton_solver_oracle::case_record record = make_canvas_record();
    skeleton_solver::stepped_solve_result& stepped = get_stepped(record);
    stepped.snapshots[0].edges[5].basis = {.x = 0, .y = 1};
    stepped.snapshots[0].edges[6].basis = {.x = 3, .y = 0};
    stepped.snapshots[0].edges[7].basis = {.x = std::numeric_limits<double>::quiet_NaN(), .y = 0};
    skeleton_solver_demo::session shown = make_shown_record(record);
    skeleton_solver_demo::show_step(shown, skeleton_solver_demo::snapshot_index{0});
    EXPECT_EQ(describe_class(compose_plain(shown), skeleton_solver_demo::element_class::open),
              (described{"open 100,100 100,76", "open 300,100", "open 300,300"}));
}

void check_painting_order()
{
    skeleton_solver_oracle::case_record record = make_canvas_record();
    get_stepped(record).result.diagnostics = {
        {.kind = skeleton_solver::diagnostic_kind::causality_violation,
         .detail = {},
         .causality = skeleton_solver::causality_detail{.oracle = skeleton_solver::causality_oracle::offset,
                                                        .element_id = skeleton_solver::edge_id{4},
                                                        .magnitude = 1}}};
    skeleton_solver_demo::canvas_drawing const drawing = compose_plain(make_shown_record(record));
    EXPECT_EQ(describe_strokes(drawing),
              (described{"outline 100,300 100,100", "outline 100,100 300,100", "outline 300,100 300,300",
                         "outline 300,300 100,300", "skeleton 100,300 200,200", "skeleton 100,100 200,200",
                         "skeleton 300,100 200,200", "skeleton 300,300 200,200", "mark 100,300 200,200"}));
    EXPECT_EQ(describe_dots(drawing),
              (described{"skeleton 200,200", "vertex 100,300", "vertex 100,100", "vertex 300,100", "vertex 300,300"}));
    EXPECT_FALSE(drawing.fill.empty());
}

// Node 4 moved to (10, 2), which maps to (600, 200): each edge to it is cut at x = 400, and an edge whose two ends lie
// beyond the canvas is not drawn and not counted.
void check_clipping()
{
    skeleton_solver_oracle::case_record record = make_canvas_record();
    skeleton_solver::graph& graph = get_stepped(record).result.graph;
    graph.nodes[4].position = {.x = 10, .y = 2};
    graph.nodes[0].position = {.x = 10, .y = 0};
    skeleton_solver_demo::canvas_drawing const drawing = compose_plain(make_shown_record(record));
    EXPECT_EQ(describe_class(drawing, skeleton_solver_demo::element_class::skeleton),
              (described{"skeleton 100,100 400,160", "skeleton 300,100 400,133", "skeleton 300,300 400,267",
                         "skeleton 600,200"}));
    EXPECT_EQ(drawing.not_drawn.value, 0);
}

// An input vertex that is not finite loses its handle and its two edges, and an edge id and a node id out of range are
// not followed.
void check_not_drawn()
{
    skeleton_solver_oracle::case_record record = make_canvas_record();
    record.input.loops[0].vertices[0].x = std::numeric_limits<double>::infinity();
    skeleton_solver::graph& graph = get_stepped(record).result.graph;
    graph.interior_edges[0].edge_id = skeleton_solver::edge_id{99};
    graph.edges[5].target = skeleton_solver::node_id{99};
    skeleton_solver_demo::canvas_drawing const drawing = compose_plain(make_shown_record(record));
    EXPECT_EQ(drawing.not_drawn.value, 5);
    EXPECT_EQ(drawing.strokes.size(), 4U);
    EXPECT_TRUE(drawing.fill.empty());
}

void check_diagnostic_marks()
{
    skeleton_solver_oracle::case_record record = make_canvas_record();
    get_stepped(record).result.diagnostics = {
        {.kind = skeleton_solver::diagnostic_kind::causality_violation,
         .detail = {},
         .causality = skeleton_solver::causality_detail{.oracle = skeleton_solver::causality_oracle::clearance,
                                                        .element_id = skeleton_solver::node_id{4},
                                                        .magnitude = 1}},
        {.kind = skeleton_solver::diagnostic_kind::step_failure, .detail = {}, .causality = std::nullopt}};
    skeleton_solver_demo::session shown = make_shown_record(record);
    EXPECT_EQ(describe_class(compose_plain(shown), skeleton_solver_demo::element_class::mark),
              (described{"mark 200,200"}));
    skeleton_solver_demo::show_step(shown, skeleton_solver_demo::snapshot_index{0});
    EXPECT_TRUE(describe_class(compose_plain(shown), skeleton_solver_demo::element_class::mark).empty());
}

void check_refused_vertex()
{
    skeleton_solver_demo::canvas_drawing const drawing =
        compose_refused({.kind = skeleton_solver::refusal_kind::non_finite_vertex,
                         .loop = std::nullopt,
                         .index = skeleton_solver::input_vertex_index{2},
                         .detail = {}});
    EXPECT_EQ(describe_class(drawing, skeleton_solver_demo::element_class::mark), (described{"mark 300,100"}));
    EXPECT_EQ(drawing.strokes.size(), 4U);
}

void check_refused_edge()
{
    skeleton_solver_demo::canvas_drawing const drawing =
        compose_refused({.kind = skeleton_solver::refusal_kind::weight_not_finite_positive,
                         .loop = skeleton_solver::loop_index{0},
                         .index = skeleton_solver::input_edge_index{1},
                         .detail = {}});
    EXPECT_EQ(describe_class(drawing, skeleton_solver_demo::element_class::mark), (described{"mark 100,100 300,100"}));
}

void check_refused_loop()
{
    skeleton_solver_demo::canvas_drawing const drawing =
        compose_refused({.kind = skeleton_solver::refusal_kind::too_few_vertices,
                         .loop = skeleton_solver::loop_index{0},
                         .index = std::nullopt,
                         .detail = {}});
    EXPECT_EQ(
        describe_class(drawing, skeleton_solver_demo::element_class::mark),
        (described{"mark 100,300 100,100", "mark 100,100 300,100", "mark 300,100 300,300", "mark 300,300 100,300"}));
}

void check_without_outcome()
{
    skeleton_solver_demo::session shown = make_shown_record(make_canvas_record());
    skeleton_solver_demo::show_origin(shown, skeleton_solver_demo::shown_origin::solved);
    skeleton_solver_demo::canvas_drawing const drawing = compose_plain(shown);
    EXPECT_EQ(drawing.strokes.size(), 4U);
    EXPECT_EQ(drawing.dots.size(), 4U);
    EXPECT_EQ(drawing.ground, skeleton_solver_demo::region_ground::plain);
}

skeleton_solver_demo::canvas_drawing compose_plain(skeleton_solver_demo::session const& shown)
{
    return skeleton_solver_demo::compose_canvas(shown, make_canvas_view(), skeleton_solver_demo::id_labels::hidden);
}

skeleton_solver_demo::canvas_drawing compose_refused(skeleton_solver::input_refusal refusal)
{
    skeleton_solver_oracle::case_record record = make_canvas_record();
    record.outcome = std::move(refusal);
    return compose_plain(make_shown_record(record));
}
}
