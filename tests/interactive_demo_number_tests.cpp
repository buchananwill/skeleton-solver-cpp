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
        {"whole", 800, "800"},
        {"tie_between_forms_is_fixed", 10000, "10000"},
        {"scientific_where_shorter", 100000, "1e+05"},
        {"tenth", 0.1, "0.1"},
        {"third", 1.0 / 3.0, "0.3333333333333333"},
        {"fraction", 123456.5, "123456.5"},
        {"small_is_scientific", 1.5e-7, "1.5e-07"},
        {"large_is_scientific", 1e21, "1e+21"},
        {"smallest_subnormal", 5e-324, "5e-324"},
        {"largest_finite", 1.7976931348623157e308, "1.7976931348623157e+308"},
        {"negative_zero", -0.0, "-0"},
        {"zero", 0.0, "0"},
        {"nan", std::numeric_limits<double>::quiet_NaN(), "nan"},
        {"negative_nan", -std::numeric_limits<double>::quiet_NaN(), "nan"},
        {"infinity", infinity, "inf"},
        {"negative_infinity", -infinity, "-inf"},
    };
}

std::vector<parse_row> make_parse_rows()
{
    constexpr double infinity = std::numeric_limits<double>::infinity();
    return {
        {"zero", "0", 0.0},
        {"negative_zero", "-0", -0.0},
        {"whole", "800", 800},
        {"negative_fraction", "-12.5", -12.5},
        {"signed_exponent", "1e+21", 1e21},
        {"negative_exponent", "1.5e-07", 1.5e-7},
        {"exponent_without_leading_zero", "1.5e-7", 1.5e-7},
        {"smallest_subnormal", "5e-324", 5e-324},
        {"largest_finite", "1.7976931348623157e+308", 1.7976931348623157e308},
        {"nan", "nan", std::numeric_limits<double>::quiet_NaN()},
        {"infinity", "inf", infinity},
        {"negative_infinity", "-inf", -infinity},
    };
}

// Each is text that a person might type and that a case file never holds, so that no field holds a number the file
// could not.
std::vector<refused_row> make_refused_rows()
{
    return {
        {"empty", ""},
        {"leading_space", " 1"},
        {"trailing_space", "1 "},
        {"plus_sign", "+1"},
        {"bare_fraction", ".5"},
        {"bare_point", "5."},
        {"leading_zero", "01"},
        {"exponent_without_sign", "1e5"},
        {"capital_exponent", "1E+5"},
        {"hexadecimal", "0x10"},
        {"capital_nan", "NaN"},
        {"spelt_infinity", "infinity"},
        {"comma_for_point", "1,5"},
        {"double_sign", "--1"},
        {"sign_alone", "-"},
        {"exponent_alone", "e+5"},
        {"exponent_without_digits", "1e+"},
        {"out_of_range", "1e999"},
        {"words", "one"},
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
