#include "graph_fixtures.h"
#include "interactive_demo_canvas_fixtures.h"
#include "interactive_demo_rows.h"
#include "interactive_demo_session_rows.h"
#include "test_registry.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/stepped_solve_result.h>

#include <gtest/gtest.h>

#include <optional>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_oracle/case_record.h>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
struct selection_row
{
    std::string name;
    skeleton_solver_demo::selection chosen;
    std::optional<skeleton_solver_demo::snapshot_index> step;
    described_texts expected; // the selected strokes and then dots, as described
};

[[nodiscard]] std::vector<selection_row> make_selection_rows();
void check_selection(selection_row const& row);

void add_canvas_selection_rows()
{
    for (selection_row const& row : make_selection_rows())
    {
        add_test("skeleton.interactive_demo.look.selected_" + row.name, [row] { check_selection(row); });
    }
}

std::vector<selection_row> make_selection_rows()
{
    skeleton_solver::loop_index const outline{0};
    return {
        {.name = "nothing", .chosen = {}, .step = std::nullopt, .expected = {}},
        {.name = "loop",
         .chosen = outline,
         .step = std::nullopt,
         .expected = {"outline 100,300 100,100 selected", "outline 100,100 300,100 selected",
                      "outline 300,100 300,300 selected", "outline 300,300 100,300 selected"}},
        {.name = "input_vertex",
         .chosen = skeleton_solver_demo::loop_vertex{.loop = outline, .vertex = skeleton_solver::input_vertex_index{1}},
         .step = std::nullopt,
         .expected = {"vertex 100,100 selected"}},
        {.name = "input_edge",
         .chosen = skeleton_solver_demo::loop_edge{.loop = outline, .edge = skeleton_solver::input_edge_index{1}},
         .step = std::nullopt,
         .expected = {"outline 100,100 300,100 selected"}},
        {.name = "interior_node",
         .chosen = skeleton_solver::node_id{4},
         .step = std::nullopt,
         .expected = {"skeleton 200,200 selected"}},
        {.name = "exterior_node",
         .chosen = skeleton_solver::node_id{2},
         .step = std::nullopt,
         .expected = {"vertex 300,100 selected"}},
        {.name = "interior_edge",
         .chosen = skeleton_solver::edge_id{5},
         .step = std::nullopt,
         .expected = {"skeleton 100,100 200,200 selected"}},
        {.name = "exterior_edge",
         .chosen = skeleton_solver::edge_id{2},
         .step = std::nullopt,
         .expected = {"outline 300,100 300,300 selected"}},
        {.name = "node_born_later_in_the_result",
         .chosen = skeleton_solver::node_id{5},
         .step = std::nullopt,
         .expected = {"skeleton 150,250 selected"}},
        {.name = "node_not_in_this_step",
         .chosen = skeleton_solver::node_id{5},
         .step = skeleton_solver_demo::snapshot_index{0},
         .expected = {}},
    };
}

void check_selection(selection_row const& row)
{
    skeleton_solver_oracle::case_record record = make_canvas_record();
    // Node 5 is the result's alone: no snapshot holds it.
    get_stepped(record).result.graph.nodes.push_back(make_node({.x = 1, .y = 1}));
    skeleton_solver_demo::session shown = make_recorded_session(record);
    skeleton_solver_demo::show_step(shown, row.step);
    skeleton_solver_demo::select_element(shown, row.chosen);
    skeleton_solver_demo::canvas_drawing const drawing = compose_plain(shown);
    described_texts selected = describe_strokes(drawing);
    described_texts const dots = describe_dots(drawing);
    selected.insert(selected.end(), dots.begin(), dots.end());
    std::erase_if(selected, [](std::string const& text) { return !text.ends_with(" selected"); });
    EXPECT_EQ(selected, row.expected);
}
}
