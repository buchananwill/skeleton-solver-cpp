#include "interactive_demo_edit_rows.h"
#include "interactive_demo_session_rows.h"
#include "test_registry.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/input_refusal.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/session.h>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::input_edge_index;
using skeleton_solver::input_vertex_index;
using skeleton_solver::loop_index;
using skeleton_solver::refusal_kind;
using skeleton_solver_demo::session;
using skeleton_solver_demo::shown_origin;
using skeleton_solver_demo::snapshot_index;

struct refusal_choice_row
{
    std::string name;
    skeleton_solver::input_refusal refusal;
    std::string expected;
};

[[nodiscard]] std::vector<refusal_choice_row> make_refusal_choice_rows();
void check_refusal_choice(refusal_choice_row const& row);
void check_selection_outlives_step_and_origin();
void check_diagnostic_at_a_node();
void check_diagnostic_at_an_edge();
void check_diagnostic_without_an_element();
void check_diagnostic_place_beyond_the_diagnostics();
void check_diagnostic_without_a_result();
void check_diagnostic_moves_the_step_to_the_result();
void check_refusal_without_a_refusal();

void add_selecting_rows()
{
    add_test("skeleton.interactive_demo.session.selecting_outlives_a_step_and_an_origin",
             check_selection_outlives_step_and_origin);
    add_test("skeleton.interactive_demo.session.selecting_a_diagnostic_at_a_node", check_diagnostic_at_a_node);
    add_test("skeleton.interactive_demo.session.selecting_a_diagnostic_at_an_edge", check_diagnostic_at_an_edge);
    add_test("skeleton.interactive_demo.session.selecting_a_diagnostic_without_an_element",
             check_diagnostic_without_an_element);
    add_test("skeleton.interactive_demo.session.selecting_a_diagnostic_beyond_the_diagnostics",
             check_diagnostic_place_beyond_the_diagnostics);
    add_test("skeleton.interactive_demo.session.selecting_a_diagnostic_without_a_result",
             check_diagnostic_without_a_result);
    add_test("skeleton.interactive_demo.session.selecting_a_diagnostic_moves_the_step_to_the_result",
             check_diagnostic_moves_the_step_to_the_result);
    add_test("skeleton.interactive_demo.session.selecting_a_refusal_where_none_is_shown",
             check_refusal_without_a_refusal);
    for (refusal_choice_row const& row : make_refusal_choice_rows())
    {
        add_test("skeleton.interactive_demo.session.selecting_a_refusal_" + row.name,
                 [row] { check_refusal_choice(row); });
    }
}

std::vector<refusal_choice_row> make_refusal_choice_rows()
{
    return {
        {.name = "with_a_vertex",
         .refusal = {.kind = refusal_kind::non_finite_vertex,
                     .loop = loop_index{0},
                     .index = input_vertex_index{2},
                     .detail = "vertex"},
         .expected = "vertex 0 2"},
        {.name = "with_an_edge",
         .refusal = {.kind = refusal_kind::weight_not_finite_positive,
                     .loop = loop_index{1},
                     .index = input_edge_index{3},
                     .detail = "edge"},
         .expected = "edge 1 3"},
        {.name = "with_a_loop_alone",
         .refusal =
             {.kind = refusal_kind::self_intersecting, .loop = loop_index{1}, .index = std::nullopt, .detail = "loop"},
         .expected = "loop 1"},
        {.name = "with_nothing",
         .refusal =
             {.kind = refusal_kind::input_too_large, .loop = std::nullopt, .index = std::nullopt, .detail = "nothing"},
         .expected = "none"},
        {.name = "with_an_edge_index_and_no_loop",
         .refusal = {.kind = refusal_kind::weight_count,
                     .loop = std::nullopt,
                     .index = input_edge_index{1},
                     .detail = "no loop"},
         .expected = "edge 0 1"},
        {.name = "with_a_vertex_index_and_no_loop",
         .refusal = {.kind = refusal_kind::non_finite_vertex,
                     .loop = std::nullopt,
                     .index = input_vertex_index{2},
                     .detail = "no loop"},
         .expected = "vertex 0 2"},
    };
}

// A node selected beforehand is replaced, so the row shows that the refusal's own choice was made.
void check_refusal_choice(refusal_choice_row const& row)
{
    session shown = make_recorded_session(make_refused_record(row.refusal));
    skeleton_solver_demo::select_element(shown, skeleton_solver::node_id{3});
    skeleton_solver_demo::select_refusal(shown);
    EXPECT_EQ(describe_selection(shown.selected), row.expected);
}

void check_selection_outlives_step_and_origin()
{
    session shown = make_recorded_session(make_solved_record());
    skeleton_solver_demo::select_element(shown, skeleton_solver::edge_id{5});
    skeleton_solver_demo::show_step(shown, snapshot_index{0});
    EXPECT_EQ(describe_selection(shown.selected), "graph edge 5");
    skeleton_solver_demo::show_step(shown, snapshot_index{2});
    skeleton_solver_demo::show_origin(shown, shown_origin::solved);
    skeleton_solver_demo::show_step(shown, std::nullopt);
    EXPECT_EQ(describe_selection(shown.selected), "graph edge 5");
}

void check_diagnostic_at_a_node()
{
    session shown = make_recorded_session(make_solved_record());
    skeleton_solver_demo::select_diagnostic(shown, 0);
    EXPECT_EQ(describe_selection(shown.selected), "node 7");
}

void check_diagnostic_at_an_edge()
{
    session shown = make_recorded_session(make_solved_record());
    skeleton_solver_demo::select_diagnostic(shown, 1);
    EXPECT_EQ(describe_selection(shown.selected), "graph edge 5");
}

void check_diagnostic_without_an_element()
{
    session shown = make_recorded_session(make_solved_record());
    skeleton_solver_demo::select_element(shown, skeleton_solver::node_id{3});
    skeleton_solver_demo::select_diagnostic(shown, 2);
    EXPECT_EQ(describe_selection(shown.selected), "none");
}

void check_diagnostic_place_beyond_the_diagnostics()
{
    session shown = make_recorded_session(make_solved_record());
    skeleton_solver_demo::select_element(shown, loop_index{0});
    skeleton_solver_demo::select_diagnostic(shown, 3);
    EXPECT_EQ(describe_selection(shown.selected), "loop 0");
    skeleton_solver_demo::select_diagnostic(shown, static_cast<std::size_t>(-1));
    EXPECT_EQ(describe_selection(shown.selected), "loop 0");
}

// An input with no outcome and a refusal have no result whose diagnostics could be chosen.
void check_diagnostic_without_a_result()
{
    session plain = skeleton_solver_demo::make_session(make_square_input({}));
    skeleton_solver_demo::select_element(plain, loop_index{0});
    skeleton_solver_demo::select_diagnostic(plain, 0);
    EXPECT_EQ(describe_selection(plain.selected), "loop 0");
    session refused = make_recorded_session(make_too_few_vertices_record());
    skeleton_solver_demo::select_element(refused, loop_index{0});
    skeleton_solver_demo::select_diagnostic(refused, 0);
    EXPECT_EQ(describe_selection(refused.selected), "loop 0");
}

// The element's id is the result's, so choosing a diagnostic shows the result; a place the result lacks changes
// nothing.
void check_diagnostic_moves_the_step_to_the_result()
{
    session shown = make_recorded_session(make_solved_record());
    skeleton_solver_demo::show_step(shown, snapshot_index{1});
    skeleton_solver_demo::select_diagnostic(shown, 3);
    EXPECT_EQ(shown.step, std::optional<snapshot_index>{snapshot_index{1}});
    skeleton_solver_demo::select_diagnostic(shown, 0);
    EXPECT_FALSE(shown.step.has_value());
    EXPECT_EQ(get_shown_mark(shown), std::optional<int>{result_mark});
}

void check_refusal_without_a_refusal()
{
    session shown = make_recorded_session(make_solved_record());
    skeleton_solver_demo::select_element(shown, loop_index{0});
    skeleton_solver_demo::select_refusal(shown);
    EXPECT_EQ(describe_selection(shown.selected), "loop 0");
    session plain = skeleton_solver_demo::make_session(make_square_input({}));
    skeleton_solver_demo::select_element(plain, loop_index{0});
    skeleton_solver_demo::select_refusal(plain);
    EXPECT_EQ(describe_selection(plain.selected), "loop 0");
}
}
