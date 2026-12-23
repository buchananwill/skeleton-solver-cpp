#include "replay_source.h"
#include "sdl_host.h"
#include "viewer_state.h"

#include <cstddef>
#include <iostream>
#include <skeleton_solver_demo/opened_input.h>
#include <skeleton_solver_demo/source_failure.h>
#include <skeleton_solver_oracle/index_entry.h>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_demo::detail
{
enum class viewer_exit_code { closed = 0, unread_input = 1, usage = 2, no_window = 3 };

inline constexpr std::size_t program_name_and_case_file = 2;

[[nodiscard]] viewer_exit_code run_command(std::vector<std::string> const& arguments);
[[nodiscard]] std::variant<opened_input, source_failure> open_start(std::vector<std::string> const& arguments);
[[nodiscard]] viewer_exit_code show_window(viewer_state& state);
void run_frames(sdl_host& host, viewer_state& state);

viewer_exit_code run_command(std::vector<std::string> const& arguments)
{
    if (arguments.size() > program_name_and_case_file)
    {
        std::cerr << "usage: skeleton_viewer [case file]\n";
        return viewer_exit_code::usage;
    }
    std::variant<opened_input, source_failure> start = open_start(arguments);
    if (std::holds_alternative<source_failure>(start))
    {
        std::cerr << std::get<source_failure>(start).message << '\n';
        return viewer_exit_code::unread_input;
    }
    auto const& opened = std::get<opened_input>(start);
    // Made ahead of the window, so that its worker starts before SDL is initialised (viewer 32).
    viewer_state state =
        make_viewer_state(opened.shown, opened.kind, read_replay_list(SKELETON_SOLVER_ORACLE_DIRECTORY));
    return show_window(state);
}

std::variant<opened_input, source_failure> open_start(std::vector<std::string> const& arguments)
{
    if (arguments.size() < program_name_and_case_file)
    {
        return make_starting_opened();
    }
    return open_input(arguments[1], skeleton_solver_oracle::case_roster::none);
}

viewer_exit_code show_window(viewer_state& state)
{
    std::variant<sdl_host, source_failure> opened = open_host(renderer_choice::preferred);
    if (std::holds_alternative<source_failure>(opened))
    {
        std::cerr << std::get<source_failure>(opened).message << '\n';
        return viewer_exit_code::no_window;
    }
    run_frames(std::get<sdl_host>(opened), state);
    return viewer_exit_code::closed;
}

void run_frames(sdl_host& host, viewer_state& state)
{
    window_status status = window_status::open;
    while (status == window_status::open)
    {
        status = run_frame(host, state);
    }
}
}

int main(int argc, char** argv)
{
    std::vector<std::string> const arguments(argv, argv + argc);
    return static_cast<int>(skeleton_solver_demo::detail::run_command(arguments));
}
