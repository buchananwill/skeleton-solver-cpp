#include "corpus_read.h"
#include "expect_read.h"
#include "interactive_demo_rows.h"
#include "replay_source.h"
#include "solve_input_bits.h"
#include "source_failure_message.h"
#include "test_registry.h"

#include <gtest/gtest.h>

#include <optional>
#include <skeleton_solver_demo/input_file.h>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/index_entry.h>
#include <string>

namespace skeleton_solver_tests::detail
{
void check_input_file(skeleton_solver_oracle::index_entry const& entry);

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
    std::optional<skeleton_solver_demo::parsed_case> const read = expect_read(skeleton_solver_demo::parse_case(*text));
    if (!record)
    {
        return;
    }
    ASSERT_TRUE(read.has_value());
    EXPECT_EQ(read->ending, skeleton_solver_demo::case_ending::recorded_outcome);
    EXPECT_TRUE(have_same_input(read->input, skeleton_solver_demo::make_solve_input(record->input)));
    std::optional<skeleton_solver_demo::parsed_case> const again =
        expect_read(skeleton_solver_demo::parse_case(skeleton_solver_demo::format_solve_input(read->input)));
    ASSERT_TRUE(again.has_value());
    EXPECT_EQ(again->ending, skeleton_solver_demo::case_ending::input_only);
    EXPECT_TRUE(have_same_input(again->input, read->input));
}
}
