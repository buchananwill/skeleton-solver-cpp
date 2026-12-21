#include "corpus_path.h"
#include "interactive_demo_rows.h"
#include "solve_input_bits.h"
#include "source_failure_message.h"
#include "test_registry.h"
#include "unread_case_checks.h"

#include <skeleton_solver/winding_policy.h>

#include <gtest/gtest.h>

#include <optional>
#include <skeleton_solver_demo/input_file.h>
#include <skeleton_solver_demo/solve_input.h>
#include <string>

namespace skeleton_solver_tests::detail
{
void check_committed_case_file();

void add_case_file_rows()
{
    add_test("skeleton.interactive_demo.input_fault.unreadable_file",
             [] { check_unread_path(skeleton_solver_demo::read_case_file); });
    add_test("skeleton.interactive_demo.input_fault.malformed_file",
             [] { check_other_format(skeleton_solver_demo::read_case_file); });
    add_test("skeleton.interactive_demo.input_accepted.committed_case_file", check_committed_case_file);
}

// The triangle of the corpus, read from its file and ending in its recorded outcome.
void check_committed_case_file()
{
    std::optional<skeleton_solver_demo::parsed_case> const parsed =
        expect_read(skeleton_solver_demo::read_case_file(make_corpus_path("cases/single/triangle.case")));
    ASSERT_TRUE(parsed.has_value());
    EXPECT_EQ(parsed->ending, skeleton_solver_demo::case_ending::recorded_outcome);
    skeleton_solver_demo::solve_input const expected{
        .loops = {{.vertices = {{.x = 0, .y = 0}, {.x = 2, .y = 4}, {.x = 4, .y = 0}}, .weights = {}}},
        .perceptual_floor = std::nullopt,
        .noise_floor = std::nullopt,
        .winding = skeleton_solver::winding_policy::normalise};
    EXPECT_TRUE(have_same_input(parsed->input, expected));
}
}
