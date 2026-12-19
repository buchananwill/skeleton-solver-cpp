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
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using reader_message = skeleton_solver::strong_value<struct reader_message_tag, std::string>;

// A text with the failure that the demo's parser gives, which the oracle reader gives too.
struct fault_row
{
    std::string name;
    std::optional<case_text> text; // nothing where the plant found no line to replace
    failure_message message;
};

// A text that stops at `outcome` and so has no `end`: the parser takes the outcome's place for the end of the input,
// and the reader reads on to a missing `end`.
struct outcome_without_end_row
{
    std::string name;
    std::optional<case_text> text;
    failure_message demo_message;
    reader_message oracle_message;
};

[[nodiscard]] std::vector<fault_row> make_fault_rows();
[[nodiscard]] std::vector<fault_row> make_number_fault_rows();
[[nodiscard]] std::vector<outcome_without_end_row> make_outcome_without_end_rows();
[[nodiscard]] std::string get_reader_message(std::string const& text);
void check_fault(fault_row const& row);
void check_outcome_without_end(outcome_without_end_row const& row);

void add_input_fault_rows()
{
    for (auto const& row : make_fault_rows())
    {
        add_test("skeleton.interactive_demo.input_fault." + row.name, [row] { check_fault(row); });
    }
    for (auto const& row : make_number_fault_rows())
    {
        add_test("skeleton.interactive_demo.input_fault." + row.name, [row] { check_fault(row); });
    }
    for (auto const& row : make_outcome_without_end_rows())
    {
        add_test("skeleton.interactive_demo.input_fault." + row.name, [row] { check_outcome_without_end(row); });
    }
}

std::vector<fault_row> make_fault_rows()
{
    return {
        {.name = "empty_text", .text = case_text{""}, .message = failure_message{"1: wrong_format"}},
        {.name = "wrong_version",
         .text = plant_in_base(replaced_lines{"skeleton_case 1"}, replacing_text{"skeleton_case 2"}),
         .message = failure_message{"1: wrong_format"}},
        {.name = "missing_end",
         .text = plant_in_base(replaced_lines{"end"}, replacing_text{""}),
         .message = failure_message{"0: missing_end"}},
        {.name = "truncated_inside_the_input",
         .text = case_text{"skeleton_case 1\nloops 1\n"},
         .message = failure_message{"0: missing_end"}},
        {.name = "text_after_end",
         .text = plant_in_base(replaced_lines{"end"}, replacing_text{"end\nx"}),
         .message = failure_message{"12: text_after_end"}},
        {.name = "blank_line_after_end",
         .text = case_text{join_lines(make_base_lines()).value + "\n"},
         .message = failure_message{"12: text_after_end"}},
        {.name = "end_with_a_value",
         .text = plant_in_base(replaced_lines{"end"}, replacing_text{"end 1"}),
         .message = failure_message{"11: wrong_value_count"}},
        {.name = "missing_end_after_a_record_fault",
         .text = plant_in_base(replaced_lines{"option winding -\nend"}, replacing_text{"option winding clockwise"}),
         .message = failure_message{"0: missing_end"}},
        {.name = "text_after_end_after_a_record_fault",
         .text =
             plant_in_base(replaced_lines{"option winding -\nend"}, replacing_text{"option winding clockwise\nend\nx"}),
         .message = failure_message{"12: text_after_end"}},
        {.name = "end_with_a_value_after_a_record_fault",
         .text =
             plant_in_base(replaced_lines{"option winding -\nend"}, replacing_text{"option winding clockwise\nend 1"}),
         .message = failure_message{"11: wrong_value_count"}},
        {.name = "no_loops",
         .text = plant_in_base(replaced_lines{"loops 1"}, replacing_text{"loops 0"}),
         .message = failure_message{"2: inconsistent_count"}},
        {.name = "loops_beyond_the_records",
         .text = plant_in_base(replaced_lines{"loops 1"}, replacing_text{"loops 2"}),
         .message = failure_message{"8: inconsistent_count"}},
        {.name = "loops_count_of_a_giant",
         .text = plant_in_base(replaced_lines{"loops 1"}, replacing_text{"loops 2147483647"}),
         .message = failure_message{"8: inconsistent_count"}},
        {.name = "loops_count_beyond_an_int",
         .text = plant_in_base(replaced_lines{"loops 1"}, replacing_text{"loops 2147483648"}),
         .message = failure_message{"2: invalid_value"}},
        {.name = "vertices_beyond_the_records",
         .text = plant_in_base(replaced_lines{"loop 0 3"}, replacing_text{"loop 0 4"}),
         .message = failure_message{"7: inconsistent_count"}},
        {.name = "vertices_fewer_than_the_records",
         .text = plant_in_base(replaced_lines{"loop 0 3"}, replacing_text{"loop 0 2"}),
         .message = failure_message{"6: unexpected_record"}},
        {.name = "negative_vertex_count",
         .text = plant_in_base(replaced_lines{"loop 0 3"}, replacing_text{"loop 0 -3"}),
         .message = failure_message{"3: invalid_value"}},
        {.name = "loop_place_wrong",
         .text = plant_in_base(replaced_lines{"loop 0 3"}, replacing_text{"loop 1 3"}),
         .message = failure_message{"3: unexpected_record"}},
        {.name = "vertex_index_wrong",
         .text = plant_in_base(replaced_lines{"vertex 0 1 4 0"}, replacing_text{"vertex 0 2 4 0"}),
         .message = failure_message{"5: unexpected_record"}},
        {.name = "vertex_loop_wrong",
         .text = plant_in_base(replaced_lines{"vertex 0 1 4 0"}, replacing_text{"vertex 1 1 4 0"}),
         .message = failure_message{"5: unexpected_record"}},
        {.name = "vertex_without_y",
         .text = plant_in_base(replaced_lines{"vertex 0 1 4 0"}, replacing_text{"vertex 0 1 4"}),
         .message = failure_message{"5: wrong_value_count"}},
        {.name = "vertex_with_a_third_number",
         .text = plant_in_base(replaced_lines{"vertex 0 1 4 0"}, replacing_text{"vertex 0 1 4 0 7"}),
         .message = failure_message{"5: wrong_value_count"}},
        {.name = "vertex_with_an_empty_token",
         .text = plant_in_base(replaced_lines{"vertex 0 1 4 0"}, replacing_text{"vertex 0 1  4 0"}),
         .message = failure_message{"5: invalid_value"}},
        {.name = "weights_place_wrong",
         .text = plant_in_base(replaced_lines{"weights 0 -"}, replacing_text{"weights 1 -"}),
         .message = failure_message{"7: unexpected_record"}},
        {.name = "weights_missing_values",
         .text = plant_in_base(replaced_lines{"weights 0 -"}, replacing_text{"weights 0 3 1 1"}),
         .message = failure_message{"7: wrong_value_count"}},
        {.name = "weights_count_of_a_giant",
         .text = plant_in_base(replaced_lines{"weights 0 -"}, replacing_text{"weights 0 2147483647 1"}),
         .message = failure_message{"7: wrong_value_count"}},
        {.name = "weights_value_unreadable",
         .text = plant_in_base(replaced_lines{"weights 0 -"}, replacing_text{"weights 0 1 x"}),
         .message = failure_message{"7: invalid_value"}},
        {.name = "weights_record_absent",
         .text = plant_in_base(replaced_lines{"weights 0 -"}, replacing_text{""}),
         .message = failure_message{"7: unexpected_record"}},
        {.name = "options_swapped",
         .text = plant_in_base(replaced_lines{"option perceptual_floor -\noption noise_floor -"},
                               replacing_text{"option noise_floor -\noption perceptual_floor -"}),
         .message = failure_message{"8: unexpected_record"}},
        {.name = "floor_unreadable",
         .text =
             plant_in_base(replaced_lines{"option perceptual_floor -"}, replacing_text{"option perceptual_floor x"}),
         .message = failure_message{"8: invalid_value"}},
        {.name = "option_absent",
         .text = plant_in_base(replaced_lines{"option winding -"}, replacing_text{""}),
         .message = failure_message{"10: unexpected_record"}},
        {.name = "winding_unknown",
         .text = plant_in_base(replaced_lines{"option winding -"}, replacing_text{"option winding clockwise"}),
         .message = failure_message{"10: invalid_value"}},
        {.name = "record_after_the_options",
         .text = plant_in_base(replaced_lines{"end"}, replacing_text{"weights 0 -\nend"}),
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
                        .text = plant_in_base(replaced_lines{"vertex 0 1 4 0"}, replacing_text{planted}),
                        .message = failure_message{"5: invalid_value"}});
    }
    return rows;
}

std::vector<outcome_without_end_row> make_outcome_without_end_rows()
{
    return {
        {.name = "outcome_before_the_loops",
         .text = case_text{"skeleton_case 1\noutcome solved\n"},
         .demo_message = failure_message{"2: unexpected_record"},
         .oracle_message = reader_message{"0: missing_end"}},
        {.name = "outcome_after_a_record_fault",
         .text = plant_in_base(replaced_lines{"option winding -\nend"},
                               replacing_text{"option winding clockwise\noutcome solved"}),
         .demo_message = failure_message{"10: invalid_value"},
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
    if (!row.text)
    {
        ADD_FAILURE() << "the plant found no line to replace";
        return;
    }
    std::variant<skeleton_solver_demo::parsed_case, skeleton_solver_demo::source_failure> const parsed =
        skeleton_solver_demo::parse_case(row.text->value);
    EXPECT_EQ(get_failure_message(parsed), row.message.value);
    EXPECT_EQ(get_reader_message(row.text->value), row.message.value) << "the oracle reader and the demo disagree";
}

void check_outcome_without_end(outcome_without_end_row const& row)
{
    if (!row.text)
    {
        ADD_FAILURE() << "the plant found no line to replace";
        return;
    }
    std::variant<skeleton_solver_demo::parsed_case, skeleton_solver_demo::source_failure> const parsed =
        skeleton_solver_demo::parse_case(row.text->value);
    EXPECT_EQ(get_failure_message(parsed), row.demo_message.value);
    EXPECT_EQ(get_reader_message(row.text->value), row.oracle_message.value);
}
}
