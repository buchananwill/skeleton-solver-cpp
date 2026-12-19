#include "corpus_path.h"
#include "interactive_demo_rows.h"
#include "solve_input_bits.h"
#include "test_registry.h"

#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/vector2.h>
#include <skeleton_solver/winding_policy.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <limits>
#include <optional>
#include <skeleton_solver_demo/input_file.h>
#include <skeleton_solver_demo/solve_input.h>
#include <skeleton_solver_demo/source_failure.h>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using text_lines = std::vector<std::string>;

struct fault_row
{
    std::string name;
    std::string text;
    std::string message;
};

struct accepted_row
{
    std::string name;
    std::string text;
    skeleton_solver_demo::case_ending ending{};
    skeleton_solver_demo::solve_input input;
};

[[nodiscard]] text_lines make_base_lines();
[[nodiscard]] std::string join_lines(text_lines const& lines);
[[nodiscard]] text_lines replaced(text_lines lines, std::size_t line, std::string const& text);
[[nodiscard]] text_lines removed(text_lines lines, std::size_t line);
[[nodiscard]] text_lines inserted(text_lines lines, std::size_t line, std::string const& text);
[[nodiscard]] std::vector<fault_row> make_fault_rows();
[[nodiscard]] std::vector<fault_row> make_number_fault_rows();
[[nodiscard]] std::vector<accepted_row> make_accepted_rows();
[[nodiscard]] skeleton_solver_demo::solve_input make_base_input();
void check_fault(fault_row const& row);
void check_accepted(accepted_row const& row);
void check_unreadable_file();
void check_malformed_file();
void check_committed_case_file();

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
    for (auto const& row : make_accepted_rows())
    {
        add_test("skeleton.interactive_demo.input_accepted." + row.name, [row] { check_accepted(row); });
    }
    add_test("skeleton.interactive_demo.input_fault.unreadable_file", check_unreadable_file);
    add_test("skeleton.interactive_demo.input_fault.malformed_file", check_malformed_file);
    add_test("skeleton.interactive_demo.input_accepted.committed_case_file", check_committed_case_file);
}

// The triangle (0, 0), (4, 0), (0, 3), at default options, line by line; the line numbers of the rows are its own.
text_lines make_base_lines()
{
    return {"skeleton_case 1",      "loops 1",          "loop 0 3",    "vertex 0 0 0 0",
            "vertex 0 1 4 0",       "vertex 0 2 0 3",   "weights 0 -", "option perceptual_floor -",
            "option noise_floor -", "option winding -", "end"};
}

std::string join_lines(text_lines const& lines)
{
    std::string text;
    for (auto const& line : lines)
    {
        text += line + '\n';
    }
    return text;
}

text_lines replaced(text_lines lines, std::size_t line, std::string const& text)
{
    lines[line - 1] = text;
    return lines;
}

text_lines removed(text_lines lines, std::size_t line)
{
    lines.erase(lines.begin() + static_cast<std::ptrdiff_t>(line - 1));
    return lines;
}

text_lines inserted(text_lines lines, std::size_t line, std::string const& text)
{
    lines.insert(lines.begin() + static_cast<std::ptrdiff_t>(line - 1), text);
    return lines;
}

std::vector<fault_row> make_fault_rows()
{
    text_lines const base = make_base_lines();
    return {
        {.name = "empty_text", .text = "", .message = "1: wrong_format"},
        {.name = "wrong_version",
         .text = join_lines(replaced(base, 1, "skeleton_case 2")),
         .message = "1: wrong_format"},
        {.name = "missing_end", .text = join_lines(removed(base, 11)), .message = "0: missing_end"},
        {.name = "truncated_inside_the_input", .text = "skeleton_case 1\nloops 1\n", .message = "0: missing_end"},
        {.name = "text_after_end", .text = join_lines(inserted(base, 12, "x")), .message = "12: text_after_end"},
        {.name = "blank_line_after_end", .text = join_lines(base) + "\n", .message = "12: text_after_end"},
        {.name = "end_with_a_value",
         .text = join_lines(replaced(base, 11, "end 1")),
         .message = "11: wrong_value_count"},
        {.name = "outcome_before_the_loops",
         .text = "skeleton_case 1\noutcome solved\n",
         .message = "2: unexpected_record"},
        {.name = "no_loops", .text = join_lines(replaced(base, 2, "loops 0")), .message = "2: inconsistent_count"},
        {.name = "loops_beyond_the_records",
         .text = join_lines(replaced(base, 2, "loops 2")),
         .message = "8: inconsistent_count"},
        {.name = "loops_count_of_a_giant",
         .text = join_lines(replaced(base, 2, "loops 2147483647")),
         .message = "8: inconsistent_count"},
        {.name = "loops_count_beyond_an_int",
         .text = join_lines(replaced(base, 2, "loops 2147483648")),
         .message = "2: invalid_value"},
        {.name = "vertices_beyond_the_records",
         .text = join_lines(replaced(base, 3, "loop 0 4")),
         .message = "7: inconsistent_count"},
        {.name = "vertices_fewer_than_the_records",
         .text = join_lines(replaced(base, 3, "loop 0 2")),
         .message = "6: unexpected_record"},
        {.name = "negative_vertex_count",
         .text = join_lines(replaced(base, 3, "loop 0 -3")),
         .message = "3: invalid_value"},
        {.name = "loop_place_wrong",
         .text = join_lines(replaced(base, 3, "loop 1 3")),
         .message = "3: unexpected_record"},
        {.name = "vertex_index_wrong",
         .text = join_lines(replaced(base, 5, "vertex 0 2 4 0")),
         .message = "5: unexpected_record"},
        {.name = "vertex_loop_wrong",
         .text = join_lines(replaced(base, 5, "vertex 1 1 4 0")),
         .message = "5: unexpected_record"},
        {.name = "vertex_without_y",
         .text = join_lines(replaced(base, 5, "vertex 0 1 4")),
         .message = "5: wrong_value_count"},
        {.name = "vertex_with_a_third_number",
         .text = join_lines(replaced(base, 5, "vertex 0 1 4 0 7")),
         .message = "5: wrong_value_count"},
        {.name = "vertex_with_an_empty_token",
         .text = join_lines(replaced(base, 5, "vertex 0 1  4 0")),
         .message = "5: invalid_value"},
        {.name = "weights_place_wrong",
         .text = join_lines(replaced(base, 7, "weights 1 -")),
         .message = "7: unexpected_record"},
        {.name = "weights_missing_values",
         .text = join_lines(replaced(base, 7, "weights 0 3 1 1")),
         .message = "7: wrong_value_count"},
        {.name = "weights_count_of_a_giant",
         .text = join_lines(replaced(base, 7, "weights 0 2147483647 1")),
         .message = "7: wrong_value_count"},
        {.name = "weights_value_unreadable",
         .text = join_lines(replaced(base, 7, "weights 0 1 x")),
         .message = "7: invalid_value"},
        {.name = "weights_record_absent", .text = join_lines(removed(base, 7)), .message = "7: unexpected_record"},
        {.name = "options_swapped",
         .text = join_lines(replaced(replaced(base, 8, "option noise_floor -"), 9, "option perceptual_floor -")),
         .message = "8: unexpected_record"},
        {.name = "floor_unreadable",
         .text = join_lines(replaced(base, 8, "option perceptual_floor x")),
         .message = "8: invalid_value"},
        {.name = "option_absent", .text = join_lines(removed(base, 10)), .message = "10: unexpected_record"},
        {.name = "winding_unknown",
         .text = join_lines(replaced(base, 10, "option winding clockwise")),
         .message = "10: invalid_value"},
        {.name = "record_after_the_options",
         .text = join_lines(inserted(base, 11, "weights 0 -")),
         .message = "11: unexpected_record"},
    };
}

// Each is a number a case file would never spell, in the first vertex's place.
std::vector<fault_row> make_number_fault_rows()
{
    text_lines const base = make_base_lines();
    std::vector<std::pair<std::string, std::string>> const numbers{
        {"leading_zero", "04"},           {"plus_sign", "+4"},          {"bare_fraction", ".5"}, {"bare_point", "5."},
        {"exponent_without_sign", "1e5"}, {"capital_exponent", "1E+5"}, {"hexadecimal", "0x4"},  {"capital_nan", "NaN"},
        {"spelt_infinity", "infinity"},   {"out_of_range", "1e999"},    {"comma", "4,5"},        {"double_sign", "--4"},
        {"signed_inf_with_plus", "+inf"}, {"negative_nan", "-nan"},     {"letter", "x"},
    };
    std::vector<fault_row> rows;
    for (auto const& [name, number] : numbers)
    {
        rows.push_back({.name = "number_" + name,
                        .text = join_lines(replaced(base, 5, "vertex 0 1 " + number + " 0")),
                        .message = "5: invalid_value"});
    }
    return rows;
}

skeleton_solver_demo::solve_input make_base_input()
{
    return {.loops = {{.vertices = {{.x = 0, .y = 0}, {.x = 4, .y = 0}, {.x = 0, .y = 3}}, .weights = {}}},
            .perceptual_floor = std::nullopt,
            .noise_floor = std::nullopt,
            .winding = skeleton_solver::winding_policy::normalise};
}

std::vector<accepted_row> make_accepted_rows()
{
    text_lines const base = make_base_lines();
    std::string const quiet_text = join_lines(base);
    skeleton_solver_demo::solve_input given = make_base_input();
    given.loops[0].weights = {1, 2, 1.5};
    given.perceptual_floor = skeleton_solver::perceptual_floor_length{0.5};
    given.noise_floor = skeleton_solver::noise_floor_length{1.5e-7};
    given.winding = skeleton_solver::winding_policy::as_given;
    skeleton_solver_demo::solve_input special = make_base_input();
    special.loops[0].vertices = {
        {.x = -0.0, .y = std::numeric_limits<double>::quiet_NaN()},
        {.x = std::numeric_limits<double>::infinity(), .y = -std::numeric_limits<double>::infinity()},
        {.x = 5e-324, .y = 1.7976931348623157e308}};
    std::string crlf;
    for (auto const& line : base)
    {
        crlf += line + "\r\n";
    }
    return {
        {.name = "plain",
         .text = quiet_text,
         .ending = skeleton_solver_demo::case_ending::input_only,
         .input = make_base_input()},
        {.name = "crlf",
         .text = crlf,
         .ending = skeleton_solver_demo::case_ending::input_only,
         .input = make_base_input()},
        {.name = "last_line_unterminated",
         .text = join_lines(base).substr(0, quiet_text.size() - 1),
         .ending = skeleton_solver_demo::case_ending::input_only,
         .input = make_base_input()},
        {.name = "outcome_stops_the_reading",
         .text = join_lines(replaced(base, 11, "outcome solved")) + "complete 1\nnothing this reader knows\n",
         .ending = skeleton_solver_demo::case_ending::recorded_outcome,
         .input = make_base_input()},
        {.name = "weights_of_none",
         .text = join_lines(replaced(base, 7, "weights 0 0")),
         .ending = skeleton_solver_demo::case_ending::input_only,
         .input = make_base_input()},
        {.name = "every_option_given",
         .text = join_lines(
             replaced(replaced(replaced(replaced(base, 7, "weights 0 3 1 2 1.5"), 8, "option perceptual_floor 0.5"), 9,
                               "option noise_floor 1.5e-7"),
                      10, "option winding as_given")),
         .ending = skeleton_solver_demo::case_ending::input_only,
         .input = given},
        {.name = "special_numbers",
         .text = join_lines(replaced(replaced(replaced(base, 4, "vertex 0 0 -0 nan"), 5, "vertex 0 1 inf -inf"), 6,
                                     "vertex 0 2 5e-324 1.7976931348623157e+308")),
         .ending = skeleton_solver_demo::case_ending::input_only,
         .input = special},
    };
}

void check_fault(fault_row const& row)
{
    std::variant<skeleton_solver_demo::parsed_case, skeleton_solver_demo::source_failure> const parsed =
        skeleton_solver_demo::parse_case(row.text);
    ASSERT_TRUE(std::holds_alternative<skeleton_solver_demo::source_failure>(parsed)) << "the text was accepted";
    EXPECT_EQ(std::get<skeleton_solver_demo::source_failure>(parsed).message, row.message);
}

void check_accepted(accepted_row const& row)
{
    std::variant<skeleton_solver_demo::parsed_case, skeleton_solver_demo::source_failure> const parsed =
        skeleton_solver_demo::parse_case(row.text);
    ASSERT_TRUE(std::holds_alternative<skeleton_solver_demo::parsed_case>(parsed))
        << std::get<skeleton_solver_demo::source_failure>(parsed).message;
    auto const& read = std::get<skeleton_solver_demo::parsed_case>(parsed);
    EXPECT_EQ(read.ending, row.ending);
    EXPECT_TRUE(have_same_input(read.input, row.input));
}

void check_unreadable_file()
{
    std::variant<skeleton_solver_demo::parsed_case, skeleton_solver_demo::source_failure> const read =
        skeleton_solver_demo::read_case_file("no_such_case.case");
    ASSERT_TRUE(std::holds_alternative<skeleton_solver_demo::source_failure>(read));
    EXPECT_EQ(std::get<skeleton_solver_demo::source_failure>(read).message, "no_such_case.case:0: unreadable_file");
}

// The index is a file that is read and is no case.
void check_malformed_file()
{
    std::string const path = make_corpus_path("index.txt");
    std::variant<skeleton_solver_demo::parsed_case, skeleton_solver_demo::source_failure> const read =
        skeleton_solver_demo::read_case_file(path);
    ASSERT_TRUE(std::holds_alternative<skeleton_solver_demo::source_failure>(read));
    EXPECT_EQ(std::get<skeleton_solver_demo::source_failure>(read).message, path + ":1: wrong_format");
}

// The triangle of the corpus, read from its file and ending in its recorded outcome.
void check_committed_case_file()
{
    std::variant<skeleton_solver_demo::parsed_case, skeleton_solver_demo::source_failure> const read =
        skeleton_solver_demo::read_case_file(make_corpus_path("cases/single/triangle.case"));
    ASSERT_TRUE(std::holds_alternative<skeleton_solver_demo::parsed_case>(read));
    auto const& parsed = std::get<skeleton_solver_demo::parsed_case>(read);
    EXPECT_EQ(parsed.ending, skeleton_solver_demo::case_ending::recorded_outcome);
    skeleton_solver_demo::solve_input expected = make_base_input();
    expected.loops[0].vertices = {{.x = 0, .y = 0}, {.x = 2, .y = 4}, {.x = 4, .y = 0}};
    EXPECT_TRUE(have_same_input(parsed.input, expected));
}
}
