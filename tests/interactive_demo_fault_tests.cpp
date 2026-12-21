#include "demo_case_fixtures.h"
#include "interactive_demo_rows.h"
#include "number_rows.h"
#include "planted_text.h"
#include "source_failure_message.h"
#include "test_registry.h"

#include <skeleton_solver/strong_value.h>

#include <gtest/gtest.h>

#include <optional>
#include <skeleton_solver_demo/input_file.h>
#include <skeleton_solver_demo/source_failure.h>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/read_fault.h>
#include <skeleton_solver_oracle/read_result.h>
#include <string>
#include <string_view>
#include <vector>

namespace skeleton_solver_tests::detail
{
using planted_lines = skeleton_solver::strong_value<struct planted_lines_tag, std::string>;

using reader_message = skeleton_solver::strong_value<struct reader_message_tag, std::string>;

// The base text with `from` replaced by `to`, and the failure that the demo's parser gives for it.
struct fault_row
{
    std::string name;
    replaced_lines from;
    planted_lines to;
    failure_message message;
    std::optional<reader_message> oracle_message{}; // where the oracle reader says otherwise
};

[[nodiscard]] std::vector<fault_row> make_fault_rows();
[[nodiscard]] std::vector<fault_row> make_number_fault_rows();
[[nodiscard]] std::vector<fault_row> make_outcome_without_end_rows();
[[nodiscard]] std::string get_reader_message(std::string const& text);
void add_fault_rows(std::vector<fault_row> const& rows);
void check_fault(fault_row const& row);

// The base text whole, and what follows its first line, its second and its `end`.
inline constexpr std::string_view whole_base =
    "skeleton_case 1\nloops 1\nloop 0 3\nvertex 0 0 0 0\nvertex 0 1 4 0\nvertex 0 2 0 3\nweights 0 -\n"
    "option perceptual_floor -\noption noise_floor -\noption winding -\nend";
inline constexpr std::string_view base_after_format = whole_base.substr(whole_base.find("loops"));
inline constexpr std::string_view base_after_loops = whole_base.substr(whole_base.find("loop 0"));

void add_input_fault_rows()
{
    add_fault_rows(make_fault_rows());
    add_fault_rows(make_number_fault_rows());
    add_fault_rows(make_outcome_without_end_rows());
}

void add_fault_rows(std::vector<fault_row> const& rows)
{
    for (auto const& row : rows)
    {
        add_test("skeleton.interactive_demo.input_fault." + row.name, [row] { check_fault(row); });
    }
}

std::vector<fault_row> make_fault_rows()
{
    return {
        {.name = "empty_text",
         .from = replaced_lines{whole_base},
         .to = planted_lines{""},
         .message = failure_message{"1: wrong_format"}},
        {.name = "wrong_version",
         .from = replaced_lines{"skeleton_case 1"},
         .to = planted_lines{"skeleton_case 2"},
         .message = failure_message{"1: wrong_format"}},
        {.name = "missing_end",
         .from = replaced_lines{"end"},
         .to = planted_lines{""},
         .message = failure_message{"0: missing_end"}},
        {.name = "truncated_inside_the_input",
         .from = replaced_lines{base_after_loops},
         .to = planted_lines{""},
         .message = failure_message{"0: missing_end"}},
        {.name = "text_after_end",
         .from = replaced_lines{"end"},
         .to = planted_lines{"end\nx"},
         .message = failure_message{"12: text_after_end"}},
        {.name = "blank_line_after_end",
         .from = replaced_lines{"end"},
         .to = planted_lines{"end\n"},
         .message = failure_message{"12: text_after_end"}},
        {.name = "end_with_a_value",
         .from = replaced_lines{"end"},
         .to = planted_lines{"end 1"},
         .message = failure_message{"11: wrong_value_count"}},
        {.name = "missing_end_after_a_record_fault",
         .from = replaced_lines{"option winding -\nend"},
         .to = planted_lines{"option winding clockwise"},
         .message = failure_message{"0: missing_end"}},
        {.name = "text_after_end_after_a_record_fault",
         .from = replaced_lines{"option winding -\nend"},
         .to = planted_lines{"option winding clockwise\nend\nx"},
         .message = failure_message{"12: text_after_end"}},
        {.name = "end_with_a_value_after_a_record_fault",
         .from = replaced_lines{"option winding -\nend"},
         .to = planted_lines{"option winding clockwise\nend 1"},
         .message = failure_message{"11: wrong_value_count"}},
        {.name = "no_loops",
         .from = replaced_lines{"loops 1"},
         .to = planted_lines{"loops 0"},
         .message = failure_message{"2: inconsistent_count"}},
        {.name = "loops_beyond_the_records",
         .from = replaced_lines{"loops 1"},
         .to = planted_lines{"loops 2"},
         .message = failure_message{"8: inconsistent_count"}},
        {.name = "loops_count_of_a_giant",
         .from = replaced_lines{"loops 1"},
         .to = planted_lines{"loops 2147483647"},
         .message = failure_message{"8: inconsistent_count"}},
        {.name = "loops_count_beyond_an_int",
         .from = replaced_lines{"loops 1"},
         .to = planted_lines{"loops 2147483648"},
         .message = failure_message{"2: invalid_value"}},
        {.name = "vertices_beyond_the_records",
         .from = replaced_lines{"loop 0 3"},
         .to = planted_lines{"loop 0 4"},
         .message = failure_message{"7: inconsistent_count"}},
        {.name = "vertices_fewer_than_the_records",
         .from = replaced_lines{"loop 0 3"},
         .to = planted_lines{"loop 0 2"},
         .message = failure_message{"6: unexpected_record"}},
        {.name = "negative_vertex_count",
         .from = replaced_lines{"loop 0 3"},
         .to = planted_lines{"loop 0 -3"},
         .message = failure_message{"3: invalid_value"}},
        {.name = "loop_place_wrong",
         .from = replaced_lines{"loop 0 3"},
         .to = planted_lines{"loop 1 3"},
         .message = failure_message{"3: unexpected_record"}},
        {.name = "vertex_index_wrong",
         .from = replaced_lines{"vertex 0 1 4 0"},
         .to = planted_lines{"vertex 0 2 4 0"},
         .message = failure_message{"5: unexpected_record"}},
        {.name = "vertex_loop_wrong",
         .from = replaced_lines{"vertex 0 1 4 0"},
         .to = planted_lines{"vertex 1 1 4 0"},
         .message = failure_message{"5: unexpected_record"}},
        {.name = "vertex_without_y",
         .from = replaced_lines{"vertex 0 1 4 0"},
         .to = planted_lines{"vertex 0 1 4"},
         .message = failure_message{"5: wrong_value_count"}},
        {.name = "vertex_with_a_third_number",
         .from = replaced_lines{"vertex 0 1 4 0"},
         .to = planted_lines{"vertex 0 1 4 0 7"},
         .message = failure_message{"5: wrong_value_count"}},
        {.name = "vertex_with_an_empty_token",
         .from = replaced_lines{"vertex 0 1 4 0"},
         .to = planted_lines{"vertex 0 1  4 0"},
         .message = failure_message{"5: invalid_value"}},
        {.name = "weights_place_wrong",
         .from = replaced_lines{"weights 0 -"},
         .to = planted_lines{"weights 1 -"},
         .message = failure_message{"7: unexpected_record"}},
        {.name = "weights_missing_values",
         .from = replaced_lines{"weights 0 -"},
         .to = planted_lines{"weights 0 3 1 1"},
         .message = failure_message{"7: wrong_value_count"}},
        {.name = "weights_count_of_a_giant",
         .from = replaced_lines{"weights 0 -"},
         .to = planted_lines{"weights 0 2147483647 1"},
         .message = failure_message{"7: wrong_value_count"}},
        {.name = "weights_value_unreadable",
         .from = replaced_lines{"weights 0 -"},
         .to = planted_lines{"weights 0 1 x"},
         .message = failure_message{"7: invalid_value"}},
        {.name = "weights_record_absent",
         .from = replaced_lines{"weights 0 -"},
         .to = planted_lines{""},
         .message = failure_message{"7: unexpected_record"}},
        {.name = "options_swapped",
         .from = replaced_lines{"option perceptual_floor -\noption noise_floor -"},
         .to = planted_lines{"option noise_floor -\noption perceptual_floor -"},
         .message = failure_message{"8: unexpected_record"}},
        {.name = "floor_unreadable",
         .from = replaced_lines{"option perceptual_floor -"},
         .to = planted_lines{"option perceptual_floor x"},
         .message = failure_message{"8: invalid_value"}},
        {.name = "option_absent",
         .from = replaced_lines{"option winding -"},
         .to = planted_lines{""},
         .message = failure_message{"10: unexpected_record"}},
        {.name = "winding_unknown",
         .from = replaced_lines{"option winding -"},
         .to = planted_lines{"option winding clockwise"},
         .message = failure_message{"10: invalid_value"}},
        {.name = "record_after_the_options",
         .from = replaced_lines{"end"},
         .to = planted_lines{"weights 0 -\nend"},
         .message = failure_message{"11: unexpected_record"}},
    };
}

// The first vertex's x is each spelling a case file would never write.
std::vector<fault_row> make_number_fault_rows()
{
    std::vector<fault_row> rows;
    for (refused_number const& number : make_refused_numbers())
    {
        std::string const planted = "vertex 0 1 " + number.spelling.value + " 0";
        rows.push_back({.name = "number_" + number.name,
                        .from = replaced_lines{"vertex 0 1 4 0"},
                        .to = planted_lines{planted},
                        .message = failure_message{"5: invalid_value"}});
    }
    return rows;
}

// A text that stops at `outcome` and so has no `end`: the parser takes the outcome's place for the end of the
// input, and the reader reads on to a missing `end`.
std::vector<fault_row> make_outcome_without_end_rows()
{
    return {
        {.name = "outcome_before_the_loops",
         .from = replaced_lines{base_after_format},
         .to = planted_lines{"outcome solved"},
         .message = failure_message{"2: unexpected_record"},
         .oracle_message = reader_message{"0: missing_end"}},
        {.name = "outcome_after_a_record_fault",
         .from = replaced_lines{"option winding -\nend"},
         .to = planted_lines{"option winding clockwise\noutcome solved"},
         .message = failure_message{"10: invalid_value"},
         .oracle_message = reader_message{"0: missing_end"}},
    };
}

// What the oracle reader says of the text, in the form of the demo's messages.
std::string get_reader_message(std::string const& text)
{
    std::optional<skeleton_solver_oracle::read_failure> const failure =
        get_failure(skeleton_solver_oracle::read_case(text));
    if (!failure)
    {
        return "read without a fault";
    }
    return std::to_string(failure->line) + ": " + std::string{skeleton_solver_oracle::spell(failure->fault)};
}

void check_fault(fault_row const& row)
{
    std::optional<case_text> const text = plant_in_base(row.from, replacing_text{row.to.value});
    ASSERT_TRUE(is_planted(text));
    EXPECT_EQ(get_failure_message(skeleton_solver_demo::parse_case(text->value)), row.message.value);
    std::string const expected_of_the_reader = row.oracle_message ? row.oracle_message->value : row.message.value;
    EXPECT_EQ(get_reader_message(text->value), expected_of_the_reader)
        << "the oracle reader does not say what the row expects";
}
}
