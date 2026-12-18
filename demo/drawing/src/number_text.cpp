#include "number_text.h"

#include <charconv>
#include <cmath>
#include <string>

namespace skeleton_solver_demo::detail
{
std::string make_magnitude_text(double value)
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
    return make_digit_text(value, std::chars_format::scientific);
}
}
