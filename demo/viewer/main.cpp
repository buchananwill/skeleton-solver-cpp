#include "replay_source.h"
#include "sdl_host.h"
#include "viewer_state.h"

#include <SDL3/SDL.h>
#include <cstddef>
#include <iostream>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/solve_input.h>
#include <skeleton_solver_demo/source_failure.h>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_demo::detail
{
enum class exit_code { closed = 0, unread_input = 1, usage = 2, no_window = 3 };

struct opened_session
{
    session shown;
    opening_kind kind{};
};

inline constexpr std::size_t program_name_and_case_file = 2;

[[nodiscard]] exit_code run_command(std::vector<std::string> const& arguments);
[[nodiscard]] std::variant<opened_session, source_failure> open_start(std::vector<std::string> const& arguments);
[[nodiscard]] exit_code show_window(viewer_state& state);
void run_frames(sdl_host& host, viewer_state& state);

exit_code run_command(std::vector<std::string> const& arguments)
{
    if (arguments.size() > program_name_and_case_file)
    {
        std::cerr << "usage: skeleton_viewer [case file]\n";
        return exit_code::usage;
    }
    std::variant<opened_session, source_failure> start = open_start(arguments);
    if (std::holds_alternative<source_failure>(start))
    {
        std::cerr << std::get<source_failure>(start).message << '\n';
        return exit_code::unread_input;
    }
    opened_session const& opened = std::get<opened_session>(start);
    viewer_state state = make_viewer_state(opened.shown, opened.kind);
    state.cases = read_replay_list(SKELETON_SOLVER_VIEWER_ORACLE_DIRECTORY);
    return show_window(state);
}

std::variant<opened_session, source_failure> open_start(std::vector<std::string> const& arguments)
{
    if (arguments.size() < program_name_and_case_file)
    {
        return opened_session{.shown = make_session(make_starting_input()), .kind = opening_kind::starting_input};
    }
    std::variant<session, source_failure> read = open_session(arguments[1]);
    if (std::holds_alternative<source_failure>(read))
    {
        return std::get<source_failure>(read);
    }
    return opened_session{.shown = std::get<session>(read), .kind = opening_kind::opened_case};
}

exit_code show_window(viewer_state& state)
{
    std::variant<sdl_host, source_failure> opened = open_host(renderer_choice::preferred);
    if (std::holds_alternative<source_failure>(opened))
    {
        std::cerr << std::get<source_failure>(opened).message << '\n';
        return exit_code::no_window;
    }
    run_frames(std::get<sdl_host>(opened), state);
    return exit_code::closed;
}

void run_frames(sdl_host& host, viewer_state& state)
{
    bool is_shown = false;
    while (poll_events(host) == window_status::open)
    {
        render_frame(host, state);
        present_frame(host);
        if (!is_shown)
        {
            SDL_ShowWindow(host.window.get());
            is_shown = true;
        }
    }
}
}

int main(int argc, char** argv)
{
    std::vector<std::string> const arguments(argv, argv + argc);
    return static_cast<int>(skeleton_solver_demo::detail::run_command(arguments));
}
