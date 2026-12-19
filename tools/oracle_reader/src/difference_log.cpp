#include "difference_log.h"

#include <array>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <string>
#include <string_view>

namespace skeleton_solver_oracle::detail
{
std::string name_field(std::string const& place, std::string_view name)
{
    return place.empty() ? std::string{name} : place + ' ' + std::string{name};
}

std::string name_element(std::string const& place, std::string_view kind, std::size_t at)
{
    return name_field(name_field(place, kind), std::to_string(at));
}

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
    std::array<char, 32> digits{};
    std::to_chars_result const written = std::to_chars(digits.data(), digits.data() + digits.size(), value);
    return std::string{digits.data(), written.ptr};
}

void record_difference(difference_log& log, std::string const& place, std::string const& actual,
                       std::string const& expected)
{
    log.lines.push_back(place + ": actual " + actual + ", expected " + expected);
}
}
