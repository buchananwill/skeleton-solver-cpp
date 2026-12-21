#include "fp_guard.h"

#include "direction_angle.h"

#include "fusion_probe_definition.h"
#include "geometry_fusion_probe.h"
#include "number_semantics.h"
#include "skeleton_solver/strong_value.h"
#include "skeleton_solver/vector2.h"
#include "tolerance_constants.h"

#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>

// A port of V8 13.6.233.10's v8::base::ieee754::atan2 and atan (src/base/ieee754.cc), which are fdlibm's: see
// THIRD_PARTY_NOTICES.md.
namespace skeleton_solver::detail
{
inline constexpr int atan2_high_word_shift = 32;
inline constexpr int atan2_high_exponent_shift = 20;
inline constexpr std::int32_t atan2_magnitude_mask = 0x7fffffff;
inline constexpr std::int32_t atan2_infinity_word = 0x7ff00000;
inline constexpr std::int32_t atan2_one_word = 0x3ff00000;
inline constexpr std::int32_t atan2_quotient_exponent_limit = 60;
// `atan2_tiny` and `atan_huge` change no bit of any result, and stay so that each expression reads as fdlibm's does.
inline constexpr double atan2_tiny = 1.0e-300;
inline constexpr double atan2_pi_o_4 = 7.8539816339744827900E-01;
inline constexpr double atan2_pi_o_2 = 1.5707963267948965580E+00;
inline constexpr double atan2_pi_lo = 1.2246467991473531772E-16;

inline constexpr std::int32_t atan_two_pow_66_word = 0x44100000;
inline constexpr std::int32_t atan_seven_sixteenths_word = 0x3fdc0000;
inline constexpr std::int32_t atan_two_pow_minus_27_word = 0x3e400000;
inline constexpr std::int32_t atan_eleven_sixteenths_word = 0x3fe60000;
inline constexpr std::int32_t atan_nineteen_sixteenths_word = 0x3ff30000;
inline constexpr std::int32_t atan_thirty_nine_sixteenths_word = 0x40038000;
inline constexpr double atan_huge = 1.0e300;
inline constexpr std::array<double, 4> atan_high{
    4.63647609000806093515e-01,
    7.85398163397448278999e-01,
    9.82793723247329054082e-01,
    1.57079632679489655800e+00,
};
inline constexpr std::array<double, 4> atan_low{
    2.26987774529616870924e-17,
    3.06161699786838301793e-17,
    1.39033110312309984516e-17,
    6.12323399573676603587e-17,
};
inline constexpr std::array<double, 11> atan_coefficients{
    3.33333333333329318027e-01, -1.99999999998764832476e-01, 1.42857142725034663711e-01, -1.11111104054623557880e-01,
    9.09088713343650656196e-02, -7.69187620504482999495e-02, 6.66107313738753120669e-02, -5.83357013379057348645e-02,
    4.97687799461593236017e-02, -3.65315727442169155270e-02, 1.62858201153657823623e-02,
};

struct double_words
{
    std::int32_t high;
    std::uint32_t low;
};

// The signs of a direction's x and y, named for y pointing up.
enum class direction_quadrant { upper_right, lower_right, upper_left, lower_left };

using exponent_gap = strong_value<struct exponent_gap_tag, std::int32_t>;

struct atan_reduction
{
    double argument;
    std::size_t piece;
};

SKELETON_SOLVER_DEFINE_FUSION_PROBE(direction_angle_avoids_fusion)

[[nodiscard]] double_words split_double(double value);
[[nodiscard]] bool is_sign_set(double value);
[[nodiscard]] std::int32_t get_high_magnitude(double_words words);
[[nodiscard]] bool is_zero_magnitude(double_words words);
[[nodiscard]] double compute_fdlibm_atan(double x);
[[nodiscard]] double compute_atan_beyond_range(double x);
[[nodiscard]] atan_reduction reduce_atan_argument(double size, std::int32_t magnitude);
[[nodiscard]] double evaluate_atan_series(double x);
[[nodiscard]] double compute_fdlibm_atan2(vector2 direction);
[[nodiscard]] direction_quadrant find_quadrant(vector2 direction);
[[nodiscard]] double compute_atan2_along_x_axis(direction_quadrant placed);
[[nodiscard]] double compute_atan2_on_axis(double y);
[[nodiscard]] double compute_atan2_of_infinities(direction_quadrant placed);
[[nodiscard]] double compute_atan2_by_quotient(direction_quadrant placed, exponent_gap gap, vector2 direction);
[[nodiscard]] double place_in_quadrant(direction_quadrant placed, double angle);

direction_angle compute_direction_angle(vector2 direction)
{
    return direction_angle{compute_fdlibm_atan2(direction)};
}

double_words split_double(double value)
{
    auto const bits = std::bit_cast<std::uint64_t>(value);
    auto const high = std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(bits >> atan2_high_word_shift));
    return {.high = high, .low = static_cast<std::uint32_t>(bits)};
}

bool is_sign_set(double value)
{
    return split_double(value).high < 0;
}

std::int32_t get_high_magnitude(double_words words)
{
    return words.high & atan2_magnitude_mask;
}

bool is_zero_magnitude(double_words words)
{
    return (static_cast<std::uint32_t>(get_high_magnitude(words)) | words.low) == 0;
}

double compute_fdlibm_atan(double x)
{
    std::int32_t const magnitude = get_high_magnitude(split_double(x));
    if (magnitude >= atan_two_pow_66_word)
    {
        return compute_atan_beyond_range(x);
    }
    if (magnitude < atan_seven_sixteenths_word)
    {
        bool const is_negligible = magnitude < atan_two_pow_minus_27_word && atan_huge + x > 1.0;
        if (is_negligible)
        {
            return x;
        }
        return x - x * evaluate_atan_series(x);
    }
    atan_reduction const reduced = reduce_atan_argument(std::fabs(x), magnitude);
    double const series = evaluate_atan_series(reduced.argument);
    double const angle =
        atan_high[reduced.piece] - ((reduced.argument * series - atan_low[reduced.piece]) - reduced.argument);
    return is_sign_set(x) ? -angle : angle;
}

double compute_atan_beyond_range(double x)
{
    if (is_nan(x))
    {
        return x + x;
    }
    if (is_sign_set(x))
    {
        return -atan_high.back() - atan_low.back();
    }
    return atan_high.back() + atan_low.back();
}

atan_reduction reduce_atan_argument(double size, std::int32_t magnitude)
{
    if (magnitude < atan_nineteen_sixteenths_word)
    {
        if (magnitude < atan_eleven_sixteenths_word)
        {
            return {.argument = (2.0 * size - 1.0) / (2.0 + size), .piece = 0};
        }
        return {.argument = (size - 1.0) / (size + 1.0), .piece = 1};
    }
    if (magnitude < atan_thirty_nine_sixteenths_word)
    {
        return {.argument = (size - 1.5) / (1.0 + 1.5 * size), .piece = 2};
    }
    return {.argument = -1.0 / size, .piece = 3};
}

double evaluate_atan_series(double x)
{
    std::array<double, 11> const& a = atan_coefficients;
    double const square = x * x;
    double const fourth = square * square;
    double const odd =
        square * (a[0] + fourth * (a[2] + fourth * (a[4] + fourth * (a[6] + fourth * (a[8] + fourth * a[10])))));
    double const even = fourth * (a[1] + fourth * (a[3] + fourth * (a[5] + fourth * (a[7] + fourth * a[9]))));
    return odd + even;
}

double compute_fdlibm_atan2(vector2 direction)
{
    bool const either_is_nan = is_nan(direction.x) || is_nan(direction.y);
    if (either_is_nan)
    {
        return direction.x + direction.y;
    }
    double_words const x_words = split_double(direction.x);
    double_words const y_words = split_double(direction.y);
    bool const is_x_one = x_words.high == atan2_one_word && x_words.low == 0;
    if (is_x_one)
    {
        return compute_fdlibm_atan(direction.y);
    }
    direction_quadrant const placed = find_quadrant(direction);
    if (is_zero_magnitude(y_words))
    {
        return compute_atan2_along_x_axis(placed);
    }
    if (is_zero_magnitude(x_words))
    {
        return compute_atan2_on_axis(direction.y);
    }
    std::int32_t const x_magnitude = get_high_magnitude(x_words);
    std::int32_t const y_magnitude = get_high_magnitude(y_words);
    if (x_magnitude == atan2_infinity_word)
    {
        bool const is_y_infinite = y_magnitude == atan2_infinity_word;
        return is_y_infinite ? compute_atan2_of_infinities(placed) : compute_atan2_along_x_axis(placed);
    }
    if (y_magnitude == atan2_infinity_word)
    {
        return compute_atan2_on_axis(direction.y);
    }
    exponent_gap const gap{(y_magnitude - x_magnitude) >> atan2_high_exponent_shift};
    return compute_atan2_by_quotient(placed, gap, direction);
}

direction_quadrant find_quadrant(vector2 direction)
{
    if (is_sign_set(direction.x))
    {
        return is_sign_set(direction.y) ? direction_quadrant::lower_left : direction_quadrant::upper_left;
    }
    return is_sign_set(direction.y) ? direction_quadrant::lower_right : direction_quadrant::upper_right;
}

double compute_atan2_along_x_axis(direction_quadrant placed)
{
    switch (placed)
    {
    case direction_quadrant::upper_right:
        return 0.0;
    case direction_quadrant::lower_right:
        return -0.0;
    case direction_quadrant::upper_left:
        return pi + atan2_tiny;
    case direction_quadrant::lower_left:
        return -pi - atan2_tiny;
    }
    return 0.0;
}

double compute_atan2_on_axis(double y)
{
    return is_sign_set(y) ? -atan2_pi_o_2 - atan2_tiny : atan2_pi_o_2 + atan2_tiny;
}

double compute_atan2_of_infinities(direction_quadrant placed)
{
    switch (placed)
    {
    case direction_quadrant::upper_right:
        return atan2_pi_o_4 + atan2_tiny;
    case direction_quadrant::lower_right:
        return -atan2_pi_o_4 - atan2_tiny;
    case direction_quadrant::upper_left:
        return 3.0 * atan2_pi_o_4 + atan2_tiny;
    case direction_quadrant::lower_left:
        return -3.0 * atan2_pi_o_4 - atan2_tiny;
    }
    return 0.0;
}

double compute_atan2_by_quotient(direction_quadrant placed, exponent_gap gap, vector2 direction)
{
    if (gap.value > atan2_quotient_exponent_limit)
    {
        // The angle rounds to pi / 2 on either side of the y axis, so x's sign is dropped, as `m &= 1` does (SSC.F110).
        direction_quadrant const by_y_alone =
            is_sign_set(direction.y) ? direction_quadrant::lower_right : direction_quadrant::upper_right;
        return place_in_quadrant(by_y_alone, atan2_pi_o_2 + 0.5 * atan2_pi_lo);
    }
    bool const is_far_left = is_sign_set(direction.x) && gap.value < -atan2_quotient_exponent_limit;
    if (is_far_left)
    {
        return place_in_quadrant(placed, 0.0);
    }
    return place_in_quadrant(placed, compute_fdlibm_atan(std::fabs(direction.y / direction.x)));
}

double place_in_quadrant(direction_quadrant placed, double angle)
{
    switch (placed)
    {
    case direction_quadrant::upper_right:
        return angle;
    case direction_quadrant::lower_right:
        return -angle;
    case direction_quadrant::upper_left:
        return pi - (angle - atan2_pi_lo);
    case direction_quadrant::lower_left:
        return (angle - atan2_pi_lo) - pi;
    }
    return angle;
}
}

#include "fp_guard_end.h"
