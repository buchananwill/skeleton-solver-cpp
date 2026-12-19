#include "replay_source.h"

#include <skeleton_solver/strong_value.h>

#include <cstddef>
#include <fstream>
#include <ios>
#include <iostream>
#include <skeleton_solver_demo/scene.h>
#include <skeleton_solver_demo/source_failure.h>
#include <skeleton_solver_demo/svg.h>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace skeleton_solver_demo::detail
{
enum class exit_code { written = 0, unread_input = 1, usage = 2, unwritten_output = 3 };

using case_file_path = skeleton_solver::strong_value<struct case_file_path_tag, std::string>;
using svg_file_path = skeleton_solver::strong_value<struct svg_file_path_tag, std::string>;

[[nodiscard]] exit_code run_command(std::vector<std::string> const& arguments);
[[nodiscard]] exit_code draw_case(case_file_path const& input, svg_file_path const& output);
[[nodiscard]] bool did_write_picture(svg_file_path const& output, std::string_view picture);

inline constexpr std::size_t program_name_and_two_paths = 3;

exit_code run_command(std::vector<std::string> const& arguments)
{
    if (arguments.size() != program_name_and_two_paths)
    {
        std::cerr << "usage: skeleton_svg <case file> <svg file>\n";
        return exit_code::usage;
    }
    return draw_case(case_file_path{arguments[1]}, svg_file_path{arguments[2]});
}

exit_code draw_case(case_file_path const& input, svg_file_path const& output)
{
    std::variant<scene, source_failure> const read = read_replay_scene(input.value);
    if (std::holds_alternative<source_failure>(read))
    {
        std::cerr << std::get<source_failure>(read).message << '\n';
        return exit_code::unread_input;
    }
    if (!did_write_picture(output, draw_svg(std::get<scene>(read))))
    {
        std::cerr << output.value << ": not written\n";
        return exit_code::unwritten_output;
    }
    return exit_code::written;
}

bool did_write_picture(svg_file_path const& output, std::string_view picture)
{
    std::ofstream file{output.value, std::ios::binary};
    file << picture;
    file.close();
    return !file.fail();
}
}

int main(int argc, char** argv)
{
    std::vector<std::string> const arguments(argv, argv + argc);
    return static_cast<int>(skeleton_solver_demo::detail::run_command(arguments));
}
