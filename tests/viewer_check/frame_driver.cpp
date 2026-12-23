#include "frame_driver.h"

#include "canvas_mapping.h"
#include "sdl_host.h"
#include "viewer_state.h"

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_keycode.h>
#include <SDL3/SDL_video.h>
#include <cstdint>
#include <optional>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/session.h>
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
    // The pixel checks read the record, which a case shows once it is switched to (demo 10).
    skeleton_solver_demo::show_origin(std::get<session>(opened), skeleton_solver_demo::shown_origin::recorded);
    std::variant<sdl_host, source_failure> opening =
        skeleton_solver_demo::open_host(skeleton_solver_demo::renderer_choice::software);
    if (std::holds_alternative<source_failure>(opening))
    {
        return std::get<source_failure>(opening);
    }
    return case_window{
        .state = skeleton_solver_demo::make_viewer_state(std::get<session>(opened),
                                                         skeleton_solver_demo::opening_kind::opened_case,
                                                         skeleton_solver_demo::case_list{}),
        .host = std::get<sdl_host>(std::move(opening)),
    };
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
