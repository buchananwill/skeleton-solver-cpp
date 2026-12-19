#include "case_body.h"
#include "input_failure.h"
#include "input_records.h"
#include "parse_case_text.h"
#include "record_cursor.h"

#include <optional>
#include <skeleton_solver_demo/input_file.h>
#include <skeleton_solver_demo/solve_input.h>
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

namespace detail
{
std::variant<parsed_case, input_failure> parse_case_text(std::string_view text)
{
    std::variant<case_body, input_failure> found = find_case_body(text);
    if (std::holds_alternative<input_failure>(found))
    {
        return std::get<input_failure>(found);
    }
    auto& body = std::get<case_body>(found);
    record_cursor cursor{std::move(body.records)};
    solve_input input = read_solve_input(cursor);
    if (std::optional<input_failure> const failure = cursor.finish())
    {
        return *failure;
    }
    return parsed_case{.input = std::move(input), .ending = body.ending};
}
}
}
