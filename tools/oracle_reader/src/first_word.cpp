#include "first_word.h"

#include <string_view>

namespace skeleton_solver_oracle::detail
{
std::string_view get_first_word(std::string_view text)
{
    return text.substr(0, text.find(' '));
}
}
