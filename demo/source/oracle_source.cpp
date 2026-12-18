#include "source.h"

#include <skeleton_solver/vector2.h>

#include <algorithm>
#include <iterator>
#include <skeleton_solver_demo/scene.h>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/read_fault.h>
#include <skeleton_solver_oracle/read_result.h>
#include <skeleton_solver_oracle/read_text.h>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver_demo
{
namespace detail
{
[[nodiscard]] source_failure describe_failure(std::string const& path, skeleton_solver_oracle::read_failure failure);
}

std::variant<scene, source_failure> read_scene(std::string const& path)
{
    skeleton_solver_oracle::read_result<std::string> const text = skeleton_solver_oracle::read_text(path);
    if (std::holds_alternative<skeleton_solver_oracle::read_failure>(text))
    {
        return detail::describe_failure(path, std::get<skeleton_solver_oracle::read_failure>(text));
    }
    skeleton_solver_oracle::read_result<skeleton_solver_oracle::case_record> record =
        skeleton_solver_oracle::read_case(std::get<std::string>(text));
    if (std::holds_alternative<skeleton_solver_oracle::read_failure>(record))
    {
        return detail::describe_failure(path, std::get<skeleton_solver_oracle::read_failure>(record));
    }
    auto& read = std::get<skeleton_solver_oracle::case_record>(record);
    std::vector<std::vector<skeleton_solver::vector2>> loops;
    std::ranges::transform(read.input.loops, std::back_inserter(loops),
                           [](skeleton_solver_oracle::case_loop const& loop) { return loop.vertices; });
    return scene{.loops = std::move(loops), .outcome = std::move(read.outcome)};
}

namespace detail
{
source_failure describe_failure(std::string const& path, skeleton_solver_oracle::read_failure failure)
{
    std::string message = path + ":" + std::to_string(failure.line) + ": ";
    message += skeleton_solver_oracle::spell(failure.fault);
    return source_failure{.message = std::move(message)};
}
}
}
