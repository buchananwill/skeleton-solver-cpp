#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/solve_input.h>
#include <span>
#include <utility>
#include <vector>

namespace skeleton_solver_demo
{
namespace detail
{
using canvas_loop = std::vector<canvas_point>;
using canvas_edge = std::array<canvas_point, 2>;

struct crossing
{
    canvas_row row;
    double x{};
};

[[nodiscard]] bool is_fillable_canvas(canvas_size size);
[[nodiscard]] int get_row_count(canvas_height height);
[[nodiscard]] std::optional<std::vector<canvas_loop>> map_loops(solve_input const& input, canvas_view view);
[[nodiscard]] std::optional<canvas_loop> map_loop(input_loop const& loop, canvas_view view);
void append_loop_crossings(canvas_loop const& loop, int row_count, std::vector<crossing>& crossings);
void append_edge_crossings(canvas_edge const& edge, int row_count, std::vector<crossing>& crossings);
[[nodiscard]] double get_crossing_x(canvas_edge const& edge, double y);
[[nodiscard]] bool is_crossing_before(crossing const& first, crossing const& second);
void append_spans(std::span<crossing const> sorted, canvas_width width, std::vector<fill_span>& spans);
void append_row_spans(std::span<crossing const> in_row, canvas_width width, std::vector<fill_span>& spans);
}

std::vector<fill_span> fill_even_odd(solve_input const& input, canvas_view view)
{
    if (!detail::is_fillable_canvas(view.size))
    {
        return {};
    }
    int const row_count = detail::get_row_count(view.size.height);
    std::optional<std::vector<detail::canvas_loop>> const loops = detail::map_loops(input, view);
    if (row_count == 0 || !loops)
    {
        return {};
    }
    std::vector<detail::crossing> crossings;
    for (detail::canvas_loop const& loop : *loops)
    {
        detail::append_loop_crossings(loop, row_count, crossings);
    }
    std::ranges::sort(crossings, detail::is_crossing_before);
    std::vector<fill_span> spans;
    detail::append_spans(crossings, view.size.width, spans);
    return spans;
}

namespace detail
{
bool is_fillable_canvas(canvas_size size)
{
    bool const has_width = size.width.value > 0 && std::isfinite(size.width.value);
    bool const has_height = size.height.value > 0 && std::isfinite(size.height.value);
    return has_width && has_height;
}

// The rows whose centre lies on the canvas, none where their number would not be an int.
int get_row_count(canvas_height height)
{
    double const rows = std::ceil(height.value - 0.5);
    if (!(rows >= 1) || rows > (std::numeric_limits<int>::max)())
    {
        return 0;
    }
    return static_cast<int>(rows);
}

std::optional<std::vector<canvas_loop>> map_loops(solve_input const& input, canvas_view view)
{
    std::vector<canvas_loop> mapped;
    for (input_loop const& loop : input.loops)
    {
        std::optional<canvas_loop> points = map_loop(loop, view);
        if (!points)
        {
            return std::nullopt;
        }
        mapped.push_back(std::move(*points));
    }
    return mapped;
}

std::optional<canvas_loop> map_loop(input_loop const& loop, canvas_view view)
{
    canvas_loop points;
    for (auto const& vertex : loop.vertices)
    {
        std::optional<canvas_point> const point = map_to_canvas(view, vertex);
        if (!point)
        {
            return std::nullopt;
        }
        points.push_back(*point);
    }
    return points;
}

void append_loop_crossings(canvas_loop const& loop, int row_count, std::vector<crossing>& crossings)
{
    for (std::size_t at = 0; at < loop.size(); ++at)
    {
        append_edge_crossings({loop[at], loop[(at + 1) % loop.size()]}, row_count, crossings);
    }
}

// An edge crosses a row's centre where exactly one end is at or above it, so a vertex on a row is counted once.
void append_edge_crossings(canvas_edge const& edge, int row_count, std::vector<crossing>& crossings)
{
    double const first = (std::max)(std::floor((std::min)(edge[0].y, edge[1].y) - 0.5), 0.0);
    double const last = (std::min)(std::ceil((std::max)(edge[0].y, edge[1].y)), static_cast<double>(row_count - 1));
    if (first > last)
    {
        return;
    }
    for (auto row = static_cast<int>(first); row <= static_cast<int>(last); ++row)
    {
        double const y = row + 0.5;
        bool const is_crossed = (edge[0].y <= y) != (edge[1].y <= y);
        if (is_crossed)
        {
            crossings.push_back({.row = canvas_row{row}, .x = get_crossing_x(edge, y)});
        }
    }
}

// A weighted mean of the ends, so that ends too far apart to subtract still give a finite x between them.
// std::fma fixes the one rounding that /fp:contract and -march=x86-64-v3 builds would otherwise choose for themselves.
double get_crossing_x(canvas_edge const& edge, double y)
{
    double const share = (y - edge[0].y) / (edge[1].y - edge[0].y);
    return std::fma(share, edge[1].x, (1 - share) * edge[0].x);
}

bool is_crossing_before(crossing const& first, crossing const& second)
{
    if (first.row.value != second.row.value)
    {
        return first.row.value < second.row.value;
    }
    return first.x < second.x;
}

void append_spans(std::span<crossing const> sorted, canvas_width width, std::vector<fill_span>& spans)
{
    while (!sorted.empty())
    {
        canvas_row const row = sorted.front().row;
        auto const next_row = std::ranges::find_if(sorted, [row](crossing const& other) { return other.row != row; });
        auto const in_row = static_cast<std::size_t>(next_row - sorted.begin());
        append_row_spans(sorted.first(in_row), width, spans);
        sorted = sorted.subspan(in_row);
    }
}

// Crossings pair up from the left, and what the canvas does not show is clipped away.
void append_row_spans(std::span<crossing const> in_row, canvas_width width, std::vector<fill_span>& spans)
{
    for (std::size_t at = 0; at + 1 < in_row.size(); at += 2)
    {
        double const left = (std::max)(in_row[at].x, 0.0);
        double const right = (std::min)(in_row[at + 1].x, width.value);
        if (left < right)
        {
            spans.push_back({.row = in_row[at].row, .left = span_left{left}, .right = span_right{right}});
        }
    }
}
}
}
