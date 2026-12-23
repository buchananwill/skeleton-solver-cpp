#include "edge_crossing.h"
#include "edge_ends.h"
#include "finite_point.h"
#include "positive_finite.h"

#include <skeleton_solver/vector2.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <ranges>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/edit.h>
#include <skeleton_solver_demo/pointer.h>
#include <skeleton_solver_demo/solve_input.h>
#include <skeleton_solver_demo/vertex_box.h>
#include <span>
#include <vector>

namespace skeleton_solver_demo
{
namespace detail
{
inline constexpr double hole_extents_per_half_side = 20;

// The box of the square the hole would add, nothing where its corners are not finite or it encloses no area.
[[nodiscard]] std::optional<vertex_box> find_hole_box(add_hole hole);
[[nodiscard]] bool is_finite_loop(std::vector<skeleton_solver::vector2> const& loop);
[[nodiscard]] bool is_clear_inside_shape(solve_input const& input, vertex_box box);
[[nodiscard]] bool is_touching_loop(std::vector<skeleton_solver::vector2> const& loop, vertex_box box);
// Whether the edge shares a point with the box, its border included; an edge too long to judge does.
[[nodiscard]] bool is_touching_box(caller_segment edge, vertex_box box);
// Positive on one side of the edge's line, negative on the other and 0 on it.
[[nodiscard]] double get_side(caller_segment edge, skeleton_solver::vector2 point);
// Even-odd, by the rule the canvas fills with.
[[nodiscard]] bool is_enclosed(std::vector<skeleton_solver::vector2> const& loop, skeleton_solver::vector2 point);
}

std::optional<add_hole> make_hole_edit(solve_input const& input, canvas_view view, canvas_point pointer)
{
    double const width = view.size.width.value;
    double const height = view.size.height.value;
    double const half_side = (std::min)(width, height) / view.camera.scale.value / detail::hole_extents_per_half_side;
    std::optional<skeleton_solver::vector2> const centre = map_to_caller(view, pointer);
    bool const is_sized = detail::has_area(view.size) && detail::is_positive_finite(half_side);
    if (!centre || !is_sized)
    {
        return std::nullopt;
    }
    add_hole const hole{.half_side = hole_half_side{half_side}, .centre = *centre};
    std::optional<vertex_box> const box = detail::find_hole_box(hole);
    if (!box || !detail::is_clear_inside_shape(input, *box))
    {
        return std::nullopt;
    }
    return hole;
}

namespace detail
{
// The square is read from the edit itself, so that what is judged is bit for bit what would be added.
std::optional<vertex_box> find_hole_box(add_hole hole)
{
    std::optional<solve_input> const alone = apply_edit(solve_input{}, hole);
    if (!alone || !is_finite_loop(alone->loops.back().vertices))
    {
        return std::nullopt;
    }
    std::optional<vertex_box> const box = find_vertex_box(finite_vertices{alone->loops.back().vertices});
    bool const has_area =
        box && box->least.value.x < box->greatest.value.x && box->least.value.y < box->greatest.value.y;
    return has_area ? box : std::nullopt;
}

bool is_finite_loop(std::vector<skeleton_solver::vector2> const& loop)
{
    return std::ranges::all_of(loop, is_finite_point<skeleton_solver::vector2>);
}

// Once no edge touches the box, all of it lies where any one of its points does, such as its least corner.
bool is_clear_inside_shape(solve_input const& input, vertex_box box)
{
    bool const is_blocked = std::ranges::any_of(input.loops, [box](input_loop const& loop) {
        return !is_finite_loop(loop.vertices) || is_touching_loop(loop.vertices, box);
    });
    if (input.loops.empty() || is_blocked)
    {
        return false;
    }
    std::span<input_loop const> const holes = std::span{input.loops}.subspan(1);
    bool const is_in_a_hole = std::ranges::any_of(
        holes, [box](input_loop const& hole) { return is_enclosed(hole.vertices, box.least.value); });
    return is_enclosed(input.loops.front().vertices, box.least.value) && !is_in_a_hole;
}

bool is_touching_loop(std::vector<skeleton_solver::vector2> const& loop, vertex_box box)
{
    return std::ranges::any_of(std::views::iota(std::size_t{0}, loop.size()),
                               [&loop, box](std::size_t at) { return is_touching_box(get_edge_ends(loop, at), box); });
}

bool is_touching_box(caller_segment edge, vertex_box box)
{
    auto const [from, to] = edge;
    bool const is_apart_across =
        (std::max)(from.x, to.x) < box.least.value.x || (std::min)(from.x, to.x) > box.greatest.value.x;
    bool const is_apart_down =
        (std::max)(from.y, to.y) < box.least.value.y || (std::min)(from.y, to.y) > box.greatest.value.y;
    if (is_apart_across || is_apart_down)
    {
        return false;
    }
    std::array<double, 4> const sides{
        get_side(edge, box.least.value), get_side(edge, {.x = box.greatest.value.x, .y = box.least.value.y}),
        get_side(edge, box.greatest.value), get_side(edge, {.x = box.least.value.x, .y = box.greatest.value.y})};
    bool const is_all_before = std::ranges::all_of(sides, [](double side) { return side > 0; });
    bool const is_all_after = std::ranges::all_of(sides, [](double side) { return side < 0; });
    return !is_all_before && !is_all_after;
}

// Kahan's difference of products is exactly 0 where the two products are equal, which a single fused one is not.
double get_side(caller_segment edge, skeleton_solver::vector2 point)
{
    auto const [from, to] = edge;
    double const rise = to.y - from.y;
    double const along = point.x - from.x;
    double const taken = rise * along;
    double const lost = std::fma(-rise, along, taken);
    return std::fma(to.x - from.x, point.y - from.y, -taken) + lost;
}

bool is_enclosed(std::vector<skeleton_solver::vector2> const& loop, skeleton_solver::vector2 point)
{
    bool is_odd = false;
    for (std::size_t at = 0; at < loop.size(); ++at)
    {
        caller_segment const edge = get_edge_ends(loop, at);
        if (is_spanning(edge, point.y) && get_crossing_x(edge, point.y) > point.x)
        {
            is_odd = !is_odd;
        }
    }
    return is_odd;
}
}
}
