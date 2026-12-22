#include "result_names.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/vector2.h>

#include <array>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <skeleton_solver_oracle/diagnostic_names.h>
#include <skeleton_solver_oracle/value_comparison.h>
#include <string>
#include <string_view>
#include <vector>

namespace skeleton_solver_oracle::detail
{
inline constexpr std::size_t longest_number_text = 32;

difference_place name_field(difference_place const& place, std::string_view name)
{
    return difference_place{place.value.empty() ? std::string{name} : place.value + ' ' + std::string{name}};
}

// The same shortest-text writer as format_number in the demo's number_field.cpp, which a test holds equal.
std::string describe(double value)
{
    // The standard library's spellings of a value that is not finite differ between platforms.
    if (std::isnan(value))
    {
        return "nan";
    }
    if (std::isinf(value))
    {
        return value < 0.0 ? "-inf" : "inf";
    }
    std::array<char, longest_number_text> digits{};
    std::to_chars_result const written = std::to_chars(digits.data(), digits.data() + digits.size(), value);
    return std::string{digits.data(), written.ptr};
}

std::string describe(skeleton_solver::diagnostic_kind kind)
{
    return std::string{spell(kind)};
}

std::string describe(skeleton_solver::refusal_kind kind)
{
    return std::string{spell_named(refusal_names, kind)};
}

std::string describe(skeleton_solver::causality_oracle oracle)
{
    return std::string{spell_named(oracle_names, oracle)};
}

void record_difference(std::vector<std::string>& differences, difference_place const& place, std::string const& actual,
                       std::string const& expected)
{
    differences.push_back(place.value + ": actual " + actual + ", expected " + expected);
}

void compare_points(std::vector<std::string>& differences, difference_place const& place,
                    skeleton_solver::vector2 actual, skeleton_solver::vector2 expected)
{
    compare_value(differences, name_field(place, "x"), actual.x, expected.x);
    compare_value(differences, name_field(place, "y"), actual.y, expected.y);
}
}
