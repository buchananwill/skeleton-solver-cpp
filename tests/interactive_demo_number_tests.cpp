#include "corpus_read.h"
#include "interactive_demo_rows.h"
#include "number_rows.h"
#include "same_bits.h"
#include "test_registry.h"

#include <skeleton_solver/normalisation.h>
#include <skeleton_solver/stepped_solve_result.h>

#include <gtest/gtest.h>

#include <limits>
#include <optional>
#include <skeleton_solver_demo/number_field.h>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/outcome_comparison.h>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
struct format_row
{
    std::string name;
    double value{};
    number_spelling spelling;
};

struct parse_row
{
    std::string name;
    number_spelling spelling;
    double value{};
};

[[nodiscard]] std::vector<format_row> make_format_rows();
[[nodiscard]] std::vector<parse_row> make_parse_rows();
void check_format(format_row const& row);
void check_parse(parse_row const& row);
void check_refused(refused_number const& row);
void check_round_trip();
void check_writers_agree();

void add_number_field_rows()
{
    for (auto const& row : make_format_rows())
    {
        add_test("skeleton.interactive_demo.number_field.format_" + row.name, [row] { check_format(row); });
    }
    for (auto const& row : make_parse_rows())
    {
        add_test("skeleton.interactive_demo.number_field.parse_" + row.name, [row] { check_parse(row); });
    }
    for (auto const& row : make_refused_numbers())
    {
        add_test("skeleton.interactive_demo.number_field.refuse_" + row.name, [row] { check_refused(row); });
    }
    add_test("skeleton.interactive_demo.number_field.round_trip_by_bits", check_round_trip);
    add_test("skeleton.interactive_demo.number_field.writer_agrees_with_the_reader", check_writers_agree);
}

// The shorter of the fixed and the scientific form, the fixed one on a tie, as std::to_chars gives it.
std::vector<format_row> make_format_rows()
{
    constexpr double infinity = std::numeric_limits<double>::infinity();
    return {
        {.name = "whole", .value = 800, .spelling = number_spelling{"800"}},
        {.name = "tie_between_forms_is_fixed", .value = 10000, .spelling = number_spelling{"10000"}},
        {.name = "scientific_where_shorter", .value = 100000, .spelling = number_spelling{"1e+05"}},
        {.name = "tenth", .value = 0.1, .spelling = number_spelling{"0.1"}},
        {.name = "third", .value = 1.0 / 3.0, .spelling = number_spelling{"0.3333333333333333"}},
        {.name = "fraction", .value = 123456.5, .spelling = number_spelling{"123456.5"}},
        {.name = "small_is_scientific", .value = 1.5e-7, .spelling = number_spelling{"1.5e-07"}},
        {.name = "large_is_scientific", .value = 1e21, .spelling = number_spelling{"1e+21"}},
        {.name = "smallest_subnormal", .value = 5e-324, .spelling = number_spelling{"5e-324"}},
        {.name = "largest_finite",
         .value = 1.7976931348623157e308,
         .spelling = number_spelling{"1.7976931348623157e+308"}},
        {.name = "negative_zero", .value = -0.0, .spelling = number_spelling{"-0"}},
        {.name = "zero", .value = 0.0, .spelling = number_spelling{"0"}},
        {.name = "nan", .value = std::numeric_limits<double>::quiet_NaN(), .spelling = number_spelling{"nan"}},
        {.name = "negative_nan",
         .value = -std::numeric_limits<double>::quiet_NaN(),
         .spelling = number_spelling{"nan"}},
        {.name = "infinity", .value = infinity, .spelling = number_spelling{"inf"}},
        {.name = "negative_infinity", .value = -infinity, .spelling = number_spelling{"-inf"}},
    };
}

std::vector<parse_row> make_parse_rows()
{
    constexpr double infinity = std::numeric_limits<double>::infinity();
    return {
        {.name = "zero", .spelling = number_spelling{"0"}, .value = 0.0},
        {.name = "negative_zero", .spelling = number_spelling{"-0"}, .value = -0.0},
        {.name = "whole", .spelling = number_spelling{"800"}, .value = 800},
        {.name = "negative_fraction", .spelling = number_spelling{"-12.5"}, .value = -12.5},
        {.name = "signed_exponent", .spelling = number_spelling{"1e+21"}, .value = 1e21},
        {.name = "negative_exponent", .spelling = number_spelling{"1.5e-07"}, .value = 1.5e-7},
        {.name = "exponent_without_leading_zero", .spelling = number_spelling{"1.5e-7"}, .value = 1.5e-7},
        {.name = "smallest_subnormal", .spelling = number_spelling{"5e-324"}, .value = 5e-324},
        {.name = "largest_finite",
         .spelling = number_spelling{"1.7976931348623157e+308"},
         .value = 1.7976931348623157e308},
        {.name = "nan", .spelling = number_spelling{"nan"}, .value = std::numeric_limits<double>::quiet_NaN()},
        {.name = "infinity", .spelling = number_spelling{"inf"}, .value = infinity},
        {.name = "negative_infinity", .spelling = number_spelling{"-inf"}, .value = -infinity},
    };
}

void check_format(format_row const& row)
{
    EXPECT_EQ(skeleton_solver_demo::format_number(row.value), row.spelling.value);
}

void check_parse(parse_row const& row)
{
    std::optional<double> const parsed = skeleton_solver_demo::parse_number(row.spelling.value);
    ASSERT_TRUE(parsed.has_value());
    EXPECT_TRUE(have_same_number("parsed", "expected", *parsed, row.value));
}

void check_refused(refused_number const& row)
{
    EXPECT_FALSE(skeleton_solver_demo::parse_number(row.spelling.value).has_value());
}

// Looking at a value never rewrites its bits.
void check_round_trip()
{
    for (double const value : make_round_trip_values())
    {
        std::string const text = skeleton_solver_demo::format_number(value);
        std::optional<double> const parsed = skeleton_solver_demo::parse_number(text);
        ASSERT_TRUE(parsed.has_value()) << text;
        EXPECT_TRUE(have_same_number("parsed " + text, "value", *parsed, value));
    }
}

// The oracle reader writes the numbers of a difference by a copy of the demo's writer, so that a difference reads as
// the case files do.
void check_writers_agree()
{
    std::optional<skeleton_solver_oracle::case_record> const read =
        read_parsed("cases/single/triangle.case", skeleton_solver_oracle::read_case);
    if (!read)
    {
        return;
    }
    skeleton_solver_oracle::case_record expected = *read;
    ASSERT_TRUE(std::holds_alternative<skeleton_solver::stepped_solve_result>(expected.outcome));
    std::get<skeleton_solver::stepped_solve_result>(expected.outcome).result.normalisation.to_unit_scale =
        skeleton_solver::to_unit_factor{0.5};
    for (double const value : make_round_trip_values())
    {
        skeleton_solver::stepped_solve_outcome actual = expected.outcome;
        std::get<skeleton_solver::stepped_solve_result>(actual).result.normalisation.to_unit_scale =
            skeleton_solver::to_unit_factor{value};
        std::vector<std::string> const differences = skeleton_solver_oracle::find_outcome_differences(actual, expected);
        ASSERT_EQ(differences.size(), 1U) << skeleton_solver_demo::format_number(value);
        EXPECT_EQ(differences[0], "normalisation to_unit_scale: actual " + skeleton_solver_demo::format_number(value)
                                      + ", expected 0.5");
    }
}
}
