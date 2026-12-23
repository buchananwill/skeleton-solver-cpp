#include "default_floor.h"
#include "interactive_demo_edit_rows.h"
#include "interactive_demo_rows.h"
#include "interactive_demo_session_rows.h"
#include "interactive_demo_solve_fixtures.h"
#include "solve_invariants.h"
#include "solve_outcome_bits.h"
#include "test_registry.h"

#include <skeleton_solver/solve_skeleton_stepped.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/strong_value.h>
#include <skeleton_solver/winding_policy.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <skeleton_solver_demo/edit.h>
#include <skeleton_solver_demo/live_solve.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/solve_input.h>
#include <skeleton_solver_demo/solve_worker.h>
#include <skeleton_solver_demo/solved_outcome.h>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver_demo::session;
using skeleton_solver_demo::shown_origin;
using skeleton_solver_demo::snapshot_index;

using session_action = std::function<void(session&)>;
using editing = void (&)(session&, skeleton_solver_demo::edit);

using arranging = skeleton_solver::strong_value<struct arranging_tag, session_action>; // before the request stands
using acting = skeleton_solver::strong_value<struct acting_tag, session_action>;

struct request_row
{
    std::string name;
    arranging arrange;
    acting act;
    bool is_emptied{};
};

[[nodiscard]] std::vector<request_row> make_request_rows();
void check_request_after(request_row const& row);
[[nodiscard]] skeleton_solver_demo::solved_outcome
make_solved_arrival(skeleton_solver_demo::solve_generation generation, std::size_t snapshot_count);
void check_edit_is_the_public_solve(editing apply, skeleton_solver_demo::edit change);
void check_moved_corner_is_the_public_solve();
void check_dragged_corner_is_the_public_solve();
void check_set_weight_is_the_public_solve();
void check_arrivals_of_the_worked_example();
void check_arrival_without_a_request();
void check_which_origin_is_solving();
void check_update_requests_only_where_no_request_stands();
void check_step_is_kept_across_arrivals();

void add_solved_rows()
{
    add_test("skeleton.interactive_demo.solved.a_moved_corner_is_the_public_solve",
             check_moved_corner_is_the_public_solve);
    add_test("skeleton.interactive_demo.solved.a_set_weight_is_the_public_solve", check_set_weight_is_the_public_solve);
    add_test("skeleton.interactive_demo.solved.a_dragged_corner_is_the_public_solve",
             check_dragged_corner_is_the_public_solve);
    add_test("skeleton.interactive_demo.solving.arrivals_of_the_worked_example", check_arrivals_of_the_worked_example);
    add_test("skeleton.interactive_demo.solving.an_arrival_without_a_request_is_dropped",
             check_arrival_without_a_request);
    add_test("skeleton.interactive_demo.solving.the_record_is_never_awaited", check_which_origin_is_solving);
    add_test("skeleton.interactive_demo.solving.update_requests_only_where_no_request_stands",
             check_update_requests_only_where_no_request_stands);
    add_test("skeleton.interactive_demo.solving.step_is_kept_across_arrivals", check_step_is_kept_across_arrivals);
    for (request_row const& row : make_request_rows())
    {
        add_test("skeleton.interactive_demo.solving.request_" + row.name, [row] { check_request_after(row); });
    }
}

// The session's first outcome is of the input before the edit, so a row that showed it would fail on the bits.
void check_edit_is_the_public_solve(editing apply, skeleton_solver_demo::edit change)
{
    skeleton_solver_demo::solve_worker worker = skeleton_solver_demo::start_solve_worker();
    session shown = skeleton_solver_demo::make_session(make_square_input({1, 1, 1, 1}));
    await_current_outcome(shown, worker);
    apply(shown, change);
    EXPECT_TRUE(skeleton_solver_demo::is_solving(shown));
    await_current_outcome(shown, worker);

    skeleton_solver_demo::input_loop const& outline = skeleton_solver_demo::get_input(shown).loops.front();
    skeleton_solver::stepped_solve_outcome const direct = skeleton_solver::solve_skeleton_stepped(
        outline.vertices, {.weights = outline.weights,
                           .holes = {},
                           .perceptual_floor = std::nullopt,
                           .noise_floor = std::nullopt,
                           .winding = skeleton_solver::winding_policy::normalise});
    skeleton_solver_demo::shown_outcome const awaited = skeleton_solver_demo::get_shown_outcome(shown);
    if (!awaited)
    {
        FAIL() << "the session shows no outcome";
    }
    EXPECT_EQ(list_outcome_bits(awaited->get()), list_outcome_bits(direct));
    ASSERT_TRUE(std::holds_alternative<skeleton_solver::stepped_solve_result>(awaited->get()));
    EXPECT_EQ(find_unsoundness(std::get<skeleton_solver::stepped_solve_result>(awaited->get()).result, default_floor),
              std::vector<std::string>{});
}

void check_moved_corner_is_the_public_solve()
{
    check_edit_is_the_public_solve(skeleton_solver_demo::make_edit, make_move(2, {.x = 6, .y = 5}));
}

// Worker 13: the input as shown is requested, which during a drag is the preview.
void check_dragged_corner_is_the_public_solve()
{
    check_edit_is_the_public_solve(skeleton_solver_demo::preview_edit, make_move(2, {.x = 6, .y = 5}));
}

void check_set_weight_is_the_public_solve()
{
    check_edit_is_the_public_solve(
        skeleton_solver_demo::make_edit,
        skeleton_solver_demo::set_weight{
            .edge = {.loop = skeleton_solver::loop_index{0}, .edge = skeleton_solver::input_edge_index{0}},
            .weight = skeleton_solver_demo::edge_weight{2}});
}

skeleton_solver_demo::solved_outcome make_solved_arrival(skeleton_solver_demo::solve_generation generation,
                                                         std::size_t snapshot_count)
{
    return {.generation = generation, .outcome = make_solved_record_of(snapshot_count).outcome};
}

// Worker 16: of a session whose first request is 5 and newest 7, 4 is dropped, 5 is shown as earlier and 7 in full.
// The arrivals are told apart by their number of snapshots.
void check_arrivals_of_the_worked_example()
{
    session shown = skeleton_solver_demo::make_session(make_square_input({}));
    request_generation(shown, 5);
    skeleton_solver_demo::make_edit(shown, make_move(0, {.x = -1, .y = 0}));
    request_generation(shown, 6);
    skeleton_solver_demo::make_edit(shown, make_move(0, {.x = -2, .y = 0}));
    request_generation(shown, 7);

    skeleton_solver_demo::take_solved_outcome(
        shown, make_solved_arrival(skeleton_solver_demo::solve_generation{std::uint64_t{4}}, 4));
    EXPECT_FALSE(skeleton_solver_demo::get_shown_outcome(shown).has_value());
    skeleton_solver_demo::take_solved_outcome(
        shown, make_solved_arrival(skeleton_solver_demo::solve_generation{std::uint64_t{5}}, 5));
    EXPECT_EQ(find_result_snapshot_count(shown), std::optional<std::size_t>{5U});
    EXPECT_TRUE(skeleton_solver_demo::is_solving(shown));
    skeleton_solver_demo::take_solved_outcome(
        shown, make_solved_arrival(skeleton_solver_demo::solve_generation{std::uint64_t{7}}, 7));
    EXPECT_EQ(find_result_snapshot_count(shown), std::optional<std::size_t>{7U});
    EXPECT_FALSE(skeleton_solver_demo::is_solving(shown));
}

void check_arrival_without_a_request()
{
    session shown = skeleton_solver_demo::make_session(make_square_input({}));
    skeleton_solver_demo::take_solved_outcome(
        shown, make_solved_arrival(skeleton_solver_demo::solve_generation{std::uint64_t{9}}, 3));
    EXPECT_FALSE(skeleton_solver_demo::get_shown_outcome(shown).has_value());
    EXPECT_TRUE(skeleton_solver_demo::is_solving(shown));
}

void check_which_origin_is_solving()
{
    session shown = make_recorded_session(make_solved_record());
    EXPECT_FALSE(skeleton_solver_demo::is_solving(shown));
    skeleton_solver_demo::show_origin(shown, shown_origin::solved);
    EXPECT_TRUE(skeleton_solver_demo::is_solving(shown));
    EXPECT_TRUE(skeleton_solver_demo::is_solving(skeleton_solver_demo::make_session(make_square_input({}))));
}

void check_update_requests_only_where_no_request_stands()
{
    skeleton_solver_demo::solve_worker worker = skeleton_solver_demo::start_solve_worker();
    session shown = skeleton_solver_demo::make_session(make_square_input({}));
    skeleton_solver_demo::update_solve(shown, worker);
    if (!shown.requested)
    {
        FAIL() << "the first update requests no solve";
    }
    std::uint64_t const first_request = shown.requested->value.value;
    skeleton_solver_demo::update_solve(shown, worker);
    if (!shown.requested)
    {
        FAIL() << "a second update empties the request";
    }
    EXPECT_EQ(shown.requested->value.value, first_request);
    skeleton_solver_demo::make_edit(shown, make_move(0, {.x = -1, .y = 0}));
    EXPECT_FALSE(shown.requested.has_value());
    skeleton_solver_demo::update_solve(shown, worker);
    if (!shown.requested)
    {
        FAIL() << "the update after an edit requests no solve";
    }
    EXPECT_GT(shown.requested->value.value, first_request);
}

// Demo 33: the step is shown of each outcome that has it, and the result of one that has not.
void check_step_is_kept_across_arrivals()
{
    session shown = skeleton_solver_demo::make_session(make_square_input({}));
    request_generation(shown, 1);
    skeleton_solver_demo::take_solved_outcome(
        shown, make_solved_arrival(skeleton_solver_demo::solve_generation{std::uint64_t{1}}, 3));
    skeleton_solver_demo::show_step(shown, snapshot_index{2});
    skeleton_solver_demo::make_edit(shown, make_move(0, {.x = -1, .y = 0}));
    request_generation(shown, 2);
    skeleton_solver_demo::take_solved_outcome(
        shown, make_solved_arrival(skeleton_solver_demo::solve_generation{std::uint64_t{2}}, 2));
    EXPECT_EQ(get_shown_mark(shown), std::optional<int>{result_mark});
    skeleton_solver_demo::make_edit(shown, make_move(0, {.x = -2, .y = 0}));
    request_generation(shown, 3);
    skeleton_solver_demo::take_solved_outcome(
        shown, make_solved_arrival(skeleton_solver_demo::solve_generation{std::uint64_t{3}}, 4));
    EXPECT_EQ(get_shown_mark(shown), std::optional<int>{get_snapshot_mark(2)});
}

// Worker 12: each change of the input empties the request, and what leaves the input as it was keeps it.
std::vector<request_row> make_request_rows()
{
    session_action const nothing = [](session&) {};
    session_action const move = [](session& shown) {
        skeleton_solver_demo::make_edit(shown, make_move(0, {.x = -1, .y = 0}));
    };
    session_action const drag = [](session& shown) {
        skeleton_solver_demo::preview_edit(shown, make_move(0, {.x = -1, .y = 0}));
    };
    session_action const same_winding = [](session& shown) {
        skeleton_solver_demo::make_edit(
            shown, skeleton_solver_demo::set_winding{.value = skeleton_solver::winding_policy::normalise});
    };
    session_action const same_drag = [](session& shown) {
        skeleton_solver_demo::preview_edit(
            shown, skeleton_solver_demo::set_winding{.value = skeleton_solver::winding_policy::normalise});
    };
    session_action const moved_and_undone = [](session& shown) {
        skeleton_solver_demo::make_edit(shown, make_move(0, {.x = -1, .y = 0}));
        skeleton_solver_demo::undo_edit(shown);
    };
    session_action const no_such_vertex = [](session& shown) {
        skeleton_solver_demo::make_edit(shown, make_move(9, {.x = -1, .y = 0}));
    };
    session_action const undo = [](session& shown) { skeleton_solver_demo::undo_edit(shown); };
    session_action const redo = [](session& shown) { skeleton_solver_demo::redo_edit(shown); };
    session_action const commit = [](session& shown) { skeleton_solver_demo::commit_preview(shown); };
    session_action const cancel = [](session& shown) { skeleton_solver_demo::cancel_preview(shown); };
    return {
        {.name = "emptied_by_an_edit", .arrange = arranging{nothing}, .act = acting{move}, .is_emptied = true},
        {.name = "emptied_by_a_preview", .arrange = arranging{nothing}, .act = acting{drag}, .is_emptied = true},
        {.name = "emptied_by_a_cancel", .arrange = arranging{drag}, .act = acting{cancel}, .is_emptied = true},
        {.name = "emptied_by_an_undo", .arrange = arranging{move}, .act = acting{undo}, .is_emptied = true},
        {.name = "emptied_by_a_redo", .arrange = arranging{moved_and_undone}, .act = acting{redo}, .is_emptied = true},
        {.name = "kept_by_a_commit", .arrange = arranging{drag}, .act = acting{commit}, .is_emptied = false},
        {.name = "kept_by_an_edit_of_unchanged_text",
         .arrange = arranging{nothing},
         .act = acting{same_winding},
         .is_emptied = false},
        {.name = "kept_by_a_preview_of_unchanged_text",
         .arrange = arranging{nothing},
         .act = acting{same_drag},
         .is_emptied = false},
        {.name = "kept_by_a_refused_edit",
         .arrange = arranging{nothing},
         .act = acting{no_such_vertex},
         .is_emptied = false},
        {.name = "kept_by_an_undo_of_nothing", .arrange = arranging{nothing}, .act = acting{undo}, .is_emptied = false},
        {.name = "kept_by_a_redo_of_nothing", .arrange = arranging{nothing}, .act = acting{redo}, .is_emptied = false},
    };
}

void check_request_after(request_row const& row)
{
    session shown = skeleton_solver_demo::make_session(make_square_input({}));
    row.arrange.value(shown);
    request_generation(shown, 1);
    row.act.value(shown);
    EXPECT_EQ(!shown.requested.has_value(), row.is_emptied);
}
}
