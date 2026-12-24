#include "canvas_checks.h"

#include "canvas_mapping.h"
#include "colour_channels.h"
#include "frame_driver.h"
#include "frame_image.h"
#include "style_scale.h"
#include "viewer_state.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/vector2.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <imgui.h>
#include <optional>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/canvas_look.h>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/edit.h>
#include <skeleton_solver_demo/element_class.h>
#include <skeleton_solver_demo/element_colour.h>
#include <skeleton_solver_demo/page_colour.h>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/source_failure.h>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver_demo::canvas_point;
using skeleton_solver_demo::canvas_stroke;
using skeleton_solver_demo::element_colour;
using skeleton_solver_demo::source_failure;
using skeleton_solver_demo::viewer_state;

struct stated_colour
{
    std::string_view name;
    element_colour colour;
};

// Far past anything a window of these checks could hold, and far short of a typed coordinate.
inline constexpr float farthest_vertex = 100'000;
inline constexpr double typed_coordinate = 1e300;
// Dear ImGui's anti-aliased fill holds its opaque vertices inside each corner by under one of its units.
inline constexpr double halo_corner_slack = 1;

[[nodiscard]] std::vector<std::uint32_t> get_canvas_pixels(frame_image const& image, viewer_state const& state);
[[nodiscard]] std::size_t get_pixel_index(double coordinate, std::size_t count);
[[nodiscard]] bool is_bounded(ImDrawList const& drawn);
[[nodiscard]] std::optional<source_failure> find_unbounded_vertex();
[[nodiscard]] std::array<canvas_point, 4> get_halo_corners(canvas_stroke stroke);
[[nodiscard]] bool has_halo_vertex_at(skeleton_solver_demo::detail::window_position corner);
[[nodiscard]] bool is_halo_drawn(canvas_stroke stroke, viewer_state const& state);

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
        std::uint32_t const opaque = 0xff000000U | stated.colour.value;
        if (std::ranges::find(pixels, opaque) == pixels.end())
        {
            return source_failure{.message =
                                      "no pixel of the canvas has the colour of the " + std::string{stated.name}};
        }
    }
    return std::nullopt;
}

std::optional<source_failure> find_unbounded_paint(std::string const& case_file)
{
    case_window_result opened = open_solved_window(case_file);
    if (std::holds_alternative<source_failure>(opened))
    {
        return std::get<source_failure>(opened);
    }
    auto& window = std::get<case_window>(opened);
    skeleton_solver_demo::make_edit(
        window.state.current, skeleton_solver_demo::move_vertex{
                                  .vertex = first_vertex,
                                  .position = skeleton_solver::vector2{.x = typed_coordinate, .y = typed_coordinate}});
    skeleton_solver_demo::select_element(window.state.current, first_vertex);
    window.state.labels = skeleton_solver_demo::id_labels::shown;
    if (std::optional<source_failure> failed = draw_solved_frames(window))
    {
        return failed;
    }
    return find_unbounded_vertex();
}

std::optional<source_failure> find_short_stroke_halo(std::string const& case_file)
{
    case_window_result opened = open_solved_window(case_file);
    if (std::holds_alternative<source_failure>(opened))
    {
        return std::get<source_failure>(opened);
    }
    auto& window = std::get<case_window>(opened);
    skeleton_solver_demo::select_element(window.state.current,
                                         skeleton_solver_demo::loop_edge{.loop = skeleton_solver::loop_index{0},
                                                                         .edge = skeleton_solver::input_edge_index{0}});
    if (std::optional<source_failure> failed = draw_solved_frames(window))
    {
        return failed;
    }
    std::optional<skeleton_solver_demo::canvas_view> const view =
        skeleton_solver_demo::detail::get_canvas_view(window.state);
    if (!view)
    {
        return source_failure{.message = "the solved window framed no camera"};
    }
    skeleton_solver_demo::canvas_drawing const drawing =
        skeleton_solver_demo::compose_canvas(window.state.current, *view, window.state.labels);
    auto const is_selected = [](canvas_stroke const& stroke) {
        return stroke.emphasis == skeleton_solver_demo::emphasis::selected;
    };
    if (std::ranges::none_of(drawing.strokes, is_selected))
    {
        return source_failure{.message = "selecting the outline's first edge selected no stroke"};
    }
    for (canvas_stroke const& stroke : drawing.strokes)
    {
        if (is_selected(stroke) && !is_halo_drawn(stroke, window.state))
        {
            return source_failure{.message = "a selected stroke's halo does not reach past its ends"};
        }
    }
    return std::nullopt;
}

// From the spec's own statement of a halo: the margin beyond the element on every side, its ends among them.
std::array<canvas_point, 4> get_halo_corners(canvas_stroke stroke)
{
    auto const [from, to] = stroke.ends;
    double const across = to.x - from.x;
    double const down = to.y - from.y;
    double const length = std::sqrt((across * across) + (down * down));
    double const margin = skeleton_solver_demo::selection_margin.value;
    double const half = (skeleton_solver_demo::get_stroke_width(stroke.drawn_as).value / 2) + margin;
    canvas_point const along{.x = across / length * margin, .y = down / length * margin};
    canvas_point const aside{.x = -down / length * half, .y = across / length * half};
    return {canvas_point{.x = from.x - along.x - aside.x, .y = from.y - along.y - aside.y},
            canvas_point{.x = from.x - along.x + aside.x, .y = from.y - along.y + aside.y},
            canvas_point{.x = to.x + along.x - aside.x, .y = to.y + along.y - aside.y},
            canvas_point{.x = to.x + along.x + aside.x, .y = to.y + along.y + aside.y}};
}

// Of the frame last rendered. A fill's fringe fades to nothing, so an opaque vertex is of the polygon itself.
bool has_halo_vertex_at(skeleton_solver_demo::detail::window_position corner)
{
    element_colour const colour = skeleton_solver_demo::selection_colour;
    ImU32 const opaque =
        ImU32{ImColor{skeleton_solver_demo::detail::get_red(colour), skeleton_solver_demo::detail::get_green(colour),
                      skeleton_solver_demo::detail::get_blue(colour), 255}};
    auto const is_at_corner = [opaque, corner](ImDrawVert const& vertex) {
        return vertex.col == opaque && std::abs(static_cast<double>(vertex.pos.x) - corner.x) <= halo_corner_slack
               && std::abs(static_cast<double>(vertex.pos.y) - corner.y) <= halo_corner_slack;
    };
    int const lists = ImGui::GetDrawData()->CmdLists.Size;
    for (int list = 0; list < lists; ++list)
    {
        if (std::ranges::any_of(ImGui::GetDrawData()->CmdLists[list]->VtxBuffer, is_at_corner))
        {
            return true;
        }
    }
    return false;
}

bool is_halo_drawn(canvas_stroke stroke, viewer_state const& state)
{
    return std::ranges::all_of(get_halo_corners(stroke), [&state](canvas_point corner) {
        return has_halo_vertex_at(skeleton_solver_demo::detail::get_window_position(
            corner, state.origin, skeleton_solver_demo::detail::get_style_scale()));
    });
}

// The frame's pixels that lie wholly inside the canvas, so that Dear ImGui's own colours cannot stand in for its.
std::vector<std::uint32_t> get_canvas_pixels(frame_image const& image, viewer_state const& state)
{
    if (image.width <= 0)
    {
        return {};
    }
    auto const scale = static_cast<double>(skeleton_solver_demo::detail::get_style_scale().value);
    ImVec2 const per_unit = ImGui::GetIO().DisplayFramebufferScale;
    double const across = scale * static_cast<double>(per_unit.x);
    double const down = scale * static_cast<double>(per_unit.y);
    canvas_point const corner = state.origin.value;
    auto const width = static_cast<std::size_t>(image.width);
    std::size_t const rows = image.pixels.size() / width;
    std::size_t const left = get_pixel_index(std::ceil(corner.x * across), width);
    std::size_t const right = get_pixel_index(std::floor((corner.x + state.canvas.width.value) * across), width);
    std::size_t const top = get_pixel_index(std::ceil(corner.y * down), rows);
    std::size_t const bottom = get_pixel_index(std::floor((corner.y + state.canvas.height.value) * down), rows);
    std::vector<std::uint32_t> inside;
    for (std::size_t row = top; row < bottom; ++row)
    {
        auto const start = image.pixels.begin() + static_cast<std::ptrdiff_t>(row * width);
        inside.insert(inside.end(), start + static_cast<std::ptrdiff_t>(left),
                      start + static_cast<std::ptrdiff_t>((std::max)(left, right)));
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

// A comparison with a NaN is false, so one is unbounded too.
bool is_bounded(ImDrawList const& drawn)
{
    return std::ranges::all_of(drawn.VtxBuffer, [](ImDrawVert const& vertex) {
        return std::abs(vertex.pos.x) < farthest_vertex && std::abs(vertex.pos.y) < farthest_vertex;
    });
}

// Of the frame last rendered.
std::optional<source_failure> find_unbounded_vertex()
{
    int const lists = ImGui::GetDrawData()->CmdLists.Size;
    for (int list = 0; list < lists; ++list)
    {
        if (!is_bounded(*ImGui::GetDrawData()->CmdLists[list]))
        {
            return source_failure{.message = "a vertex far off the canvas was handed to the window"};
        }
    }
    return std::nullopt;
}
}
