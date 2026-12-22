#include "corpus_path.h"
#include "interactive_demo_edit_rows.h"
#include "interactive_demo_rows.h"
#include "interactive_demo_session_rows.h"
#include "replay_source.h"
#include "test_registry.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/opened_input.h>
#include <skeleton_solver_demo/panel_queries.h>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/solve_input.h>
#include <skeleton_solver_demo/source_failure.h>
#include <skeleton_solver_oracle/index_entry.h>
#include <skeleton_solver_oracle/roster_name.h>
#include <string>
#include <variant>

namespace skeleton_solver_tests::detail
{
using skeleton_solver_demo::loop_edge;
using skeleton_solver_demo::loop_vertex;
using skeleton_solver_demo::opened_input;
using skeleton_solver_demo::selection;
using skeleton_solver_demo::session;
using skeleton_solver_oracle::case_roster;

void check_vertex_position();
void check_edge_weight();
void check_selected_loop();
void check_unedited_case();
void check_first_failed_snapshot();
void check_floor_text();
void check_starting_opened();
void check_opened_roster();
void check_replay_case_path();
void check_roster_spellings();
[[nodiscard]] loop_vertex name_vertex(int loop, int vertex);
[[nodiscard]] loop_edge name_edge(int loop, int edge);
// The selected loop's number, or nothing.
[[nodiscard]] std::optional<int> find_loop_number(selection const& chosen);

void add_panel_query_rows()
{
    add_test("skeleton.interactive_demo.panels.vertex_position_is_the_named_vertex", check_vertex_position);
    add_test("skeleton.interactive_demo.panels.weight_is_the_named_edge_s", check_edge_weight);
    add_test("skeleton.interactive_demo.panels.selected_loop_holds_the_selection", check_selected_loop);
    add_test("skeleton.interactive_demo.panels.case_is_unedited_at_its_first_state_alone", check_unedited_case);
    add_test("skeleton.interactive_demo.panels.first_failed_snapshot_is_the_record_s", check_first_failed_snapshot);
    add_test("skeleton.interactive_demo.panels.floor_text_is_a_number_or_no_floor", check_floor_text);
    add_test("skeleton.interactive_demo.panels.starting_input_is_listed_under_no_roster", check_starting_opened);
    add_test("skeleton.interactive_demo.panels.opened_case_keeps_its_list_roster", check_opened_roster);
    add_test("skeleton.interactive_demo.panels.case_path_lies_under_the_oracle", check_replay_case_path);
    add_test("skeleton.interactive_demo.panels.roster_is_spelled_as_the_index_writes_it", check_roster_spellings);
}

loop_vertex name_vertex(int loop, int vertex)
{
    return {.loop = skeleton_solver::loop_index{loop}, .vertex = skeleton_solver::input_vertex_index{vertex}};
}

loop_edge name_edge(int loop, int edge)
{
    return {.loop = skeleton_solver::loop_index{loop}, .edge = skeleton_solver::input_edge_index{edge}};
}

std::optional<int> find_loop_number(selection const& chosen)
{
    std::optional<skeleton_solver::loop_index> const loop = skeleton_solver_demo::find_selected_loop(chosen);
    return loop ? std::optional{loop->value} : std::nullopt;
}

void check_vertex_position()
{
    skeleton_solver_demo::solve_input const input = make_square_input({});
    skeleton_solver::vector2 const held = skeleton_solver_demo::find_vertex_position(input, name_vertex(0, 2))
                                              .value_or(skeleton_solver::vector2{.x = -1, .y = -1});
    EXPECT_EQ(held.x, 4.0);
    EXPECT_EQ(held.y, 4.0);
    EXPECT_FALSE(skeleton_solver_demo::find_vertex_position(input, name_vertex(0, 4)).has_value());
    EXPECT_FALSE(skeleton_solver_demo::find_vertex_position(input, name_vertex(0, -1)).has_value());
    EXPECT_FALSE(skeleton_solver_demo::find_vertex_position(input, name_vertex(1, 0)).has_value());
}

void check_edge_weight()
{
    skeleton_solver_demo::solve_input const weighted = make_square_input({1, 2, 3, 5});
    auto const last = skeleton_solver_demo::find_weight(weighted, name_edge(0, 3));
    EXPECT_EQ(last.value_or(skeleton_solver_demo::edge_weight{0}).value, 5.0);
    EXPECT_FALSE(skeleton_solver_demo::holds_edge(weighted, name_edge(0, 4)));
    EXPECT_FALSE(skeleton_solver_demo::holds_edge(weighted, name_edge(1, 0)));
    for (skeleton_solver_demo::solve_input const& input : {make_square_input({}), make_square_input({1, 2})})
    {
        EXPECT_TRUE(skeleton_solver_demo::holds_edge(input, name_edge(0, 0)));
        EXPECT_FALSE(skeleton_solver_demo::find_weight(input, name_edge(0, 0)).has_value());
    }
}

void check_selected_loop()
{
    EXPECT_EQ(find_loop_number(skeleton_solver::loop_index{1}), std::optional{1});
    EXPECT_EQ(find_loop_number(name_vertex(2, 0)), std::optional{2});
    EXPECT_EQ(find_loop_number(name_edge(3, 0)), std::optional{3});
    EXPECT_EQ(find_loop_number(skeleton_solver::node_id{1}), std::nullopt);
    EXPECT_EQ(find_loop_number(skeleton_solver::edge_id{1}), std::nullopt);
    EXPECT_EQ(find_loop_number(selection{}), std::nullopt);
}

void check_unedited_case()
{
    EXPECT_FALSE(skeleton_solver_demo::is_unedited_case(skeleton_solver_demo::make_session(make_square_input({}))));
    session shown = skeleton_solver_demo::make_replay_session(make_solved_record());
    EXPECT_TRUE(skeleton_solver_demo::is_unedited_case(shown));
    skeleton_solver_demo::preview_edit(shown, make_move(0, {.x = 1, .y = 1}));
    EXPECT_FALSE(skeleton_solver_demo::is_unedited_case(shown));
    skeleton_solver_demo::cancel_preview(shown);
    skeleton_solver_demo::make_edit(shown, make_move(0, {.x = 1, .y = 1}));
    EXPECT_FALSE(skeleton_solver_demo::is_unedited_case(shown));
    skeleton_solver_demo::undo_edit(shown);
    EXPECT_TRUE(skeleton_solver_demo::is_unedited_case(shown));
}

// The record's index lies beyond its three snapshots; it is given as recorded, for the window to refuse.
void check_first_failed_snapshot()
{
    session const solved = skeleton_solver_demo::make_replay_session(make_solved_record());
    EXPECT_EQ(skeleton_solver_demo::find_first_failed_snapshot(solved), std::optional<std::size_t>{9U});
    session const refused = skeleton_solver_demo::make_replay_session(make_too_few_vertices_record());
    EXPECT_EQ(skeleton_solver_demo::find_first_failed_snapshot(refused), std::nullopt);
    session const unsolved = skeleton_solver_demo::make_session(make_square_input({}));
    EXPECT_EQ(skeleton_solver_demo::find_first_failed_snapshot(unsolved), std::nullopt);
}

void check_floor_text()
{
    auto const none = skeleton_solver_demo::parse_floor("");
    EXPECT_TRUE(none && !none->value);
    auto const number = skeleton_solver_demo::parse_floor("2.5");
    EXPECT_TRUE(number && number->value == std::optional{2.5});
    EXPECT_FALSE(skeleton_solver_demo::parse_floor("2.5x").has_value());
}

void check_starting_opened()
{
    opened_input const start = skeleton_solver_demo::make_starting_opened();
    EXPECT_EQ(start.kind, skeleton_solver_demo::opening_kind::starting_input);
    EXPECT_EQ(start.listed, case_roster::none);
    EXPECT_FALSE(start.shown.opened.has_value());
}

void check_opened_roster()
{
    std::string const path = make_corpus_path("cases/single/square.case");
    auto const read = skeleton_solver_demo::open_input(path, case_roster::known_defect);
    ASSERT_TRUE(std::holds_alternative<opened_input>(read));
    auto const& opened = std::get<opened_input>(read);
    EXPECT_EQ(opened.kind, skeleton_solver_demo::opening_kind::opened_case);
    EXPECT_EQ(opened.listed, case_roster::known_defect);
    EXPECT_TRUE(opened.shown.opened.has_value());
    auto const absent = skeleton_solver_demo::open_input(path + ".absent", case_roster::known_defect);
    EXPECT_TRUE(std::holds_alternative<skeleton_solver_demo::source_failure>(absent));
}

void check_replay_case_path()
{
    skeleton_solver_oracle::index_entry const entry{
        .suite = skeleton_solver_oracle::suite_name{"single"},
        .name = skeleton_solver_oracle::case_name{"square"},
        .authority = skeleton_solver_oracle::case_authority{},
        .roster = case_roster::none,
        .title = skeleton_solver_oracle::case_title{},
    };
    EXPECT_EQ(skeleton_solver_demo::make_replay_case_path("oracle", entry), "oracle/cases/single/square.case");
}

void check_roster_spellings()
{
    EXPECT_EQ(skeleton_solver_oracle::spell(case_roster::none), "-");
    EXPECT_EQ(skeleton_solver_oracle::spell(case_roster::clean), "clean");
    EXPECT_EQ(skeleton_solver_oracle::spell(case_roster::known_defect), "known_defect");
}
}
