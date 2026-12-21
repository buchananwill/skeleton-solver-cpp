#include "count_field.h"

#include "number_grammar.h"

#include <optional>
#include <string_view>

namespace skeleton_solver_demo::detail
{
std::optional<int> parse_count(std::string_view text)
{
    std::string_view rest = text;
    bool const is_whole = did_consume_whole_without_leading_zero(rest) && rest.empty();
    if (!is_whole)
    {
        return std::nullopt;
    }
    return convert_text<int>(text);
}
}
