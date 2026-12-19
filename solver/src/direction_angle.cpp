#include "fp_guard.h"

#include "direction_angle.h"

#include "fusion_probe_definition.h"
#include "geometry_fusion_probe.h"
#include "tolerance_constants.h"

#include <skeleton_solver/vector2.h>

#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>

// A port of V8 13.6.233.10's v8::base::ieee754::atan2 and atan (src/base/ieee754.cc), which are fdlibm's: see
// THIRD_PARTY_NOTICES.md.
namespace skeleton_solver::detail
{
inline constexpr std::int32_t atan2_infinity_word = 0x7ff00000;
inline constexpr std::int32_t atan2_one_word = 0x3ff00000;
inline constexpr std::int32_t atan2_quotient_exponent_limit = 60;
inline constexpr double atan2_tiny = 1.0e-300;
inline constexpr double atan2_zero = 0.0;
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
    std::int32_t magnitude;
    std::uint32_t low;
};

struct atan_reduction
{
    double argument;
    std::size_t piece;
};

SKELETON_SOLVER_DEFINE_FUSION_PROBE(direction_angle_avoids_fusion)

[[nodiscard]] double_words split_double(double value);
[[nodiscard]] bool is_not_a_number(double_words words);
[[nodiscard]] bool is_zero_magnitude(double_words words);
[[nodiscard]] double compute_fdlibm_atan(double x);
[[nodiscard]] double compute_atan_beyond_range(double x, double_words words);
[[nodiscard]] atan_reduction reduce_atan_argument(double size, std::int32_t magnitude);
[[nodiscard]] double evaluate_atan_series(double x);
[[nodiscard]] double compute_fdlibm_atan2(double y, double x);
[[nodiscard]] double compute_atan2_of_zero_y(int quadrant, double y);
[[nodiscard]] double compute_atan2_on_axis(double y);
[[nodiscard]] double compute_atan2_of_infinities(int quadrant);
[[nodiscard]] double compute_atan2_to_infinite_x(int quadrant);
[[nodiscard]] double compute_atan2_by_quotient(int quadrant, std::int32_t exponent_gap, double y, double x);
[[nodiscard]] double place_in_quadrant(int quadrant, double angle);

direction_angle compute_direction_angle(vector2 direction)
{
    return direction_angle{compute_fdlibm_atan2(direction.y, direction.x)};
}

double_words split_double(double value)
{
    auto const bits = std::bit_cast<std::uint64_t>(value);
    auto const high = std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(bits >> 32));
    return {.high = high, .magnitude = high & 0x7fffffff, .low = static_cast<std::uint32_t>(bits & 0xffffffffU)};
}

bool is_not_a_number(double_words words)
{
    std::uint32_t const low_is_set = (words.low | (0U - words.low)) >> 31;
    return (static_cast<std::uint32_t>(words.magnitude) | low_is_set) > static_cast<std::uint32_t>(atan2_infinity_word);
}

bool is_zero_magnitude(double_words words)
{
    return (static_cast<std::uint32_t>(words.magnitude) | words.low) == 0;
}

double compute_fdlibm_atan(double x)
{
    double_words const words = split_double(x);
    if (words.magnitude >= atan_two_pow_66_word)
    {
        return compute_atan_beyond_range(x, words);
    }
    if (words.magnitude < atan_seven_sixteenths_word)
    {
        bool const is_negligible = words.magnitude < atan_two_pow_minus_27_word && atan_huge + x > 1.0;
        if (is_negligible)
        {
            return x;
        }
        return x - x * evaluate_atan_series(x);
    }
    atan_reduction const reduced = reduce_atan_argument(std::fabs(x), words.magnitude);
    double const series = evaluate_atan_series(reduced.argument);
    double const angle =
        atan_high[reduced.piece] - ((reduced.argument * series - atan_low[reduced.piece]) - reduced.argument);
    return words.high < 0 ? -angle : angle;
}

double compute_atan_beyond_range(double x, double_words words)
{
    if (is_not_a_number(words))
    {
        return x + x;
    }
    if (words.high > 0)
    {
        return atan_high.back() + atan_low.back();
    }
    return -atan_high.back() - atan_low.back();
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
    auto const& a = atan_coefficients;
    double const square = x * x;
    double const fourth = square * square;
    double const odd =
        square * (a[0] + fourth * (a[2] + fourth * (a[4] + fourth * (a[6] + fourth * (a[8] + fourth * a[10])))));
    double const even = fourth * (a[1] + fourth * (a[3] + fourth * (a[5] + fourth * (a[7] + fourth * a[9]))));
    return odd + even;
}

double compute_fdlibm_atan2(double y, double x)
{
    double_words const x_words = split_double(x);
    double_words const y_words = split_double(y);
    if (is_not_a_number(x_words) || is_not_a_number(y_words))
    {
        return x + y;
    }
    if (x_words.high == atan2_one_word && x_words.low == 0)
    {
        return compute_fdlibm_atan(y);
    }
    int const quadrant = ((y_words.high >> 31) & 1) | ((x_words.high >> 30) & 2);
    if (is_zero_magnitude(y_words))
    {
        return compute_atan2_of_zero_y(quadrant, y);
    }
    if (is_zero_magnitude(x_words))
    {
        return compute_atan2_on_axis(y);
    }
    if (x_words.magnitude == atan2_infinity_word)
    {
        bool const is_y_infinite = y_words.magnitude == atan2_infinity_word;
        return is_y_infinite ? compute_atan2_of_infinities(quadrant) : compute_atan2_to_infinite_x(quadrant);
    }
    if (y_words.magnitude == atan2_infinity_word)
    {
        return compute_atan2_on_axis(y);
    }
    std::int32_t const exponent_gap = (y_words.magnitude - x_words.magnitude) >> 20;
    return compute_atan2_by_quotient(quadrant, exponent_gap, y, x);
}

double compute_atan2_of_zero_y(int quadrant, double y)
{
    switch (quadrant)
    {
    case 0:
    case 1:
        return y;
    case 2:
        return pi + atan2_tiny;
    default:
        return -pi - atan2_tiny;
    }
}

double compute_atan2_on_axis(double y)
{
    return std::signbit(y) ? -atan2_pi_o_2 - atan2_tiny : atan2_pi_o_2 + atan2_tiny;
}

double compute_atan2_of_infinities(int quadrant)
{
    switch (quadrant)
    {
    case 0:
        return atan2_pi_o_4 + atan2_tiny;
    case 1:
        return -atan2_pi_o_4 - atan2_tiny;
    case 2:
        return 3.0 * atan2_pi_o_4 + atan2_tiny;
    default:
        return -3.0 * atan2_pi_o_4 - atan2_tiny;
    }
}

double compute_atan2_to_infinite_x(int quadrant)
{
    switch (quadrant)
    {
    case 0:
        return atan2_zero;
    case 1:
        return -atan2_zero;
    case 2:
        return pi + atan2_tiny;
    default:
        return -pi - atan2_tiny;
    }
}

double compute_atan2_by_quotient(int quadrant, std::int32_t exponent_gap, double y, double x)
{
    if (exponent_gap > atan2_quotient_exponent_limit)
    {
        return place_in_quadrant(quadrant & 1, atan2_pi_o_2 + 0.5 * atan2_pi_lo);
    }
    if (std::signbit(x) && exponent_gap < -atan2_quotient_exponent_limit)
    {
        return place_in_quadrant(quadrant, 0.0);
    }
    return place_in_quadrant(quadrant, compute_fdlibm_atan(std::fabs(y / x)));
}

double place_in_quadrant(int quadrant, double angle)
{
    switch (quadrant)
    {
    case 0:
        return angle;
    case 1:
        return -angle;
    case 2:
        return pi - (angle - atan2_pi_lo);
    default:
        return (angle - atan2_pi_lo) - pi;
    }
}
}

#include "fp_guard_end.h"
