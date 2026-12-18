#include "number_text.h"

#include <array>
#include <charconv>
#include <cmath>
#include <string>
#include <string_view>

namespace skeleton_solver_demo::detail
{
void append_attribute(std::string& markup, std::string_view name, int value)
{
    markup += ' ';
    markup += name;
    markup += "=\"";
    markup += make_integer_text(value);
    markup += '"';
}

std::string make_magnitude_text(double value)
{
    // The library's spellings of a value that is not finite differ between platforms.
    if (std::isnan(value))
    {
        return "nan";
    }
    if (std::isinf(value))
    {
        return value < 0.0 ? "-inf" : "inf";
    }
    std::array<char, 32> digits{};
    std::to_chars_result const written =
        std::to_chars(digits.data(), digits.data() + digits.size(), value, std::chars_format::scientific);
    return std::string{digits.data(), written.ptr};
}
}
