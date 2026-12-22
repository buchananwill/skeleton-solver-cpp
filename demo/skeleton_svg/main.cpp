#include "replay_source.h"

#include <skeleton_solver/strong_value.h>

#include <cstddef>
#include <iostream>
#include <skeleton_solver_demo/scene.h>
#include <skeleton_solver_demo/source_failure.h>
#include <skeleton_solver_demo/svg.h>
#include <skeleton_solver_demo/text_file.h>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_demo::detail
{
enum class svg_exit_code { written = 0, unread_input = 1, usage = 2, unwritten_output = 3 };

using case_file_path = skeleton_solver::strong_value<struct case_file_path_tag, std::string>;

[[nodiscard]] svg_exit_code run_command(std::vector<std::string> const& arguments);
[[nodiscard]] svg_exit_code draw_case(case_file_path const& input, file_path const& output);

inline constexpr std::size_t program_name_and_two_paths = 3;

svg_exit_code run_command(std::vector<std::string> const& arguments)
{
    if (arguments.size() != program_name_and_two_paths)
    {
        std::cerr << "usage: skeleton_svg <case file> <svg file>\n";
        return svg_exit_code::usage;
    }
    return draw_case(case_file_path{arguments[1]}, file_path{arguments[2]});
}

svg_exit_code draw_case(case_file_path const& input, file_path const& output)
{
    std::variant<scene, source_failure> const read = read_replay_scene(input.value);
    if (std::holds_alternative<source_failure>(read))
    {
        std::cerr << std::get<source_failure>(read).message << '\n';
        return svg_exit_code::unread_input;
    }
    if (!did_write_text(output, draw_svg(std::get<scene>(read))))
    {
        std::cerr << output.value << ": not written\n";
        return svg_exit_code::unwritten_output;
    }
    return svg_exit_code::written;
}
}

int main(int argc, char** argv)
{
    std::vector<std::string> const arguments(argv, argv + argc);
    return static_cast<int>(skeleton_solver_demo::detail::run_command(arguments));
}
