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
        {"empty_text", "", "1: wrong_format"},
        {"wrong_version", join_lines(replaced(base, 1, "skeleton_case 2")), "1: wrong_format"},
        {"missing_end", join_lines(removed(base, 11)), "0: missing_end"},
        {"truncated_inside_the_input", "skeleton_case 1\nloops 1\n", "0: missing_end"},
        {"text_after_end", join_lines(inserted(base, 12, "x")), "12: text_after_end"},
        {"blank_line_after_end", join_lines(base) + "\n", "12: text_after_end"},
        {"end_with_a_value", join_lines(replaced(base, 11, "end 1")), "11: wrong_value_count"},
        {"outcome_before_the_loops", "skeleton_case 1\noutcome solved\n", "2: unexpected_record"},
        {"no_loops", join_lines(replaced(base, 2, "loops 0")), "2: inconsistent_count"},
        {"loops_beyond_the_records", join_lines(replaced(base, 2, "loops 2")), "8: inconsistent_count"},
        {"loops_count_of_a_giant", join_lines(replaced(base, 2, "loops 2147483647")), "8: inconsistent_count"},
        {"loops_count_beyond_an_int", join_lines(replaced(base, 2, "loops 2147483648")), "2: invalid_value"},
        {"vertices_beyond_the_records", join_lines(replaced(base, 3, "loop 0 4")), "7: inconsistent_count"},
        {"vertices_fewer_than_the_records", join_lines(replaced(base, 3, "loop 0 2")), "6: unexpected_record"},
        {"negative_vertex_count", join_lines(replaced(base, 3, "loop 0 -3")), "3: invalid_value"},
        {"loop_place_wrong", join_lines(replaced(base, 3, "loop 1 3")), "3: unexpected_record"},
        {"vertex_index_wrong", join_lines(replaced(base, 5, "vertex 0 2 4 0")), "5: unexpected_record"},
        {"vertex_loop_wrong", join_lines(replaced(base, 5, "vertex 1 1 4 0")), "5: unexpected_record"},
        {"vertex_without_y", join_lines(replaced(base, 5, "vertex 0 1 4")), "5: wrong_value_count"},
        {"vertex_with_a_third_number", join_lines(replaced(base, 5, "vertex 0 1 4 0 7")), "5: wrong_value_count"},
        {"vertex_with_an_empty_token", join_lines(replaced(base, 5, "vertex 0 1  4 0")), "5: invalid_value"},
        {"weights_place_wrong", join_lines(replaced(base, 7, "weights 1 -")), "7: unexpected_record"},
        {"weights_missing_values", join_lines(replaced(base, 7, "weights 0 3 1 1")), "7: wrong_value_count"},
        {"weights_count_of_a_giant", join_lines(replaced(base, 7, "weights 0 2147483647 1")), "7: wrong_value_count"},
        {"weights_value_unreadable", join_lines(replaced(base, 7, "weights 0 1 x")), "7: invalid_value"},
        {"weights_record_absent", join_lines(removed(base, 7)), "7: unexpected_record"},
        {"options_swapped",
         join_lines(replaced(replaced(base, 8, "option noise_floor -"), 9, "option perceptual_floor -")),
         "8: unexpected_record"},
        {"floor_unreadable", join_lines(replaced(base, 8, "option perceptual_floor x")), "8: invalid_value"},
        {"option_absent", join_lines(removed(base, 10)), "10: unexpected_record"},
        {"winding_unknown", join_lines(replaced(base, 10, "option winding clockwise")), "10: invalid_value"},
        {"record_after_the_options", join_lines(inserted(base, 11, "weights 0 -")), "11: unexpected_record"},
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
        rows.push_back(
            {"number_" + name, join_lines(replaced(base, 5, "vertex 0 1 " + number + " 0")), "5: invalid_value"});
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
        {"plain", quiet_text, skeleton_solver_demo::case_ending::input_only, make_base_input()},
        {"crlf", crlf, skeleton_solver_demo::case_ending::input_only, make_base_input()},
        {"last_line_unterminated", join_lines(base).substr(0, quiet_text.size() - 1),
         skeleton_solver_demo::case_ending::input_only, make_base_input()},
        {"outcome_stops_the_reading",
         join_lines(replaced(base, 11, "outcome solved")) + "complete 1\nnothing this reader knows\n",
         skeleton_solver_demo::case_ending::recorded_outcome, make_base_input()},
        {"weights_of_none", join_lines(replaced(base, 7, "weights 0 0")), skeleton_solver_demo::case_ending::input_only,
         make_base_input()},
        {"every_option_given",
         join_lines(
             replaced(replaced(replaced(replaced(base, 7, "weights 0 3 1 2 1.5"), 8, "option perceptual_floor 0.5"), 9,
                               "option noise_floor 1.5e-7"),
                      10, "option winding as_given")),
         skeleton_solver_demo::case_ending::input_only, given},
        {"special_numbers",
         join_lines(replaced(replaced(replaced(base, 4, "vertex 0 0 -0 nan"), 5, "vertex 0 1 inf -inf"), 6,
                             "vertex 0 2 5e-324 1.7976931348623157e+308")),
         skeleton_solver_demo::case_ending::input_only, special},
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
