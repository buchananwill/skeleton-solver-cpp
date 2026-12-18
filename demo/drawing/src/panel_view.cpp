#include "panel_units.h"

#include <skeleton_solver/vector2.h>

#include <algorithm>
#include <cmath>
#include <iterator>
#include <optional>
#include <skeleton_solver_demo/panel_view.h>
#include <skeleton_solver_demo/scene.h>
#include <vector>

namespace skeleton_solver_demo
{
namespace detail
{
[[nodiscard]] std::vector<skeleton_solver::vector2> collect_finite_vertices(scene const& drawn);
[[nodiscard]] double round_to_units(double length, view_unit unit);
[[nodiscard]] int make_inset(double extent, view_unit unit);
[[nodiscard]] std::optional<int> map_axis(double offset, view_unit unit, int inset);

inline constexpr double units_across_shape = 8000.0;
inline constexpr double farthest_mapped = 1000000.0;
}

std::optional<panel_view> fit_view(scene const& drawn)
{
    std::vector<skeleton_solver::vector2> const vertices = detail::collect_finite_vertices(drawn);
    if (vertices.empty())
    {
        return std::nullopt;
    }
    double const least_x = std::ranges::min_element(vertices, {}, &skeleton_solver::vector2::x)->x;
    double const greatest_x = std::ranges::max_element(vertices, {}, &skeleton_solver::vector2::x)->x;
    double const least_y = std::ranges::min_element(vertices, {}, &skeleton_solver::vector2::y)->y;
    double const greatest_y = std::ranges::max_element(vertices, {}, &skeleton_solver::vector2::y)->y;
    double const width = greatest_x - least_x;
    double const height = greatest_y - least_y;
    bool const is_unbounded = !std::isfinite(width) || !std::isfinite(height);
    if (is_unbounded)
    {
        return std::nullopt;
    }
    double const fitted = (std::max)(width, height) / detail::units_across_shape;
    view_unit const unit{fitted == 0.0 ? 1.0 : fitted};
    return panel_view{.inset = {.x = detail::make_inset(width, unit), .y = detail::make_inset(height, unit)},
                      .top_left = {.x = least_x, .y = greatest_y},
                      .unit = unit};
}

std::optional<panel_point> map_point(panel_view const& view, skeleton_solver::vector2 point)
{
    std::optional<int> const x = detail::map_axis(point.x - view.top_left.x, view.unit, view.inset.x);
    std::optional<int> const y = detail::map_axis(view.top_left.y - point.y, view.unit, view.inset.y);
    bool const is_unmapped = !x || !y;
    if (is_unmapped)
    {
        return std::nullopt;
    }
    return panel_point{.x = *x, .y = *y};
}

namespace detail
{
std::vector<skeleton_solver::vector2> collect_finite_vertices(scene const& drawn)
{
    std::vector<skeleton_solver::vector2> vertices;
    for (auto const& loop : drawn.loops)
    {
        std::ranges::copy_if(loop, std::back_inserter(vertices), [](skeleton_solver::vector2 vertex) {
            return std::isfinite(vertex.x) && std::isfinite(vertex.y);
        });
    }
    return vertices;
}

double round_to_units(double length, view_unit unit)
{
    return std::floor(length / unit.value + 0.5);
}

// The span is at most about 12,000, the most a unit rounded among the subnormals leaves, so it fits an int.
int make_inset(double extent, view_unit unit)
{
    auto const span = static_cast<int>(round_to_units(extent, unit));
    return (units_across_panel - span) / 2;
}

std::optional<int> map_axis(double offset, view_unit unit, int inset)
{
    double const mapped = round_to_units(offset, unit) + static_cast<double>(inset);
    bool const is_within_reach = std::isfinite(mapped) && std::abs(mapped) <= farthest_mapped;
    if (!is_within_reach)
    {
        return std::nullopt;
    }
    return static_cast<int>(mapped);
}
}
}
