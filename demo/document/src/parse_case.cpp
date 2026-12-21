#include "input_failure.h"
#include "parse_case_text.h"

#include <skeleton_solver_demo/input_file.h>
#include <skeleton_solver_demo/source_failure.h>
#include <string_view>
#include <utility>
#include <variant>

namespace skeleton_solver_demo
{
std::variant<parsed_case, source_failure> parse_case(std::string_view text)
{
    std::variant<parsed_case, detail::input_failure> parsed = detail::parse_case_text(text);
    if (std::holds_alternative<detail::input_failure>(parsed))
    {
        return detail::make_source_failure(std::get<detail::input_failure>(parsed));
    }
    return std::get<parsed_case>(std::move(parsed));
}
}
