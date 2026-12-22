#include "canvas_checks.h"

#include "frame_driver.h"
#include "frame_image.h"
#include "style_scale.h"
#include "viewer_state.h"

#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/vector2.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <imgui.h>
#include <optional>
#include <skeleton_solver_demo/canvas_drawing.h>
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

[[nodiscard]] std::vector<std::uint32_t> get_canvas_pixels(frame_image const& image, viewer_state const& state);
[[nodiscard]] std::size_t get_pixel_index(double coordinate, std::size_t count);
[[nodiscard]] bool is_bounded(ImDrawList const& drawn);
[[nodiscard]] std::optional<source_failure> find_unbounded_vertex();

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
    case_window_result opened = open_case_window(case_file);
    if (std::holds_alternative<source_failure>(opened))
    {
        return std::get<source_failure>(opened);
    }
    auto& window = std::get<case_window>(opened);
    if (std::optional<source_failure> failed = draw_settled_frames(window))
    {
        return failed;
    }
    skeleton_solver_demo::loop_vertex const first{.loop = skeleton_solver::loop_index{0},
                                                  .vertex = skeleton_solver::input_vertex_index{0}};
    skeleton_solver_demo::make_edit(
        window.state.current,
        skeleton_solver_demo::move_vertex{
            .vertex = first, .position = skeleton_solver::vector2{.x = typed_coordinate, .y = typed_coordinate}});
    skeleton_solver_demo::select_element(window.state.current, first);
    window.state.labels = skeleton_solver_demo::id_labels::shown;
    if (std::optional<source_failure> failed = draw_frame(window))
    {
        return failed;
    }
    return find_unbounded_vertex();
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
