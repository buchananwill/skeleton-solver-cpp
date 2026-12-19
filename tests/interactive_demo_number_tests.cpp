#include "interactive_demo_rows.h"
#include "same_bits.h"
#include "test_registry.h"

#include <gtest/gtest.h>

#include <limits>
#include <optional>
#include <skeleton_solver_demo/number_field.h>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
struct format_row
{
    std::string name;
    double value{};
    std::string text;
};

struct parse_row
{
    std::string name;
    std::string text;
    double value{};
};

struct refused_row
{
    std::string name;
    std::string text;
};

[[nodiscard]] std::vector<format_row> make_format_rows();
[[nodiscard]] std::vector<parse_row> make_parse_rows();
[[nodiscard]] std::vector<refused_row> make_refused_rows();
[[nodiscard]] std::vector<double> make_round_trip_values();
void check_format(format_row const& row);
void check_parse(parse_row const& row);
void check_refused(refused_row const& row);
void check_round_trip();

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
    for (auto const& row : make_refused_rows())
    {
        add_test("skeleton.interactive_demo.number_field.refuse_" + row.name, [row] { check_refused(row); });
    }
    add_test("skeleton.interactive_demo.number_field.round_trip_by_bits", check_round_trip);
}

// The shorter of the fixed and the scientific form, the fixed one on a tie, as std::to_chars gives it.
std::vector<format_row> make_format_rows()
{
    constexpr double infinity = std::numeric_limits<double>::infinity();
    return {
        {.name = "whole", .value = 800, .text = "800"},
        {.name = "tie_between_forms_is_fixed", .value = 10000, .text = "10000"},
        {.name = "scientific_where_shorter", .value = 100000, .text = "1e+05"},
        {.name = "tenth", .value = 0.1, .text = "0.1"},
        {.name = "third", .value = 1.0 / 3.0, .text = "0.3333333333333333"},
        {.name = "fraction", .value = 123456.5, .text = "123456.5"},
        {.name = "small_is_scientific", .value = 1.5e-7, .text = "1.5e-07"},
        {.name = "large_is_scientific", .value = 1e21, .text = "1e+21"},
        {.name = "smallest_subnormal", .value = 5e-324, .text = "5e-324"},
        {.name = "largest_finite", .value = 1.7976931348623157e308, .text = "1.7976931348623157e+308"},
        {.name = "negative_zero", .value = -0.0, .text = "-0"},
        {.name = "zero", .value = 0.0, .text = "0"},
        {.name = "nan", .value = std::numeric_limits<double>::quiet_NaN(), .text = "nan"},
        {.name = "negative_nan", .value = -std::numeric_limits<double>::quiet_NaN(), .text = "nan"},
        {.name = "infinity", .value = infinity, .text = "inf"},
        {.name = "negative_infinity", .value = -infinity, .text = "-inf"},
    };
}

std::vector<parse_row> make_parse_rows()
{
    constexpr double infinity = std::numeric_limits<double>::infinity();
    return {
        {.name = "zero", .text = "0", .value = 0.0},
        {.name = "negative_zero", .text = "-0", .value = -0.0},
        {.name = "whole", .text = "800", .value = 800},
        {.name = "negative_fraction", .text = "-12.5", .value = -12.5},
        {.name = "signed_exponent", .text = "1e+21", .value = 1e21},
        {.name = "negative_exponent", .text = "1.5e-07", .value = 1.5e-7},
        {.name = "exponent_without_leading_zero", .text = "1.5e-7", .value = 1.5e-7},
        {.name = "smallest_subnormal", .text = "5e-324", .value = 5e-324},
        {.name = "largest_finite", .text = "1.7976931348623157e+308", .value = 1.7976931348623157e308},
        {.name = "nan", .text = "nan", .value = std::numeric_limits<double>::quiet_NaN()},
        {.name = "infinity", .text = "inf", .value = infinity},
        {.name = "negative_infinity", .text = "-inf", .value = -infinity},
    };
}

// Each is text that a person might type and that a case file never holds, so that no field holds a number the file
// could not.
std::vector<refused_row> make_refused_rows()
{
    return {
        {.name = "empty", .text = ""},
        {.name = "leading_space", .text = " 1"},
        {.name = "trailing_space", .text = "1 "},
        {.name = "plus_sign", .text = "+1"},
        {.name = "bare_fraction", .text = ".5"},
        {.name = "bare_point", .text = "5."},
        {.name = "leading_zero", .text = "01"},
        {.name = "exponent_without_sign", .text = "1e5"},
        {.name = "capital_exponent", .text = "1E+5"},
        {.name = "hexadecimal", .text = "0x10"},
        {.name = "capital_nan", .text = "NaN"},
        {.name = "spelt_infinity", .text = "infinity"},
        {.name = "comma_for_point", .text = "1,5"},
        {.name = "double_sign", .text = "--1"},
        {.name = "sign_alone", .text = "-"},
        {.name = "exponent_alone", .text = "e+5"},
        {.name = "exponent_without_digits", .text = "1e+"},
        {.name = "out_of_range", .text = "1e999"},
        {.name = "words", .text = "one"},
    };
}

std::vector<double> make_round_trip_values()
{
    return {0.0,
            -0.0,
            0.1,
            0.2,
            0.30000000000000004,
            1.0 / 3.0,
            1.5e-7,
            4.9406564584124654e-324,
            2.2250738585072014e-308,
            1.7976931348623157e308,
            9007199254740993.0,
            123456789.12345679,
            -800.0000000000001,
            1e22,
            1e23,
            std::numeric_limits<double>::infinity(),
            -std::numeric_limits<double>::infinity(),
            std::numeric_limits<double>::quiet_NaN()};
}

void check_format(format_row const& row)
{
    EXPECT_EQ(skeleton_solver_demo::format_number(row.value), row.text);
}

void check_parse(parse_row const& row)
{
    std::optional<double> const parsed = skeleton_solver_demo::parse_number(row.text);
    ASSERT_TRUE(parsed.has_value());
    EXPECT_TRUE(have_same_number("parsed", "expected", *parsed, row.value));
}

void check_refused(refused_row const& row)
{
    EXPECT_FALSE(skeleton_solver_demo::parse_number(row.text).has_value());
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
}
