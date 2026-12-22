#include "corpus_path.h"
#include "expect_read.h"
#include "replay_source.h"
#include "scratch_directory.h"
#include "source.h"
#include "suites.h"
#include "test_registry.h"
#include "unread_case_checks.h"

#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/input_file.h>
#include <skeleton_solver_demo/scene.h>
#include <skeleton_solver_demo/solve_input.h>
#include <skeleton_solver_demo/source_failure.h>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/outcome_comparison.h>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
void check_solved_recorded_case();
void check_solved_input_alone();
void check_solved_holed_loops();
// Holds the scene read at `path` to what upstream recorded for the triangle.
void check_solved_triangle(std::string const& path, skeleton_solver_oracle::case_record const& record);
[[nodiscard]] std::optional<skeleton_solver_oracle::case_record> read_triangle_record();
}

namespace skeleton_solver_tests
{
void add_headless_demo_source_tests()
{
    add_test("skeleton.headless_demo.source.unread_file",
             [] { detail::check_unread_path(skeleton_solver_demo::read_replay_scene); });
    add_test("skeleton.headless_demo.source.malformed_file",
             [] { detail::check_other_format(skeleton_solver_demo::read_replay_scene); });
    add_test("skeleton.headless_demo.source.solved_unread_file",
             [] { detail::check_unread_path(skeleton_solver_demo::read_scene); });
    add_test("skeleton.headless_demo.source.solved_malformed_file",
             [] { detail::check_other_format(skeleton_solver_demo::read_scene); });
    add_test("skeleton.headless_demo.source.solved_recorded_case", detail::check_solved_recorded_case);
    add_test("skeleton.headless_demo.source.solved_input_alone", detail::check_solved_input_alone);
    add_test("skeleton.headless_demo.source.solved_holed_loops", detail::check_solved_holed_loops);
}
}

namespace skeleton_solver_tests::detail
{
void check_solved_recorded_case()
{
    std::optional<skeleton_solver_oracle::case_record> const record = read_triangle_record();
    if (!record)
    {
        return;
    }
    check_solved_triangle(make_corpus_path("cases/single/triangle.case"), *record);
}

// A file that records no outcome can only be drawn by solving it.
void check_solved_input_alone()
{
    std::optional<skeleton_solver_oracle::case_record> const record = read_triangle_record();
    scratch_directory const scratch{"solved_input_alone"};
    bool const is_unready = !record || scratch.path.empty();
    if (is_unready)
    {
        return;
    }
    std::string const path = (scratch.path / "triangle.case").string();
    std::optional<skeleton_solver_demo::source_failure> const failure =
        skeleton_solver_demo::write_solve_input(path, skeleton_solver_demo::make_solve_input(record->input));
    ASSERT_FALSE(failure.has_value());
    check_solved_triangle(path, *record);
}

// The outcome of a holed input is node 8's to fix, so the row holds the loops alone.
void check_solved_holed_loops()
{
    std::optional<skeleton_solver_demo::scene> const drawn = expect_read(skeleton_solver_demo::read_scene(
        make_corpus_path("cases/holed/holed_a_prime_the_chamfered_concentric_square.case")));
    if (!drawn)
    {
        return;
    }
    ASSERT_EQ(drawn->loops.size(), 2U);
    EXPECT_EQ(drawn->loops[0].size(), 5U);
    EXPECT_EQ(drawn->loops[1].size(), 4U);
    EXPECT_EQ(drawn->loops[1][2].x, 6.0);
    EXPECT_EQ(drawn->loops[1][2].y, 6.0);
}

void check_solved_triangle(std::string const& path, skeleton_solver_oracle::case_record const& record)
{
    std::optional<skeleton_solver_demo::scene> const drawn = expect_read(skeleton_solver_demo::read_scene(path));
    if (!drawn)
    {
        return;
    }
    ASSERT_EQ(record.input.loops.size(), 1U);
    ASSERT_EQ(drawn->loops.size(), 1U);
    std::vector<skeleton_solver::vector2> const& recorded = record.input.loops[0].vertices;
    ASSERT_EQ(drawn->loops[0].size(), recorded.size());
    for (std::size_t at = 0; at < recorded.size(); ++at)
    {
        EXPECT_EQ(drawn->loops[0][at].x, recorded[at].x) << at;
        EXPECT_EQ(drawn->loops[0][at].y, recorded[at].y) << at;
    }
    EXPECT_EQ(skeleton_solver_oracle::find_outcome_differences(drawn->outcome, record), std::vector<std::string>{});
}

std::optional<skeleton_solver_oracle::case_record> read_triangle_record()
{
    return expect_read(skeleton_solver_demo::read_replay_case(make_corpus_path("cases/single/triangle.case")));
}
}
