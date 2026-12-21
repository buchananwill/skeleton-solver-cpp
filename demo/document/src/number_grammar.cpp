#include "number_grammar.h"

#include <cstddef>
#include <string_view>

namespace skeleton_solver_demo::detail
{
// Copies of the functions of the same names in the oracle reader's parse_token.cpp, as this library links core alone.
std::size_t consume_digits(std::string_view& text)
{
    std::size_t const end = text.find_first_not_of("0123456789");
    std::size_t const count = end == std::string_view::npos ? text.size() : end;
    text.remove_prefix(count);
    return count;
}

bool did_consume_whole_without_leading_zero(std::string_view& text)
{
    bool const has_leading_zero = text.starts_with('0');
    std::size_t const digits = consume_digits(text);
    return digits == 1 || (digits > 1 && !has_leading_zero);
}
}
