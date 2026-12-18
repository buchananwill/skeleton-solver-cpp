#include "suites.h"
#include "test_registry.h"

#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <skeleton_solver_oracle/parse_token.h>
#include <string_view>

namespace skeleton_solver_tests
{
namespace detail
{
void check_number_forms();
void check_count_and_bit_forms();
}

void add_oracle_reader_token_tests()
{
    add_test("skeleton.oracle_reader.tokens.number_forms", detail::check_number_forms);
    add_test("skeleton.oracle_reader.tokens.count_and_bit_forms", detail::check_count_and_bit_forms);
}

namespace detail
{
void check_number_forms()
{
    for (std::string_view const refused :
         {"", "+1", ".5", "1.", "01", "1e5", "1E+5", "0x1p3", "infinity", "-nan", "NaN", "1 ", "1e+999", "--1", "-"})
    {
        EXPECT_FALSE(skeleton_solver_oracle::parse_number(refused).has_value()) << refused;
    }
    EXPECT_TRUE(std::signbit(skeleton_solver_oracle::parse_number("-0").value_or(1.0)));
    EXPECT_EQ(skeleton_solver_oracle::parse_number("1e+21").value_or(0), 1e21);
    EXPECT_EQ(skeleton_solver_oracle::parse_number("-2.5e-7").value_or(0), -2.5e-7);
}

void check_count_and_bit_forms()
{
    for (std::string_view const refused : {"", "01", "-1", "+1", "1.0", "2147483648"})
    {
        EXPECT_FALSE(skeleton_solver_oracle::parse_count(refused).has_value()) << refused;
    }
    EXPECT_EQ(skeleton_solver_oracle::parse_count("0").value_or(-1), 0);
    EXPECT_EQ(skeleton_solver_oracle::parse_count("2147483647").value_or(-1), 2147483647);
    for (std::string_view const refused : {"", "-", "--1", "+1", "01", "-01", "1.0", "1 ", "2147483648", "-2147483649"})
    {
        EXPECT_FALSE(skeleton_solver_oracle::parse_integer(refused).has_value()) << refused;
    }
    EXPECT_EQ(skeleton_solver_oracle::parse_integer("-1022").value_or(0), -1022);
    EXPECT_EQ(skeleton_solver_oracle::parse_integer("-2147483648").value_or(0), std::numeric_limits<int>::min());
    EXPECT_EQ(skeleton_solver_oracle::parse_integer("7").value_or(0), 7);
    for (std::string_view const refused : {"3FF0000000000000", "3ff000000000000", "3ff00000000000000"})
    {
        EXPECT_FALSE(skeleton_solver_oracle::parse_bits(refused).has_value()) << refused;
    }
    EXPECT_EQ(skeleton_solver_oracle::parse_bits("3ff0000000000001").value_or(0), 0x3ff0000000000001U);
}
}
}
