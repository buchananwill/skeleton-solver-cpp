#include "corpus_path.h"
#include "interactive_demo_rows.h"
#include "solve_input_bits.h"
#include "source_failure_message.h"
#include "test_registry.h"

#include <skeleton_solver/winding_policy.h>

#include <gtest/gtest.h>

#include <optional>
#include <skeleton_solver_demo/input_file.h>
#include <skeleton_solver_demo/solve_input.h>
#include <skeleton_solver_demo/source_failure.h>
#include <string>
#include <variant>

namespace skeleton_solver_tests::detail
{
void check_unreadable_case_file();
void check_malformed_case_file();
void check_committed_case_file();

void add_case_file_rows()
{
    add_test("skeleton.interactive_demo.input_fault.unreadable_file", check_unreadable_case_file);
    add_test("skeleton.interactive_demo.input_fault.malformed_file", check_malformed_case_file);
    add_test("skeleton.interactive_demo.input_accepted.committed_case_file", check_committed_case_file);
}

void check_unreadable_case_file()
{
    std::variant<skeleton_solver_demo::parsed_case, skeleton_solver_demo::source_failure> const read =
        skeleton_solver_demo::read_case_file("no_such_case.case");
    EXPECT_EQ(get_failure_message(read), "no_such_case.case:0: unreadable_file");
}

// The index is a file that is read and is no case.
void check_malformed_case_file()
{
    std::string const path = make_corpus_path("index.txt");
    std::variant<skeleton_solver_demo::parsed_case, skeleton_solver_demo::source_failure> const read =
        skeleton_solver_demo::read_case_file(path);
    EXPECT_EQ(get_failure_message(read), path + ":1: wrong_format");
}

// The triangle of the corpus, read from its file and ending in its recorded outcome.
void check_committed_case_file()
{
    std::variant<skeleton_solver_demo::parsed_case, skeleton_solver_demo::source_failure> const read =
        skeleton_solver_demo::read_case_file(make_corpus_path("cases/single/triangle.case"));
    ASSERT_TRUE(std::holds_alternative<skeleton_solver_demo::parsed_case>(read))
        << std::get<skeleton_solver_demo::source_failure>(read).message;
    auto const& parsed = std::get<skeleton_solver_demo::parsed_case>(read);
    EXPECT_EQ(parsed.ending, skeleton_solver_demo::case_ending::recorded_outcome);
    skeleton_solver_demo::solve_input const expected{
        .loops = {{.vertices = {{.x = 0, .y = 0}, {.x = 2, .y = 4}, {.x = 4, .y = 0}}, .weights = {}}},
        .perceptual_floor = std::nullopt,
        .noise_floor = std::nullopt,
        .winding = skeleton_solver::winding_policy::normalise};
    EXPECT_TRUE(have_same_input(parsed.input, expected));
}
}
