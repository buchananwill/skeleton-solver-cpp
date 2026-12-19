#include "case_body.h"
#include "input_failure.h"
#include "input_records.h"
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
    std::variant<detail::case_body, detail::input_failure> found = detail::find_case_body(text);
    if (std::holds_alternative<detail::input_failure>(found))
    {
        return detail::make_source_failure(std::get<detail::input_failure>(found));
    }
    auto& body = std::get<detail::case_body>(found);
    detail::record_cursor cursor{std::move(body.records)};
    solve_input input = detail::read_solve_input(cursor);
    if (std::optional<detail::input_failure> const failure = cursor.finish())
    {
        return detail::make_source_failure(*failure);
    }
    return parsed_case{.input = std::move(input), .ending = body.ending};
}
}
