#include "source.h"

#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/vector2.h>

#include <algorithm>
#include <iterator>
#include <skeleton_solver_demo/input_file.h>
#include <skeleton_solver_demo/scene.h>
#include <skeleton_solver_demo/solve_input.h>
#include <skeleton_solver_demo/solve_stepped.h>
#include <skeleton_solver_demo/source_failure.h>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver_demo
{
std::variant<scene, source_failure> read_scene(std::string const& path)
{
    std::variant<parsed_case, source_failure> read = read_case_file(path);
    if (std::holds_alternative<source_failure>(read))
    {
        return std::get<source_failure>(std::move(read));
    }
    solve_input const& input = std::get<parsed_case>(read).input;
    std::vector<std::vector<skeleton_solver::vector2>> loops;
    std::ranges::transform(input.loops, std::back_inserter(loops), &input_loop::vertices);
    return scene{.loops = std::move(loops), .outcome = solve_stepped(input)};
}
}
