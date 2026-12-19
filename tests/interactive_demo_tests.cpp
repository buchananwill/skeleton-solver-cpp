#include "corpus_read.h"
#include "expect_read.h"
#include "interactive_demo_rows.h"
#include "replay_source.h"
#include "solve_input_bits.h"
#include "suites.h"
#include "test_registry.h"

#include <gtest/gtest.h>

#include <optional>
#include <skeleton_solver_demo/input_file.h>
#include <skeleton_solver_demo/source_failure.h>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/index_entry.h>
#include <string>
#include <variant>

namespace skeleton_solver_tests
{
namespace detail
{
void check_input_file(skeleton_solver_oracle::index_entry const& entry);
}

void add_interactive_demo_tests()
{
    detail::add_input_file_rows();
    detail::add_input_fault_rows();
    detail::add_input_accepted_rows();
    detail::add_case_file_rows();
    detail::add_input_saving_rows();
    detail::add_number_field_rows();
    detail::add_replay_rows();
}

namespace detail
{
void add_input_file_rows()
{
    for (auto const& entry : read_committed_index())
    {
        add_test("skeleton.interactive_demo.input_file." + skeleton_solver_oracle::make_case_id(entry),
                 [entry] { check_input_file(entry); });
    }
}

// The demo's parser and the development reader are two readers of one file, so they must give one input.
void check_input_file(skeleton_solver_oracle::index_entry const& entry)
{
    std::optional<std::string> const text = read_oracle_file(skeleton_solver_oracle::make_case_path(entry));
    if (!text)
    {
        return;
    }
    std::optional<skeleton_solver_oracle::case_record> const record =
        expect_read(skeleton_solver_oracle::read_case(*text));
    std::variant<skeleton_solver_demo::parsed_case, skeleton_solver_demo::source_failure> const parsed =
        skeleton_solver_demo::parse_case(*text);
    if (!record)
    {
        return;
    }
    ASSERT_TRUE(std::holds_alternative<skeleton_solver_demo::parsed_case>(parsed))
        << std::get<skeleton_solver_demo::source_failure>(parsed).message;
    auto const& read = std::get<skeleton_solver_demo::parsed_case>(parsed);
    EXPECT_EQ(read.ending, skeleton_solver_demo::case_ending::recorded_outcome);
    EXPECT_TRUE(have_same_input(read.input, skeleton_solver_demo::make_solve_input(record->input)));
    std::variant<skeleton_solver_demo::parsed_case, skeleton_solver_demo::source_failure> const reparsed =
        skeleton_solver_demo::parse_case(skeleton_solver_demo::format_solve_input(read.input));
    ASSERT_TRUE(std::holds_alternative<skeleton_solver_demo::parsed_case>(reparsed));
    auto const& again = std::get<skeleton_solver_demo::parsed_case>(reparsed);
    EXPECT_EQ(again.ending, skeleton_solver_demo::case_ending::input_only);
    EXPECT_TRUE(have_same_input(again.input, read.input));
}
}
}
