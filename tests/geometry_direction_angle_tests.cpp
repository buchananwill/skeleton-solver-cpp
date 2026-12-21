#include "direction_angle.h"
#include "geometry_rows.h"
#include "same_bits.h"
#include "special_values.h"
#include "test_registry.h"

#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <string>
#include <string_view>
#include <vector>

// The zero, axis, infinity, NaN and far-quotient expectations are the C standard's atan2; the reduction and quotient
// ones are the pinned runtime's Math.atan2 (node 24.6.0, V8 13.6.233.10), as the direction_angle vectors record them.
namespace skeleton_solver_tests::detail
{
using skeleton_solver::detail::direction_angle;

inline constexpr double direction_pi = 0x1.921fb54442d18p+1;
inline constexpr double direction_half_pi = 0x1.921fb54442d18p+0;
inline constexpr double direction_quarter_pi = 0x1.921fb54442d18p-1;
inline constexpr double direction_three_quarter_pi = 0x1.2d97c7f3321d2p+1;
inline constexpr std::string_view direction_angle_prefix = "skeleton.geometry.stages.direction_angle.";

struct direction_angle_row
{
    std::string_view name;
    skeleton_solver::vector2 direction;
    skeleton_solver::detail::direction_angle expected;
};

[[nodiscard]] std::vector<direction_angle_row> make_direction_angle_zero_rows();
[[nodiscard]] std::vector<direction_angle_row> make_direction_angle_axis_rows();
[[nodiscard]] std::vector<direction_angle_row> make_direction_angle_infinity_rows();
[[nodiscard]] std::vector<direction_angle_row> make_direction_angle_nan_rows();
[[nodiscard]] std::vector<direction_angle_row> make_direction_angle_far_quotient_rows();
[[nodiscard]] std::vector<direction_angle_row> make_direction_angle_reduction_rows();
[[nodiscard]] std::vector<direction_angle_row> make_direction_angle_quotient_rows();
void add_direction_angle_row(direction_angle_row row);

void add_direction_angle_rows()
{
    for (auto const& rows :
         {make_direction_angle_zero_rows(), make_direction_angle_axis_rows(), make_direction_angle_infinity_rows(),
          make_direction_angle_nan_rows(), make_direction_angle_far_quotient_rows(),
          make_direction_angle_reduction_rows(), make_direction_angle_quotient_rows()})
    {
        for (auto const& row : rows)
        {
            add_direction_angle_row(row);
        }
    }
}

void add_direction_angle_row(direction_angle_row row)
{
    add_test(std::string{direction_angle_prefix} + std::string{row.name}, [row] {
        skeleton_solver::detail::direction_angle const angle =
            skeleton_solver::detail::compute_direction_angle(row.direction);
        EXPECT_TRUE(have_same_number("the angle", "the expectation", angle.value, row.expected.value));
    });
}

std::vector<direction_angle_row> make_direction_angle_zero_rows()
{
    return {
        {.name = "positive_zero_over_positive_signed_zero",
         .direction = {.x = 2.0, .y = 0.0},
         .expected = direction_angle{0.0}},
        {.name = "negative_zero_over_positive_signed_zero",
         .direction = {.x = 2.0, .y = -0.0},
         .expected = direction_angle{-0.0}},
        {.name = "positive_zero_over_negative_signed_zero",
         .direction = {.x = -2.0, .y = 0.0},
         .expected = direction_angle{direction_pi}},
        {.name = "negative_zero_over_negative_signed_zero",
         .direction = {.x = -2.0, .y = -0.0},
         .expected = direction_angle{-direction_pi}},
        {.name = "positive_zero_over_one_signed_zero",
         .direction = {.x = 1.0, .y = 0.0},
         .expected = direction_angle{0.0}},
        {.name = "negative_zero_over_one_signed_zero",
         .direction = {.x = 1.0, .y = -0.0},
         .expected = direction_angle{-0.0}},
        {.name = "positive_zero_over_positive_zero_signed_zero",
         .direction = {.x = 0.0, .y = 0.0},
         .expected = direction_angle{0.0}},
        {.name = "negative_zero_over_positive_zero_signed_zero",
         .direction = {.x = 0.0, .y = -0.0},
         .expected = direction_angle{-0.0}},
        {.name = "positive_zero_over_negative_zero_signed_zero",
         .direction = {.x = -0.0, .y = 0.0},
         .expected = direction_angle{direction_pi}},
        {.name = "negative_zero_over_negative_zero_signed_zero",
         .direction = {.x = -0.0, .y = -0.0},
         .expected = direction_angle{-direction_pi}},
    };
}

std::vector<direction_angle_row> make_direction_angle_axis_rows()
{
    return {
        {.name = "positive_over_positive_zero_signed_zero",
         .direction = {.x = 0.0, .y = 3.0},
         .expected = direction_angle{direction_half_pi}},
        {.name = "negative_over_positive_zero_signed_zero",
         .direction = {.x = 0.0, .y = -3.0},
         .expected = direction_angle{-direction_half_pi}},
        {.name = "positive_over_negative_zero_signed_zero",
         .direction = {.x = -0.0, .y = 3.0},
         .expected = direction_angle{direction_half_pi}},
        {.name = "negative_over_negative_zero_signed_zero",
         .direction = {.x = -0.0, .y = -3.0},
         .expected = direction_angle{-direction_half_pi}},
    };
}

std::vector<direction_angle_row> make_direction_angle_infinity_rows()
{
    return {
        {.name = "finite_over_positive_infinity_signed_zero",
         .direction = {.x = infinity, .y = 3.0},
         .expected = direction_angle{0.0}},
        {.name = "negative_over_positive_infinity_signed_zero",
         .direction = {.x = infinity, .y = -3.0},
         .expected = direction_angle{-0.0}},
        {.name = "finite_over_negative_infinity",
         .direction = {.x = -infinity, .y = 3.0},
         .expected = direction_angle{direction_pi}},
        {.name = "negative_over_negative_infinity",
         .direction = {.x = -infinity, .y = -3.0},
         .expected = direction_angle{-direction_pi}},
        {.name = "positive_zero_over_negative_infinity_signed_zero",
         .direction = {.x = -infinity, .y = 0.0},
         .expected = direction_angle{direction_pi}},
        {.name = "negative_zero_over_positive_infinity_signed_zero",
         .direction = {.x = infinity, .y = -0.0},
         .expected = direction_angle{-0.0}},
        {.name = "infinity_over_positive_infinity",
         .direction = {.x = infinity, .y = infinity},
         .expected = direction_angle{direction_quarter_pi}},
        {.name = "negative_infinity_over_positive_infinity",
         .direction = {.x = infinity, .y = -infinity},
         .expected = direction_angle{-direction_quarter_pi}},
        {.name = "infinity_over_negative_infinity",
         .direction = {.x = -infinity, .y = infinity},
         .expected = direction_angle{direction_three_quarter_pi}},
        {.name = "negative_infinity_over_negative_infinity",
         .direction = {.x = -infinity, .y = -infinity},
         .expected = direction_angle{-direction_three_quarter_pi}},
        {.name = "infinity_over_finite",
         .direction = {.x = 2.0, .y = infinity},
         .expected = direction_angle{direction_half_pi}},
        {.name = "negative_infinity_over_finite",
         .direction = {.x = 2.0, .y = -infinity},
         .expected = direction_angle{-direction_half_pi}},
        {.name = "infinity_over_negative_finite",
         .direction = {.x = -2.0, .y = infinity},
         .expected = direction_angle{direction_half_pi}},
    };
}

std::vector<direction_angle_row> make_direction_angle_nan_rows()
{
    return {
        {.name = "not_a_number_over_finite_nan",
         .direction = {.x = 2.0, .y = quiet_nan},
         .expected = direction_angle{quiet_nan}},
        {.name = "finite_over_not_a_number_nan",
         .direction = {.x = quiet_nan, .y = 2.0},
         .expected = direction_angle{quiet_nan}},
        {.name = "not_a_number_over_not_a_number_nan",
         .direction = {.x = quiet_nan, .y = quiet_nan},
         .expected = direction_angle{quiet_nan}},
        {.name = "infinity_over_not_a_number_nan",
         .direction = {.x = quiet_nan, .y = infinity},
         .expected = direction_angle{quiet_nan}},
        {.name = "not_a_number_over_infinity_nan",
         .direction = {.x = infinity, .y = quiet_nan},
         .expected = direction_angle{quiet_nan}},
        {.name = "not_a_number_over_one_nan",
         .direction = {.x = 1.0, .y = quiet_nan},
         .expected = direction_angle{quiet_nan}},
        {.name = "zero_over_not_a_number_nan",
         .direction = {.x = quiet_nan, .y = 0.0},
         .expected = direction_angle{quiet_nan}},
    };
}

std::vector<direction_angle_row> make_direction_angle_far_quotient_rows()
{
    return {
        {.name = "huge_quotient",
         .direction = {.x = 1e-300, .y = 1e300},
         .expected = direction_angle{direction_half_pi}},
        {.name = "huge_quotient_negative_y",
         .direction = {.x = 1e-300, .y = -1e300},
         .expected = direction_angle{-direction_half_pi}},
        {.name = "huge_quotient_negative_x",
         .direction = {.x = -1e-300, .y = 1e300},
         .expected = direction_angle{direction_half_pi}},
        {.name = "huge_quotient_negative_both",
         .direction = {.x = -1e-300, .y = -1e300},
         .expected = direction_angle{-direction_half_pi}},
        {.name = "tiny_quotient_positive_x_signed_zero",
         .direction = {.x = 1e300, .y = 1e-300},
         .expected = direction_angle{0.0}},
        {.name = "tiny_quotient_negative_y_signed_zero",
         .direction = {.x = 1e300, .y = -1e-300},
         .expected = direction_angle{-0.0}},
        {.name = "tiny_quotient_negative_x",
         .direction = {.x = -1e300, .y = 1e-300},
         .expected = direction_angle{direction_pi}},
        {.name = "tiny_quotient_negative_both",
         .direction = {.x = -1e300, .y = -1e-300},
         .expected = direction_angle{-direction_pi}},
    };
}

std::vector<direction_angle_row> make_direction_angle_reduction_rows()
{
    return {
        {.name = "x_one_negligible", .direction = {.x = 1.0, .y = 5e-324}, .expected = direction_angle{5e-324}},
        {.name = "x_one_series", .direction = {.x = 1.0, .y = 0.1}, .expected = direction_angle{0.09966865249116204}},
        {.name = "x_one_series_negative",
         .direction = {.x = 1.0, .y = -0.1},
         .expected = direction_angle{-0.09966865249116204}},
        {.name = "x_one_first_reduction",
         .direction = {.x = 1.0, .y = 0.5000000000000001},
         .expected = direction_angle{0.4636476090008062}},
        {.name = "x_one_second_reduction",
         .direction = {.x = 1.0, .y = 1.0},
         .expected = direction_angle{0.7853981633974483}},
        {.name = "x_one_third_reduction",
         .direction = {.x = 1.0, .y = 1.7000000000000002},
         .expected = direction_angle{1.039072259536091}},
        {.name = "x_one_third_reduction_negative",
         .direction = {.x = 1.0, .y = -2.0},
         .expected = direction_angle{-1.1071487177940904}},
        {.name = "x_one_fourth_reduction",
         .direction = {.x = 1.0, .y = 4.7},
         .expected = direction_angle{1.361156480920684}},
        {.name = "x_one_fourth_reduction_negative",
         .direction = {.x = 1.0, .y = -12.0},
         .expected = direction_angle{-1.4876550949064553}},
        {.name = "x_one_beyond_range",
         .direction = {.x = 1.0, .y = 1e+21},
         .expected = direction_angle{1.5707963267948966}},
        {.name = "x_one_beyond_range_negative",
         .direction = {.x = 1.0, .y = -1e+21},
         .expected = direction_angle{-1.5707963267948966}},
    };
}

std::vector<direction_angle_row> make_direction_angle_quotient_rows()
{
    return {
        {.name = "upper_right_first_reduction",
         .direction = {.x = 2.0, .y = 1.0},
         .expected = direction_angle{0.4636476090008061}},
        {.name = "upper_right_third_reduction",
         .direction = {.x = 0.3333333333333333, .y = 0.5000000000000001},
         .expected = direction_angle{0.9827937232473292}},
        {.name = "lower_right_fourth_reduction",
         .direction = {.x = 0.3333333333333333, .y = -1.0},
         .expected = direction_angle{-1.2490457723982544}},
        {.name = "upper_left_series",
         .direction = {.x = -0.3333333333333333, .y = 0.1},
         .expected = direction_angle{2.850135859111926}},
        {.name = "upper_left_second_reduction",
         .direction = {.x = -1.0, .y = 1.0},
         .expected = direction_angle{2.356194490192345}},
        {.name = "lower_left_second_reduction",
         .direction = {.x = -1.0, .y = -1.0},
         .expected = direction_angle{-2.356194490192345}},
        {.name = "lower_left_fourth_reduction",
         .direction = {.x = -0.1, .y = -0.3333333333333333},
         .expected = direction_angle{-1.862253121272764}},
    };
}
}
