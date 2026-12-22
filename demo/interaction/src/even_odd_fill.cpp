#include "positive_finite.h"

#include <algorithm>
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

struct crossing
{
    canvas_row row;
    double x{};
};

struct crossed_rows
{
    canvas_row first;
    int count{};
};

[[nodiscard]] int get_row_count(canvas_height height);
[[nodiscard]] std::optional<std::vector<canvas_loop>> map_loops(solve_input const& input, canvas_view view);
[[nodiscard]] std::optional<canvas_loop> map_loop(input_loop const& loop, canvas_view view);
[[nodiscard]] std::vector<canvas_segment> make_edges(std::vector<canvas_loop> const& loops);
[[nodiscard]] crossed_rows find_crossed_rows(canvas_segment const& edge, int row_count);
[[nodiscard]] std::size_t count_crossings(std::vector<canvas_segment> const& edges, int row_count);
void append_edge_crossings(canvas_segment const& edge, int row_count, std::vector<crossing>& crossings);
[[nodiscard]] double get_crossing_x(canvas_segment const& edge, double y);
[[nodiscard]] bool is_crossing_before(crossing const& first, crossing const& second);
void append_spans(std::span<crossing const> sorted, canvas_width width, std::vector<fill_span>& spans);
void append_clipped_pairs(std::span<crossing const> in_row, canvas_width width, std::vector<fill_span>& spans);
}

std::vector<fill_span> fill_even_odd(solve_input const& input, canvas_view view)
{
    int const row_count = detail::get_row_count(view.size.height);
    bool const has_canvas = row_count > 0 && detail::is_positive_finite(view.size.width.value);
    std::optional<std::vector<detail::canvas_loop>> const loops =
        has_canvas ? detail::map_loops(input, view) : std::nullopt;
    if (!loops)
    {
        return {};
    }
    std::vector<canvas_segment> const edges = detail::make_edges(*loops);
    std::size_t const needed = detail::count_crossings(edges, row_count);
    if (needed > max_fill_crossings)
    {
        return {};
    }
    std::vector<detail::crossing> crossings;
    crossings.reserve(needed);
    for (canvas_segment const& edge : edges)
    {
        detail::append_edge_crossings(edge, row_count, crossings);
    }
    std::ranges::sort(crossings, detail::is_crossing_before);
    std::vector<fill_span> spans;
    detail::append_spans(crossings, view.size.width, spans);
    return spans;
}

namespace detail
{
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

std::vector<canvas_segment> make_edges(std::vector<canvas_loop> const& loops)
{
    std::vector<canvas_segment> edges;
    for (canvas_loop const& loop : loops)
    {
        for (std::size_t at = 0; at < loop.size(); ++at)
        {
            edges.push_back({loop[at], loop[(at + 1) % loop.size()]});
        }
    }
    return edges;
}

// An edge crosses a row's centre where exactly one end is at or above it, so a vertex on a row is counted once:
// the rows whose centre y has the edge's lesser end <= y < its greater end.
crossed_rows find_crossed_rows(canvas_segment const& edge, int row_count)
{
    double const first = (std::max)(std::ceil((std::min)(edge[0].y, edge[1].y) - 0.5), 0.0);
    double const after = (std::min)(std::ceil((std::max)(edge[0].y, edge[1].y) - 0.5), static_cast<double>(row_count));
    if (!(first < after))
    {
        return {.first = canvas_row{0}, .count = 0};
    }
    return {.first = canvas_row{static_cast<int>(first)}, .count = static_cast<int>(after - first)};
}

std::size_t count_crossings(std::vector<canvas_segment> const& edges, int row_count)
{
    std::size_t total = 0;
    for (canvas_segment const& edge : edges)
    {
        total += static_cast<std::size_t>(find_crossed_rows(edge, row_count).count);
    }
    return total;
}

void append_edge_crossings(canvas_segment const& edge, int row_count, std::vector<crossing>& crossings)
{
    crossed_rows const rows = find_crossed_rows(edge, row_count);
    for (int at = 0; at < rows.count; ++at)
    {
        int const row = rows.first.value + at;
        crossings.push_back({.row = canvas_row{row}, .x = get_crossing_x(edge, row + 0.5)});
    }
}

// Halving the ends keeps their y difference finite, and the weighted mean keeps x between the ends, so ends too far
// apart to subtract still give a finite x that is right.
// std::fma fixes the one rounding that /fp:contract and -march=x86-64-v3 builds would otherwise choose for themselves.
double get_crossing_x(canvas_segment const& edge, double y)
{
    double const first_half = edge[0].y / 2;
    double const share = (y / 2 - first_half) / (edge[1].y / 2 - first_half);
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
        append_clipped_pairs(sorted.first(in_row), width, spans);
        sorted = sorted.subspan(in_row);
    }
}

void append_clipped_pairs(std::span<crossing const> in_row, canvas_width width, std::vector<fill_span>& spans)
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
