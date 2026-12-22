#include "canvas_checks.h"

#include "canvas_parts.h"
#include "panels.h"
#include "sdl_host.h"
#include "viewer_layout.h"
#include "viewer_state.h"

#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/strong_value.h>
#include <skeleton_solver/vector2.h>

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_mouse.h>
#include <SDL3/SDL_video.h>
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <imgui.h>
#include <optional>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/edit.h>
#include <skeleton_solver_demo/element_class.h>
#include <skeleton_solver_demo/element_colour.h>
#include <skeleton_solver_demo/page_colour.h>
#include <skeleton_solver_demo/pointer.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/solve_input.h>
#include <skeleton_solver_demo/source_failure.h>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::vector2;
using skeleton_solver_demo::canvas_point;
using skeleton_solver_demo::canvas_view;
using skeleton_solver_demo::element_colour;
using skeleton_solver_demo::sdl_host;
using skeleton_solver_demo::session;
using skeleton_solver_demo::source_failure;
using skeleton_solver_demo::viewer_state;
using skeleton_solver_demo::detail::window_position;

struct stated_colour
{
    std::string_view name;
    element_colour colour;
};

// How far the pointer moves while pressed, in Dear ImGui's whole units.
using pointer_travel = skeleton_solver::strong_value<struct pointer_travel_tag, canvas_point>;

struct drag_path
{
    window_position pressed;
    pointer_travel moved;
};

enum class button_change { pressed, released };

inline constexpr int frames_before_drag = 4;
inline constexpr canvas_point dragged_by{.x = 30, .y = 20}; // well past the threshold of three points

[[nodiscard]] std::vector<std::uint32_t> get_canvas_pixels(frame_image const& image, viewer_state const& state);
[[nodiscard]] std::size_t get_pixel_index(double coordinate, std::size_t count);
[[nodiscard]] std::optional<source_failure> draw_frame(sdl_host& host, viewer_state& state);
[[nodiscard]] std::optional<source_failure> push_motion(sdl_host& host, viewer_state& state, window_position at);
[[nodiscard]] std::optional<source_failure> push_button(sdl_host& host, viewer_state& state, window_position at,
                                                        button_change change);
[[nodiscard]] std::optional<source_failure> push_event(sdl_host& host, viewer_state& state, SDL_Event event);
[[nodiscard]] std::optional<source_failure> push_drag(sdl_host& host, viewer_state& state, drag_path path);
[[nodiscard]] std::optional<source_failure> find_failed_drag_of(sdl_host& host, viewer_state& state);
[[nodiscard]] std::optional<source_failure> find_wrong_commit(viewer_state& state, vector2 expected);

std::optional<source_failure> find_missing_canvas_colour(frame_image const& image, viewer_state const& state)
{
    std::array<stated_colour, 3> const colours{{
        {.name = "background", .colour = skeleton_solver_demo::background_colour},
        {.name = "region",
         .colour = skeleton_solver_demo::get_region_colour(skeleton_solver_demo::region_ground::plain)},
        {.name = "unresolved edge",
         .colour = skeleton_solver_demo::get_colour(skeleton_solver_demo::element_class::unresolved)},
    }};
    std::vector<std::uint32_t> const pixels = get_canvas_pixels(image, state);
    for (stated_colour const& stated : colours)
    {
        bool const is_held = std::ranges::any_of(
            pixels, [wanted = stated.colour.value](std::uint32_t pixel) { return (pixel & 0xffffffU) == wanted; });
        if (!is_held)
        {
            return source_failure{.message =
                                      "no pixel of the canvas has the colour of the " + std::string{stated.name}};
        }
    }
    return std::nullopt;
}

std::optional<source_failure> find_failed_drag(std::string const& case_file)
{
    std::variant<session, source_failure> opened = skeleton_solver_demo::open_session(case_file);
    if (std::holds_alternative<source_failure>(opened))
    {
        return std::get<source_failure>(opened);
    }
    viewer_state state = skeleton_solver_demo::make_viewer_state(
        std::get<session>(opened), skeleton_solver_demo::opening_kind::opened_case, skeleton_solver_demo::case_list{});
    std::variant<sdl_host, source_failure> opening =
        skeleton_solver_demo::open_host(skeleton_solver_demo::renderer_choice::software);
    if (std::holds_alternative<source_failure>(opening))
    {
        return std::get<source_failure>(opening);
    }
    return find_failed_drag_of(std::get<sdl_host>(opening), state);
}

// The frame's pixels that lie wholly inside the canvas, so that Dear ImGui's own colours cannot stand in for its.
std::vector<std::uint32_t> get_canvas_pixels(frame_image const& image, viewer_state const& state)
{
    if (image.width <= 0)
    {
        return {};
    }
    double const scale = skeleton_solver_demo::detail::get_style_scale().value;
    ImVec2 const per_unit = ImGui::GetIO().DisplayFramebufferScale;
    double const across = scale * per_unit.x;
    double const down = scale * per_unit.y;
    canvas_point const corner = state.origin.value;
    auto const width = static_cast<std::size_t>(image.width);
    std::size_t const rows = image.pixels.size() / width;
    std::size_t const left = get_pixel_index(std::ceil(corner.x * across), width);
    std::size_t const right = get_pixel_index(std::floor((corner.x + state.canvas.width.value) * across), width);
    std::size_t const top = get_pixel_index(std::ceil(corner.y * down), rows);
    std::size_t const bottom = get_pixel_index(std::floor((corner.y + state.canvas.height.value) * down), rows);
    std::vector<std::uint32_t> inside;
    for (std::size_t place = top * width; place < bottom * width; ++place)
    {
        std::size_t const column = place % width;
        if (column >= left && column < right)
        {
            inside.push_back(image.pixels[place]);
        }
    }
    return inside;
}

std::size_t get_pixel_index(double coordinate, std::size_t count)
{
    bool const is_positive = coordinate > 0;
    if (!is_positive)
    {
        return 0;
    }
    return coordinate < static_cast<double>(count) ? static_cast<std::size_t>(coordinate) : count;
}

std::optional<source_failure> draw_frame(sdl_host& host, viewer_state& state)
{
    if (skeleton_solver_demo::poll_events(host) != skeleton_solver_demo::window_status::open)
    {
        return source_failure{.message = "the window closed while frames were drawn"};
    }
    skeleton_solver_demo::render_frame(host, state);
    return std::nullopt;
}

std::optional<source_failure> push_event(sdl_host& host, viewer_state& state, SDL_Event event)
{
    if (!SDL_PushEvent(&event))
    {
        return source_failure{.message = "an event was not pushed"};
    }
    return draw_frame(host, state);
}

std::optional<source_failure> push_motion(sdl_host& host, viewer_state& state, window_position at)
{
    SDL_Event event{};
    event.type = SDL_EVENT_MOUSE_MOTION;
    event.motion.windowID = SDL_GetWindowID(host.window.get());
    event.motion.x = static_cast<float>(at.value.x);
    event.motion.y = static_cast<float>(at.value.y);
    return push_event(host, state, event);
}

std::optional<source_failure> push_button(sdl_host& host, viewer_state& state, window_position at, button_change change)
{
    SDL_Event event{};
    event.type = change == button_change::pressed ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
    event.button.windowID = SDL_GetWindowID(host.window.get());
    event.button.button = SDL_BUTTON_LEFT;
    event.button.down = change == button_change::pressed;
    event.button.clicks = 1;
    event.button.x = static_cast<float>(at.value.x);
    event.button.y = static_cast<float>(at.value.y);
    return push_event(host, state, event);
}

std::optional<source_failure> push_drag(sdl_host& host, viewer_state& state, drag_path path)
{
    if (std::optional<source_failure> failed = push_motion(host, state, path.pressed))
    {
        return failed;
    }
    if (std::optional<source_failure> failed = push_button(host, state, path.pressed, button_change::pressed))
    {
        return failed;
    }
    window_position const released{
        canvas_point{.x = path.pressed.value.x + path.moved.value.x, .y = path.pressed.value.y + path.moved.value.y}};
    if (std::optional<source_failure> failed = push_motion(host, state, released))
    {
        return failed;
    }
    if (std::optional<source_failure> failed = push_button(host, state, released, button_change::released))
    {
        return failed;
    }
    return draw_frame(host, state);
}

std::optional<source_failure> find_wrong_commit(viewer_state& state, vector2 expected)
{
    if (state.drag || state.current.preview)
    {
        return source_failure{.message = "the released drag is still in progress"};
    }
    vector2 const moved = skeleton_solver_demo::get_input(state.current).loops.front().vertices.front();
    bool const is_as_dragged = std::bit_cast<std::uint64_t>(moved.x) == std::bit_cast<std::uint64_t>(expected.x)
                               && std::bit_cast<std::uint64_t>(moved.y) == std::bit_cast<std::uint64_t>(expected.y);
    if (!is_as_dragged)
    {
        return source_failure{.message = "the dragged vertex is not at make_drag_edit's position"};
    }
    skeleton_solver_demo::undo_edit(state.current);
    if (!state.current.history.is_at_first_state())
    {
        return source_failure{.message = "the drag committed more than one state"};
    }
    return std::nullopt;
}

std::optional<source_failure> find_failed_drag_of(sdl_host& host, viewer_state& state)
{
    for (int frame = 0; frame < frames_before_drag; ++frame)
    {
        if (std::optional<source_failure> failed = draw_frame(host, state))
        {
            return failed;
        }
    }
    std::optional<canvas_view> const view = skeleton_solver_demo::detail::get_canvas_view(state);
    auto const& loops = skeleton_solver_demo::get_input(state.current).loops;
    if (!view || loops.empty() || loops.front().vertices.empty())
    {
        return source_failure{.message = "the case has no vertex on a framed canvas to drag"};
    }
    vector2 const from = loops.front().vertices.front();
    std::optional<canvas_point> const start = skeleton_solver_demo::map_to_canvas(*view, from);
    if (!start)
    {
        return source_failure{.message = "the case's first vertex cannot be mapped"};
    }
    // Dear ImGui floors the pointer's position, so whole units go in and are what the window reads back.
    skeleton_solver_demo::detail::display_scale const scale = skeleton_solver_demo::detail::get_style_scale();
    double const per_point = scale.value;
    canvas_point const corner = state.origin.value;
    window_position const pressed{canvas_point{.x = std::floor((corner.x + start->x) * per_point),
                                               .y = std::floor((corner.y + start->y) * per_point)}};
    pointer_travel const moved{
        canvas_point{.x = std::floor(dragged_by.x * per_point), .y = std::floor(dragged_by.y * per_point)}};
    window_position const released{
        canvas_point{.x = pressed.value.x + moved.value.x, .y = pressed.value.y + moved.value.y}};
    std::optional<skeleton_solver_demo::move_vertex> const expected = skeleton_solver_demo::make_drag_edit(
        skeleton_solver_demo::vertex_drag{
            .vertex = {.loop = skeleton_solver::loop_index{0}, .vertex = skeleton_solver::input_vertex_index{0}},
            .from = from,
            .pressed = skeleton_solver_demo::detail::get_canvas_point(pressed, state.origin, scale)},
        *view, skeleton_solver_demo::detail::get_canvas_point(released, state.origin, scale));
    if (!expected)
    {
        return source_failure{.message = "make_drag_edit gives no edit for the drag"};
    }
    if (std::optional<source_failure> failed = push_drag(host, state, {.pressed = pressed, .moved = moved}))
    {
        return failed;
    }
    return find_wrong_commit(state, expected->position);
}
}
