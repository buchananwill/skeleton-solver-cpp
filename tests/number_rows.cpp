#include "number_rows.h"

#include <limits>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
std::vector<refused_number> make_refused_numbers()
{
    return {
        {.name = "empty", .spelling = number_spelling{""}},
        {.name = "leading_space", .spelling = number_spelling{" 1"}},
        {.name = "trailing_space", .spelling = number_spelling{"1 "}},
        {.name = "plus_sign", .spelling = number_spelling{"+1"}},
        {.name = "bare_fraction", .spelling = number_spelling{".5"}},
        {.name = "bare_point", .spelling = number_spelling{"5."}},
        {.name = "leading_zero", .spelling = number_spelling{"01"}},
        {.name = "exponent_without_sign", .spelling = number_spelling{"1e5"}},
        {.name = "capital_exponent", .spelling = number_spelling{"1E+5"}},
        {.name = "hexadecimal", .spelling = number_spelling{"0x10"}},
        {.name = "capital_nan", .spelling = number_spelling{"NaN"}},
        {.name = "spelt_infinity", .spelling = number_spelling{"infinity"}},
        {.name = "signed_inf_with_plus", .spelling = number_spelling{"+inf"}},
        {.name = "negative_nan", .spelling = number_spelling{"-nan"}},
        {.name = "comma_for_point", .spelling = number_spelling{"1,5"}},
        {.name = "double_sign", .spelling = number_spelling{"--1"}},
        {.name = "sign_alone", .spelling = number_spelling{"-"}},
        {.name = "exponent_alone", .spelling = number_spelling{"e+5"}},
        {.name = "exponent_without_digits", .spelling = number_spelling{"1e+"}},
        {.name = "out_of_range", .spelling = number_spelling{"1e999"}},
        {.name = "letter", .spelling = number_spelling{"x"}},
        {.name = "words", .spelling = number_spelling{"one"}},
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
}
