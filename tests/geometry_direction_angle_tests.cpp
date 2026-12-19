#include "direction_angle.h"
#include "geometry_rows.h"
#include "same_bits.h"
#include "test_registry.h"

#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <limits>
#include <string>
#include <string_view>
#include <vector>

// The exact results of the C standard's atan2 for signed zeros, infinities and NaN, with pi and pi / 2 written as
// hexadecimal floating-point literals, and the quotients that the port's two far branches take.
namespace skeleton_solver_tests::detail
{
inline constexpr double direction_nan = std::numeric_limits<double>::quiet_NaN();
inline constexpr double direction_infinity = std::numeric_limits<double>::infinity();
inline constexpr double direction_pi = 0x1.921fb54442d18p+1;
inline constexpr double direction_half_pi = 0x1.921fb54442d18p+0;
inline constexpr double direction_quarter_pi = 0x1.921fb54442d18p-1;
inline constexpr double direction_three_quarter_pi = 0x1.2d97c7f3321d2p+1;
inline constexpr std::string_view direction_angle_prefix = "skeleton.geometry.stages.direction_angle.";

struct direction_angle_row
{
    std::string_view name;
    double y;
    double x;
    double expected;
};

[[nodiscard]] std::vector<direction_angle_row> make_zero_rows();
[[nodiscard]] std::vector<direction_angle_row> make_axis_rows();
[[nodiscard]] std::vector<direction_angle_row> make_infinity_rows();
[[nodiscard]] std::vector<direction_angle_row> make_nan_rows();
[[nodiscard]] std::vector<direction_angle_row> make_far_quotient_rows();
void add_direction_angle_row(direction_angle_row const& row);

void add_direction_angle_rows()
{
    for (auto const& rows :
         {make_zero_rows(), make_axis_rows(), make_infinity_rows(), make_nan_rows(), make_far_quotient_rows()})
    {
        for (auto const& row : rows)
        {
            add_direction_angle_row(row);
        }
    }
}

void add_direction_angle_row(direction_angle_row const& row)
{
    add_test(std::string{direction_angle_prefix} + std::string{row.name}, [row] {
        auto const angle = skeleton_solver::detail::compute_direction_angle({.x = row.x, .y = row.y});
        EXPECT_TRUE(have_same_number("the angle", "the expectation", angle.value, row.expected));
    });
}

std::vector<direction_angle_row> make_zero_rows()
{
    return {
        {.name = "positive_zero_over_positive_signed_zero", .y = 0.0, .x = 2.0, .expected = 0.0},
        {.name = "negative_zero_over_positive_signed_zero", .y = -0.0, .x = 2.0, .expected = -0.0},
        {.name = "positive_zero_over_negative_signed_zero", .y = 0.0, .x = -2.0, .expected = direction_pi},
        {.name = "negative_zero_over_negative_signed_zero", .y = -0.0, .x = -2.0, .expected = -direction_pi},
        {.name = "positive_zero_over_one_signed_zero", .y = 0.0, .x = 1.0, .expected = 0.0},
        {.name = "negative_zero_over_one_signed_zero", .y = -0.0, .x = 1.0, .expected = -0.0},
        {.name = "positive_zero_over_positive_zero_signed_zero", .y = 0.0, .x = 0.0, .expected = 0.0},
        {.name = "negative_zero_over_positive_zero_signed_zero", .y = -0.0, .x = 0.0, .expected = -0.0},
        {.name = "positive_zero_over_negative_zero_signed_zero", .y = 0.0, .x = -0.0, .expected = direction_pi},
        {.name = "negative_zero_over_negative_zero_signed_zero", .y = -0.0, .x = -0.0, .expected = -direction_pi},
    };
}

std::vector<direction_angle_row> make_axis_rows()
{
    return {
        {.name = "positive_over_positive_zero_signed_zero", .y = 3.0, .x = 0.0, .expected = direction_half_pi},
        {.name = "negative_over_positive_zero_signed_zero", .y = -3.0, .x = 0.0, .expected = -direction_half_pi},
        {.name = "positive_over_negative_zero_signed_zero", .y = 3.0, .x = -0.0, .expected = direction_half_pi},
        {.name = "negative_over_negative_zero_signed_zero", .y = -3.0, .x = -0.0, .expected = -direction_half_pi},
    };
}

std::vector<direction_angle_row> make_infinity_rows()
{
    return {
        {.name = "finite_over_positive_infinity", .y = 3.0, .x = direction_infinity, .expected = 0.0},
        {.name = "negative_over_positive_infinity_signed_zero", .y = -3.0, .x = direction_infinity, .expected = -0.0},
        {.name = "finite_over_negative_infinity", .y = 3.0, .x = -direction_infinity, .expected = direction_pi},
        {.name = "negative_over_negative_infinity", .y = -3.0, .x = -direction_infinity, .expected = -direction_pi},
        {.name = "positive_zero_over_negative_infinity_signed_zero",
         .y = 0.0,
         .x = -direction_infinity,
         .expected = direction_pi},
        {.name = "negative_zero_over_positive_infinity_signed_zero",
         .y = -0.0,
         .x = direction_infinity,
         .expected = -0.0},
        {.name = "infinity_over_positive_infinity",
         .y = direction_infinity,
         .x = direction_infinity,
         .expected = direction_quarter_pi},
        {.name = "negative_infinity_over_positive_infinity",
         .y = -direction_infinity,
         .x = direction_infinity,
         .expected = -direction_quarter_pi},
        {.name = "infinity_over_negative_infinity",
         .y = direction_infinity,
         .x = -direction_infinity,
         .expected = direction_three_quarter_pi},
        {.name = "negative_infinity_over_negative_infinity",
         .y = -direction_infinity,
         .x = -direction_infinity,
         .expected = -direction_three_quarter_pi},
        {.name = "infinity_over_finite", .y = direction_infinity, .x = 2.0, .expected = direction_half_pi},
        {.name = "negative_infinity_over_finite", .y = -direction_infinity, .x = 2.0, .expected = -direction_half_pi},
        {.name = "infinity_over_negative_finite", .y = direction_infinity, .x = -2.0, .expected = direction_half_pi},
    };
}

std::vector<direction_angle_row> make_nan_rows()
{
    return {
        {.name = "not_a_number_over_finite_nan", .y = direction_nan, .x = 2.0, .expected = direction_nan},
        {.name = "finite_over_not_a_number_nan", .y = 2.0, .x = direction_nan, .expected = direction_nan},
        {.name = "not_a_number_over_not_a_number_nan",
         .y = direction_nan,
         .x = direction_nan,
         .expected = direction_nan},
        {.name = "infinity_over_not_a_number_nan",
         .y = direction_infinity,
         .x = direction_nan,
         .expected = direction_nan},
        {.name = "not_a_number_over_infinity_nan",
         .y = direction_nan,
         .x = direction_infinity,
         .expected = direction_nan},
        {.name = "not_a_number_over_one_nan", .y = direction_nan, .x = 1.0, .expected = direction_nan},
        {.name = "zero_over_not_a_number_nan", .y = 0.0, .x = direction_nan, .expected = direction_nan},
    };
}

std::vector<direction_angle_row> make_far_quotient_rows()
{
    return {
        {.name = "huge_quotient", .y = 1e300, .x = 1e-300, .expected = direction_half_pi},
        {.name = "huge_quotient_negative_y", .y = -1e300, .x = 1e-300, .expected = -direction_half_pi},
        {.name = "huge_quotient_negative_x", .y = 1e300, .x = -1e-300, .expected = direction_half_pi},
        {.name = "huge_quotient_negative_both", .y = -1e300, .x = -1e-300, .expected = -direction_half_pi},
        {.name = "tiny_quotient_positive_x", .y = 1e-300, .x = 1e300, .expected = 0.0},
        {.name = "tiny_quotient_negative_y_signed_zero", .y = -1e-300, .x = 1e300, .expected = -0.0},
        {.name = "tiny_quotient_negative_x", .y = 1e-300, .x = -1e300, .expected = direction_pi},
        {.name = "tiny_quotient_negative_both", .y = -1e-300, .x = -1e300, .expected = -direction_pi},
    };
}
}
