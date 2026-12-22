#include "interactive_demo_canvas_fixtures.h"
#include "interactive_demo_rows.h"
#include "test_registry.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/stepped_solve_result.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/element_class.h>
#include <skeleton_solver_demo/element_colour.h>
#include <skeleton_solver_demo/input_selection.h>
#include <skeleton_solver_demo/inspection.h>
#include <skeleton_solver_demo/live_solve.h>
#include <skeleton_solver_demo/panel_queries.h>
#include <skeleton_solver_demo/pointer.h>
#include <skeleton_solver_demo/report_line.h>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/solved_outcome.h>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/index_entry.h>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
// A session that shows the record's outcome as the earlier one: it arrived for the first request, and a second request
// is awaited.
[[nodiscard]] skeleton_solver_demo::session make_solving_session(skeleton_solver_oracle::case_record const& record);
void check_dimmed_result();
void check_dimmed_steps();
void check_no_mark_or_ground();
void check_no_earlier_label();
void check_earlier_refusal();
void check_awaited_first_outcome();
void check_awaited_report();
void check_awaited_pick();
void check_awaited_inspection();
void check_awaited_graph_selection();
void check_awaited_failed_step();
void check_recorded_is_never_dimmed();

void add_dimmed_rows()
{
    add_test("skeleton.interactive_demo.solving.the_earlier_skeleton_is_dimmed_over_the_input", check_dimmed_result);
    add_test("skeleton.interactive_demo.solving.the_earlier_steps_can_be_moved_through", check_dimmed_steps);
    add_test("skeleton.interactive_demo.solving.no_mark_or_failed_ground_of_the_earlier_outcome",
             check_no_mark_or_ground);
    add_test("skeleton.interactive_demo.solving.the_labels_are_the_input_indices", check_no_earlier_label);
    add_test("skeleton.interactive_demo.solving.an_earlier_refusal_leaves_the_input_alone", check_earlier_refusal);
    add_test("skeleton.interactive_demo.solving.the_first_outcome_awaited_leaves_the_input_alone",
             check_awaited_first_outcome);
    add_test("skeleton.interactive_demo.solving.the_report_says_solving_alone", check_awaited_report);
    add_test("skeleton.interactive_demo.solving.a_dimmed_node_or_edge_is_never_picked", check_awaited_pick);
    add_test("skeleton.interactive_demo.solving.only_the_input_is_inspected", check_awaited_inspection);
    add_test("skeleton.interactive_demo.solving.a_selected_node_or_edge_is_dimmed_and_haloes_nothing",
             check_awaited_graph_selection);
    add_test("skeleton.interactive_demo.solving.the_first_failed_step_cannot_be_jumped_to", check_awaited_failed_step);
    add_test("skeleton.interactive_demo.solving.a_record_is_never_dimmed", check_recorded_is_never_dimmed);
}

skeleton_solver_demo::session make_solving_session(skeleton_solver_oracle::case_record const& record)
{
    skeleton_solver_demo::session shown = skeleton_solver_demo::make_replay_session(record);
    skeleton_solver_demo::show_origin(shown, skeleton_solver_demo::shown_origin::solved);
    skeleton_solver_demo::note_solve_request(shown, skeleton_solver_demo::solve_generation{1});
    skeleton_solver_demo::take_solved_outcome(
        shown, {.generation = skeleton_solver_demo::solve_generation{1}, .outcome = record.outcome});
    skeleton_solver_demo::note_solve_request(shown, skeleton_solver_demo::solve_generation{2});
    return shown;
}

void check_dimmed_result()
{
    skeleton_solver_demo::canvas_drawing const drawing = compose_plain(make_solving_session(make_canvas_record()));
    EXPECT_EQ(describe_strokes(drawing),
              (described_texts{"outline 100,300 100,100", "outline 100,100 300,100", "outline 300,100 300,300",
                               "outline 300,300 100,300", "skeleton 100,300 200,200 dimmed",
                               "skeleton 100,100 200,200 dimmed", "skeleton 300,100 200,200 dimmed",
                               "skeleton 300,300 200,200 dimmed"}));
    EXPECT_EQ(describe_dots(drawing), (described_texts{"skeleton 200,200 dimmed", "vertex 100,300", "vertex 100,100",
                                                       "vertex 300,100", "vertex 300,300"}));
    EXPECT_FALSE(drawing.fill.empty());
}

// The step is chosen while solving, and only its edge 4 has a target.
void check_dimmed_steps()
{
    skeleton_solver_demo::session shown = make_solving_session(make_canvas_record());
    skeleton_solver_demo::show_step(shown, skeleton_solver_demo::snapshot_index{0});
    skeleton_solver_demo::canvas_drawing const drawing = compose_plain(shown);
    EXPECT_EQ(describe_class(drawing, skeleton_solver_demo::element_class::skeleton),
              (described_texts{"skeleton 100,300 200,200 dimmed", "skeleton 200,200 dimmed"}));
    EXPECT_EQ(describe_class(drawing, skeleton_solver_demo::element_class::open).size(), 3U);
}

void check_no_mark_or_ground()
{
    skeleton_solver_oracle::case_record record = make_canvas_record();
    get_stepped(record).first_failed_snapshot = std::size_t{0};
    get_stepped(record).result.diagnostics = {make_edge_violation({})};
    skeleton_solver_demo::session shown = make_solving_session(record);
    EXPECT_TRUE(describe_class(compose_plain(shown), skeleton_solver_demo::element_class::mark).empty());
    skeleton_solver_demo::show_step(shown, skeleton_solver_demo::snapshot_index{0});
    EXPECT_EQ(compose_plain(shown).ground, skeleton_solver_demo::region_ground::plain);
}

// The earlier solve removed the second vertex, which the input as shown still names by its own index.
void check_no_earlier_label()
{
    skeleton_solver_demo::session const shown = make_solving_session(make_removal_record());
    EXPECT_EQ(list_labels(shown),
              (described_texts{"v0 106,294", "v1 106,194", "v2 106,94", "v3 306,94", "v4 306,294"}));
    EXPECT_EQ(skeleton_solver_demo::count_removed_vertices(shown).value, 0);
}

void check_earlier_refusal()
{
    skeleton_solver_oracle::case_record record = make_canvas_record();
    record.outcome = skeleton_solver::input_refusal{.kind = skeleton_solver::refusal_kind::non_finite_vertex,
                                                    .loop = skeleton_solver::loop_index{0},
                                                    .index = skeleton_solver::input_vertex_index{2},
                                                    .detail = {}};
    skeleton_solver_demo::session shown = make_solving_session(record);
    skeleton_solver_demo::canvas_drawing const drawing = compose_plain(shown);
    EXPECT_TRUE(describe_class(drawing, skeleton_solver_demo::element_class::mark).empty());
    EXPECT_EQ(drawing.strokes.size(), 4U);
    EXPECT_EQ(drawing.dots.size(), 4U);
    skeleton_solver_demo::select_refusal(shown);
    EXPECT_TRUE(std::holds_alternative<std::monostate>(shown.selected));
}

void check_awaited_first_outcome()
{
    skeleton_solver_demo::session shown = skeleton_solver_demo::make_replay_session(make_canvas_record());
    skeleton_solver_demo::show_origin(shown, skeleton_solver_demo::shown_origin::solved);
    skeleton_solver_demo::note_solve_request(shown, skeleton_solver_demo::solve_generation{1});
    skeleton_solver_demo::canvas_drawing const drawing = compose_plain(shown);
    EXPECT_EQ(drawing.strokes.size(), 4U);
    EXPECT_EQ(drawing.dots.size(), 4U);
    std::vector<skeleton_solver_demo::report_line> const lines =
        skeleton_solver_demo::compose_report(shown, skeleton_solver_oracle::case_roster::none);
    ASSERT_EQ(lines.size(), 1U);
    EXPECT_EQ(lines[0].text, "solving");
}

// The earlier outcome has a removed vertex and a diagnostic, neither of which the report may show or select.
void check_awaited_report()
{
    skeleton_solver_oracle::case_record record = make_removal_record();
    get_stepped(record).result.diagnostics = {make_edge_violation("earlier")};
    skeleton_solver_demo::session shown = make_solving_session(record);
    std::vector<skeleton_solver_demo::report_line> const lines =
        skeleton_solver_demo::compose_report(shown, skeleton_solver_oracle::case_roster::known_defect);
    ASSERT_EQ(lines.size(), 1U);
    EXPECT_EQ(lines[0].text, "solving");
    EXPECT_TRUE(std::holds_alternative<std::monostate>(lines[0].selects));
    skeleton_solver_demo::show_step(shown, skeleton_solver_demo::snapshot_index{0});
    skeleton_solver_demo::select_diagnostic(shown, 0);
    EXPECT_TRUE(std::holds_alternative<std::monostate>(shown.selected));
    EXPECT_TRUE(shown.step.has_value());
}

// The pointer stands on node 4, then on the middle of edge 4, then on the first vertex of the input.
void check_awaited_pick()
{
    skeleton_solver_demo::session const shown = make_solving_session(make_canvas_record());
    EXPECT_EQ(skeleton_solver_demo::pick_element(shown, make_canvas_view(), {.x = 200, .y = 200}),
              skeleton_solver_demo::selection{});
    EXPECT_EQ(skeleton_solver_demo::pick_element(shown, make_canvas_view(), {.x = 150, .y = 250}),
              skeleton_solver_demo::selection{});
    skeleton_solver_demo::selection const first_vertex = skeleton_solver_demo::loop_vertex{
        .loop = skeleton_solver::loop_index{0}, .vertex = skeleton_solver::input_vertex_index{0}};
    EXPECT_EQ(skeleton_solver_demo::pick_element(shown, make_canvas_view(), {.x = 100, .y = 300}), first_vertex);
}

void check_awaited_inspection()
{
    skeleton_solver_demo::session shown = make_solving_session(make_canvas_record());
    EXPECT_TRUE(skeleton_solver_demo::compose_inspection(shown).empty());
    skeleton_solver_demo::select_element(shown, skeleton_solver::edge_id{4});
    EXPECT_TRUE(skeleton_solver_demo::compose_inspection(shown).empty());
    skeleton_solver_demo::select_element(
        shown, skeleton_solver_demo::loop_vertex{.loop = skeleton_solver::loop_index{0},
                                                 .vertex = skeleton_solver::input_vertex_index{0}});
    EXPECT_EQ(skeleton_solver_demo::compose_inspection(shown).size(), 2U);
    skeleton_solver_demo::select_element(shown,
                                         skeleton_solver_demo::loop_edge{.loop = skeleton_solver::loop_index{0},
                                                                         .edge = skeleton_solver::input_edge_index{0}});
    EXPECT_EQ(skeleton_solver_demo::compose_inspection(shown).size(), 2U);
    skeleton_solver_demo::session reversed = make_solving_session(make_reversed_record());
    skeleton_solver_demo::select_element(reversed, skeleton_solver::loop_index{0});
    EXPECT_EQ(skeleton_solver_demo::compose_inspection(reversed),
              (described_texts{"loop 0", "vertices 4", "weights 0"}));
}

// Node 4 is the centre, edge 4 runs to it from the first corner, and node 0 stands on that corner.
void check_awaited_graph_selection()
{
    skeleton_solver_demo::session shown = make_solving_session(make_canvas_record());
    skeleton_solver_demo::select_element(shown, skeleton_solver::edge_id{4});
    EXPECT_EQ(describe_class(compose_plain(shown), skeleton_solver_demo::element_class::skeleton).front(),
              "skeleton 100,300 200,200 dimmed");
    skeleton_solver_demo::select_element(shown, skeleton_solver::node_id{4});
    EXPECT_EQ(describe_class(compose_plain(shown), skeleton_solver_demo::element_class::skeleton).back(),
              "skeleton 200,200 dimmed");
    skeleton_solver_demo::selection const corner = skeleton_solver::node_id{0};
    skeleton_solver_demo::select_element(shown, corner);
    EXPECT_EQ(skeleton_solver_demo::get_input_selection(shown), corner);
    EXPECT_EQ(describe_class(compose_plain(shown), skeleton_solver_demo::element_class::vertex).front(),
              "vertex 100,300");
}

// The record names snapshot 0, which the jump reaches only where the record itself is shown.
void check_awaited_failed_step()
{
    skeleton_solver_oracle::case_record record = make_canvas_record();
    get_stepped(record).first_failed_snapshot = std::size_t{0};
    skeleton_solver_demo::session shown = make_solving_session(record);
    EXPECT_EQ(skeleton_solver_demo::find_first_failed_snapshot(shown), std::nullopt);
    skeleton_solver_demo::show_origin(shown, skeleton_solver_demo::shown_origin::recorded);
    EXPECT_EQ(skeleton_solver_demo::find_first_failed_snapshot(shown), std::optional<std::size_t>{0U});
}

void check_recorded_is_never_dimmed()
{
    skeleton_solver_demo::session shown = make_solving_session(make_canvas_record());
    skeleton_solver_demo::show_origin(shown, skeleton_solver_demo::shown_origin::recorded);
    EXPECT_EQ(describe_class(compose_plain(shown), skeleton_solver_demo::element_class::skeleton).front(),
              "skeleton 100,300 200,200");
    std::vector<skeleton_solver_demo::report_line> const lines =
        skeleton_solver_demo::compose_report(shown, skeleton_solver_oracle::case_roster::none);
    ASSERT_FALSE(lines.empty());
    EXPECT_NE(lines[0].text, "solving");
}
}
