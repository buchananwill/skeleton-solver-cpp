#include "corpus_path.h"
#include "interactive_demo_rows.h"
#include "replay_source.h"
#include "solve_input_bits.h"
#include "test_registry.h"

#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/vector2.h>
#include <skeleton_solver/winding_policy.h>

#include <gtest/gtest.h>

#include <optional>
#include <skeleton_solver_demo/scene.h>
#include <skeleton_solver_demo/solve_input.h>
#include <skeleton_solver_demo/source_failure.h>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/index_entry.h>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
[[nodiscard]] std::string make_oracle_directory();
void check_committed_list();
void check_missing_list();
void check_malformed_list();
void check_solved_record();
void check_refused_record();
void check_unread_record();
void check_holed_scene();
void check_made_solve_input();
void check_made_solve_input_of_defaults();
void check_starting_input();

void add_replay_rows()
{
    add_test("skeleton.interactive_demo.replay.committed_list", check_committed_list);
    add_test("skeleton.interactive_demo.replay.missing_list", check_missing_list);
    add_test("skeleton.interactive_demo.replay.malformed_list", check_malformed_list);
    add_test("skeleton.interactive_demo.replay.solved_record", check_solved_record);
    add_test("skeleton.interactive_demo.replay.refused_record", check_refused_record);
    add_test("skeleton.interactive_demo.replay.unread_record", check_unread_record);
    add_test("skeleton.interactive_demo.replay.holed_scene", check_holed_scene);
    add_test("skeleton.interactive_demo.replay.made_solve_input", check_made_solve_input);
    add_test("skeleton.interactive_demo.replay.made_solve_input_of_defaults", check_made_solve_input_of_defaults);
    add_test("skeleton.interactive_demo.starting_input.the_l", check_starting_input);
}

std::string make_oracle_directory()
{
    return SKELETON_SOLVER_ORACLE_DIRECTORY;
}

void check_committed_list()
{
    auto const read = skeleton_solver_demo::read_replay_list(make_oracle_directory());
    ASSERT_TRUE(std::holds_alternative<std::vector<skeleton_solver_oracle::index_entry>>(read));
    auto const& entries = std::get<std::vector<skeleton_solver_oracle::index_entry>>(read);
    ASSERT_EQ(entries.size(), 1071U);
    EXPECT_EQ(entries.front().suite.value, "single");
    EXPECT_EQ(entries.front().name.value, "triangle");
}

void check_missing_list()
{
    auto const read = skeleton_solver_demo::read_replay_list("no_such_directory");
    ASSERT_TRUE(std::holds_alternative<skeleton_solver_demo::source_failure>(read));
    EXPECT_EQ(std::get<skeleton_solver_demo::source_failure>(read).message,
              "no_such_directory/index.txt:0: unreadable_file");
}

// The boundary data's index is a file of another format.
void check_malformed_list()
{
    std::string const directory = make_oracle_directory() + "/boundary";
    auto const read = skeleton_solver_demo::read_replay_list(directory);
    ASSERT_TRUE(std::holds_alternative<skeleton_solver_demo::source_failure>(read));
    EXPECT_EQ(std::get<skeleton_solver_demo::source_failure>(read).message, directory + "/index.txt:1: wrong_format");
}

void check_solved_record()
{
    auto const read = skeleton_solver_demo::read_replay_case(make_corpus_path("cases/single/triangle.case"));
    ASSERT_TRUE(std::holds_alternative<skeleton_solver_oracle::case_record>(read));
    auto const& record = std::get<skeleton_solver_oracle::case_record>(read);
    ASSERT_EQ(record.input.loops.size(), 1U);
    EXPECT_EQ(record.input.loops[0].vertices.size(), 3U);
    EXPECT_FALSE(record.input.loops[0].weights.has_value());
    ASSERT_TRUE(std::holds_alternative<skeleton_solver::stepped_solve_result>(record.outcome));
    auto const& solved = std::get<skeleton_solver::stepped_solve_result>(record.outcome);
    EXPECT_EQ(solved.snapshots.size(), 2U);
    EXPECT_TRUE(solved.result.complete);
}

void check_refused_record()
{
    auto const read = skeleton_solver_demo::read_replay_case(
        make_corpus_path("cases/weighted/weighted_dormer_square_collinear_weight_changes.case"));
    ASSERT_TRUE(std::holds_alternative<skeleton_solver_oracle::case_record>(read));
    auto const& record = std::get<skeleton_solver_oracle::case_record>(read);
    ASSERT_TRUE(record.input.loops[0].weights.has_value());
    EXPECT_EQ(record.input.loops[0].weights->size(), 8U);
    ASSERT_TRUE(std::holds_alternative<skeleton_solver::input_refusal>(record.outcome));
    EXPECT_EQ(std::get<skeleton_solver::input_refusal>(record.outcome).kind,
              skeleton_solver::refusal_kind::weight_change_without_corner);
}

void check_unread_record()
{
    auto const unreadable = skeleton_solver_demo::read_replay_case("no_such_case.case");
    ASSERT_TRUE(std::holds_alternative<skeleton_solver_demo::source_failure>(unreadable));
    EXPECT_EQ(std::get<skeleton_solver_demo::source_failure>(unreadable).message,
              "no_such_case.case:0: unreadable_file");
    std::string const path = make_corpus_path("index.txt");
    auto const malformed = skeleton_solver_demo::read_replay_case(path);
    ASSERT_TRUE(std::holds_alternative<skeleton_solver_demo::source_failure>(malformed));
    EXPECT_EQ(std::get<skeleton_solver_demo::source_failure>(malformed).message, path + ":1: wrong_format");
}

// The scene's loops are the record's, hole included, and its outcome is the record's.
void check_holed_scene()
{
    auto const read = skeleton_solver_demo::read_replay_scene(
        make_corpus_path("cases/holed/holed_a_prime_the_chamfered_concentric_square.case"));
    ASSERT_TRUE(std::holds_alternative<skeleton_solver_demo::scene>(read));
    auto const& drawn = std::get<skeleton_solver_demo::scene>(read);
    ASSERT_EQ(drawn.loops.size(), 2U);
    EXPECT_EQ(drawn.loops[0].size(), 5U);
    EXPECT_EQ(drawn.loops[1].size(), 4U);
    EXPECT_EQ(drawn.loops[1][2].x, 6.0);
    EXPECT_EQ(drawn.loops[1][2].y, 6.0);
    EXPECT_TRUE(std::holds_alternative<skeleton_solver::stepped_solve_result>(drawn.outcome));
}

void check_made_solve_input()
{
    skeleton_solver_oracle::case_input const recorded{
        .loops = {{.vertices = {{.x = 0, .y = 0}, {.x = 1, .y = 0}, {.x = 0, .y = 1}}, .weights = std::nullopt},
                  {.vertices = {{.x = 0.2, .y = 0.2}, {.x = 0.3, .y = 0.2}, {.x = 0.2, .y = 0.3}},
                   .weights = std::vector<double>{2, 3, 4}}},
        .perceptual_floor = skeleton_solver::perceptual_floor_length{0.25},
        .noise_floor = skeleton_solver::noise_floor_length{0.125},
        .winding = skeleton_solver::winding_policy::as_given};
    skeleton_solver_demo::solve_input const expected{
        .loops = {{.vertices = {{.x = 0, .y = 0}, {.x = 1, .y = 0}, {.x = 0, .y = 1}}, .weights = {}},
                  {.vertices = {{.x = 0.2, .y = 0.2}, {.x = 0.3, .y = 0.2}, {.x = 0.2, .y = 0.3}},
                   .weights = {2, 3, 4}}},
        .perceptual_floor = skeleton_solver::perceptual_floor_length{0.25},
        .noise_floor = skeleton_solver::noise_floor_length{0.125},
        .winding = skeleton_solver::winding_policy::as_given};
    EXPECT_TRUE(have_same_input(skeleton_solver_demo::make_solve_input(recorded), expected));
}

void check_made_solve_input_of_defaults()
{
    skeleton_solver_oracle::case_input const recorded{
        .loops = {{.vertices = {{.x = 0, .y = 0}, {.x = 1, .y = 0}, {.x = 0, .y = 1}}, .weights = std::nullopt}},
        .perceptual_floor = std::nullopt,
        .noise_floor = std::nullopt,
        .winding = skeleton_solver::winding_policy::normalise};
    skeleton_solver_demo::solve_input const expected{
        .loops = {{.vertices = {{.x = 0, .y = 0}, {.x = 1, .y = 0}, {.x = 0, .y = 1}}, .weights = {}}},
        .perceptual_floor = std::nullopt,
        .noise_floor = std::nullopt,
        .winding = skeleton_solver::winding_policy::normalise};
    EXPECT_TRUE(have_same_input(skeleton_solver_demo::make_solve_input(recorded), expected));
}

// SSC.D201's L, in screen-pixel units, clockwise with y up.
void check_starting_input()
{
    skeleton_solver_demo::solve_input const expected{.loops = {{.vertices = {{.x = 0, .y = 0},
                                                                             {.x = 0, .y = 800},
                                                                             {.x = 400, .y = 800},
                                                                             {.x = 400, .y = 400},
                                                                             {.x = 800, .y = 400},
                                                                             {.x = 800, .y = 0}},
                                                                .weights = {}}},
                                                     .perceptual_floor = std::nullopt,
                                                     .noise_floor = std::nullopt,
                                                     .winding = skeleton_solver::winding_policy::normalise};
    EXPECT_TRUE(have_same_input(skeleton_solver_demo::make_starting_input(), expected));
}
}
