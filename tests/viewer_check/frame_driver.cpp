#include "frame_driver.h"

#include "canvas_mapping.h"
#include "sdl_host.h"
#include "viewer_state.h"

#include <skeleton_solver/input_refusal.h>

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_keycode.h>
#include <SDL3/SDL_video.h>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/live_solve.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/solve_input.h>
#include <skeleton_solver_demo/source_failure.h>
#include <string>
#include <utility>
#include <variant>

namespace skeleton_solver_tests::detail
{
using skeleton_solver_demo::sdl_host;
using skeleton_solver_demo::session;
using skeleton_solver_demo::source_failure;
using skeleton_solver_demo::detail::window_position;

inline constexpr std::chrono::seconds solve_deadline{60};

[[nodiscard]] std::optional<source_failure> find_unusable_outcome(session const& solved);
[[nodiscard]] std::optional<source_failure> push_event(case_window& window, SDL_Event event);
[[nodiscard]] std::optional<source_failure> push_key_event(case_window& window, key_press pressed,
                                                           button_change change);

case_window_result open_case_window(std::string const& case_file)
{
    std::variant<session, source_failure> opened = skeleton_solver_demo::open_session(case_file);
    if (std::holds_alternative<source_failure>(opened))
    {
        return std::get<source_failure>(opened);
    }
    // Made ahead of the host, so that its worker starts before SDL is initialised (viewer 32).
    skeleton_solver_demo::viewer_state state = skeleton_solver_demo::make_viewer_state(
        std::get<session>(opened), skeleton_solver_demo::opening_kind::opened_case, skeleton_solver_demo::case_list{});
    std::variant<sdl_host, source_failure> opening =
        skeleton_solver_demo::open_host(skeleton_solver_demo::renderer_choice::software);
    if (std::holds_alternative<source_failure>(opening))
    {
        return std::get<source_failure>(opening);
    }
    return case_window{
        .state = std::move(state),
        .host = std::get<sdl_host>(std::move(opening)),
    };
}

case_window_result open_solved_window(std::string const& case_file)
{
    case_window_result opened = open_case_window(case_file);
    if (std::holds_alternative<source_failure>(opened))
    {
        return opened;
    }
    if (std::optional<source_failure> failed = draw_solved_frames(std::get<case_window>(opened)))
    {
        return *failed;
    }
    return opened;
}

std::optional<source_failure> check_solved_window(std::string const& case_file, window_check& driven)
{
    case_window_result opened = open_solved_window(case_file);
    if (std::holds_alternative<source_failure>(opened))
    {
        return std::get<source_failure>(opened);
    }
    return driven(std::get<case_window>(opened));
}

std::optional<source_failure> draw_frame(case_window& window)
{
    if (skeleton_solver_demo::poll_events(window.host) != skeleton_solver_demo::window_status::open)
    {
        return source_failure{.message = "the window closed while frames were drawn"};
    }
    skeleton_solver_demo::render_frame(window.host, window.state);
    return std::nullopt;
}

std::optional<source_failure> draw_settled_frames(case_window& window)
{
    for (int frame = 0; frame < settling_frames; ++frame)
    {
        if (std::optional<source_failure> failed = draw_frame(window))
        {
            return failed;
        }
    }
    return std::nullopt;
}

std::optional<source_failure> draw_solved_frames(case_window& window)
{
    // A record shown in the solve's place is never solving, so the wait below would pass with no live solve.
    if (skeleton_solver_demo::get_shown_origin(window.state.current) != skeleton_solver_demo::shown_origin::solved)
    {
        return source_failure{.message = "the window does not show the solved origin"};
    }
    std::chrono::steady_clock::time_point const deadline = std::chrono::steady_clock::now() + solve_deadline;
    // A frame comes first, as only a drawn frame requests a solve, and each is presented so that none stays queued.
    do
    {
        if (std::chrono::steady_clock::now() >= deadline)
        {
            return source_failure{.message = "the shown input's solve was not current after "
                                             + std::to_string(solve_deadline.count()) + " s"};
        }
        if (std::optional<source_failure> failed = draw_frame(window))
        {
            return failed;
        }
        skeleton_solver_demo::present_frame(window.host);
    }
    while (skeleton_solver_demo::is_solving(window.state.current));
    if (std::optional<source_failure> unusable = find_unusable_outcome(window.state.current))
    {
        return unusable;
    }
    return draw_settled_frames(window);
}

std::optional<source_failure> find_unusable_outcome(session const& solved)
{
    skeleton_solver_demo::shown_outcome const outcome = skeleton_solver_demo::get_shown_outcome(solved);
    if (!outcome)
    {
        return source_failure{.message = "the current solve shows no outcome"};
    }
    bool const is_refused = std::holds_alternative<skeleton_solver::input_refusal>(outcome->get())
                            && std::get<skeleton_solver::input_refusal>(outcome->get()).kind
                                   == skeleton_solver::refusal_kind::unsupported_floating_point_environment;
    if (is_refused)
    {
        return source_failure{.message = "the worker refused its floating-point environment"};
    }
    return std::nullopt;
}

std::optional<source_failure> push_motion(case_window& window, window_position at)
{
    return push_event(window, SDL_Event{.motion = {.type = SDL_EVENT_MOUSE_MOTION,
                                                   .reserved = {},
                                                   .timestamp = {},
                                                   .windowID = SDL_GetWindowID(window.host.window.get()),
                                                   .which = {},
                                                   .state = {},
                                                   .x = static_cast<float>(at.x),
                                                   .y = static_cast<float>(at.y),
                                                   .xrel = {},
                                                   .yrel = {}}});
}

std::optional<source_failure> push_button(case_window& window, mouse_button button, button_change change)
{
    bool const is_down = change == button_change::pressed;
    return push_event(window,
                      SDL_Event{.button = {.type = is_down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP,
                                           .reserved = {},
                                           .timestamp = {},
                                           .windowID = SDL_GetWindowID(window.host.window.get()),
                                           .which = {},
                                           .button = static_cast<std::uint8_t>(button),
                                           .down = is_down,
                                           .clicks = 1,
                                           .padding = {},
                                           .x = {},
                                           .y = {}}});
}

std::optional<source_failure> push_click(case_window& window, window_position at)
{
    if (std::optional<source_failure> failed = push_motion(window, at))
    {
        return failed;
    }
    if (std::optional<source_failure> failed = push_button(window, mouse_button::left, button_change::pressed))
    {
        return failed;
    }
    return push_button(window, mouse_button::left, button_change::released);
}

std::size_t count_outline(skeleton_solver_demo::viewer_state const& state)
{
    skeleton_solver_demo::solve_input const& input = skeleton_solver_demo::get_input(state.current);
    return input.loops.empty() ? 0 : input.loops.front().vertices.size();
}

std::optional<source_failure> push_key(case_window& window, key_press pressed)
{
    if (std::optional<source_failure> failed = push_key_event(window, pressed, button_change::pressed))
    {
        return failed;
    }
    return push_key_event(window, pressed, button_change::released);
}

std::optional<source_failure> push_wheel(case_window& window)
{
    return push_event(window, SDL_Event{.wheel = {.type = SDL_EVENT_MOUSE_WHEEL,
                                                  .reserved = {},
                                                  .timestamp = {},
                                                  .windowID = SDL_GetWindowID(window.host.window.get()),
                                                  .which = {},
                                                  .x = {},
                                                  .y = 1,
                                                  .direction = {},
                                                  .mouse_x = {},
                                                  .mouse_y = {},
                                                  .integer_x = {},
                                                  .integer_y = {}}});
}

std::optional<source_failure> push_event(case_window& window, SDL_Event event)
{
    if (!SDL_PushEvent(&event))
    {
        return source_failure{.message = "an event was not pushed"};
    }
    return draw_frame(window);
}

std::optional<source_failure> push_key_event(case_window& window, key_press pressed, button_change change)
{
    bool const is_down = change == button_change::pressed;
    held_modifier const held = is_down ? pressed.held : held_modifier::none;
    return push_event(window, SDL_Event{.key = {.type = is_down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP,
                                                .reserved = {},
                                                .timestamp = {},
                                                .windowID = SDL_GetWindowID(window.host.window.get()),
                                                .which = {},
                                                .scancode = SDL_GetScancodeFromKey(pressed.key, nullptr),
                                                .key = pressed.key,
                                                .mod = static_cast<SDL_Keymod>(held),
                                                .raw = {},
                                                .down = is_down,
                                                .repeat = {}}});
}
}
