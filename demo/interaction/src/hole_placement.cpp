#include "edge_ends.h"
#include "finite_point.h"
#include "positive_finite.h"

#include <skeleton_solver/vector2.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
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
    bool const is_sized = detail::is_positive_finite(width) && detail::is_positive_finite(height)
                          && detail::is_positive_finite(half_side);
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
    if (!alone || !std::ranges::all_of(alone->loops.back().vertices, is_finite_point<skeleton_solver::vector2>))
    {
        return std::nullopt;
    }
    std::optional<vertex_box> const box = find_vertex_box(alone->loops.back().vertices);
    bool const has_area = box && box->least.x < box->greatest.x && box->least.y < box->greatest.y;
    return has_area ? box : std::nullopt;
}

// Once no edge touches the box, all of it lies where any one of its points does, such as its least corner.
bool is_clear_inside_shape(solve_input const& input, vertex_box box)
{
    bool const is_blocked = std::ranges::any_of(input.loops, [box](input_loop const& loop) {
        return !std::ranges::all_of(loop.vertices, is_finite_point<skeleton_solver::vector2>)
               || is_touching_loop(loop.vertices, box);
    });
    if (input.loops.empty() || is_blocked)
    {
        return false;
    }
    std::span<input_loop const> const holes = std::span{input.loops}.subspan(1);
    bool const is_in_a_hole =
        std::ranges::any_of(holes, [box](input_loop const& hole) { return is_enclosed(hole.vertices, box.least); });
    return is_enclosed(input.loops.front().vertices, box.least) && !is_in_a_hole;
}

bool is_touching_loop(std::vector<skeleton_solver::vector2> const& loop, vertex_box box)
{
    for (std::size_t at = 0; at < loop.size(); ++at)
    {
        if (is_touching_box(get_edge_ends(loop, at), box))
        {
            return true;
        }
    }
    return false;
}

bool is_touching_box(caller_segment edge, vertex_box box)
{
    auto const [from, to] = edge;
    bool const is_apart_across = (std::max)(from.x, to.x) < box.least.x || (std::min)(from.x, to.x) > box.greatest.x;
    bool const is_apart_down = (std::max)(from.y, to.y) < box.least.y || (std::min)(from.y, to.y) > box.greatest.y;
    if (is_apart_across || is_apart_down)
    {
        return false;
    }
    std::array<double, 4> const sides{
        get_side(edge, box.least), get_side(edge, {.x = box.greatest.x, .y = box.least.y}),
        get_side(edge, box.greatest), get_side(edge, {.x = box.least.x, .y = box.greatest.y})};
    bool const is_all_before = std::ranges::all_of(sides, [](double side) { return side > 0; });
    bool const is_all_after = std::ranges::all_of(sides, [](double side) { return side < 0; });
    return !is_all_before && !is_all_after;
}

// std::fma fixes the one rounding that /fp:contract and -march=x86-64-v3 builds would otherwise choose for themselves.
double get_side(caller_segment edge, skeleton_solver::vector2 point)
{
    auto const [from, to] = edge;
    return std::fma(to.x - from.x, point.y - from.y, -((to.y - from.y) * (point.x - from.x)));
}

bool is_enclosed(std::vector<skeleton_solver::vector2> const& loop, skeleton_solver::vector2 point)
{
    bool is_odd = false;
    for (std::size_t at = 0; at < loop.size(); ++at)
    {
        caller_segment const edge = get_edge_ends(loop, at);
        bool const is_spanning = (edge[0].y <= point.y) != (edge[1].y <= point.y);
        if (is_spanning && get_crossing_x(edge, point.y) > point.x)
        {
            is_odd = !is_odd;
        }
    }
    return is_odd;
}
}
}
