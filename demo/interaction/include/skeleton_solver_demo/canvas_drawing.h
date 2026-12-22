#pragma once

#include <skeleton_solver/strong_value.h>

#include <array>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/element_class.h>
#include <skeleton_solver_demo/element_colour.h>
#include <string>
#include <vector>

namespace skeleton_solver_demo
{
struct session;
struct solve_input;

using canvas_row = skeleton_solver::strong_value<struct canvas_row_tag, int>;
using span_left = skeleton_solver::strong_value<struct span_left_tag, double>;
using span_right = skeleton_solver::strong_value<struct span_right_tag, double>;
using not_drawn_count = skeleton_solver::strong_value<struct not_drawn_count_tag, int>;
using paint_opacity = skeleton_solver::strong_value<struct paint_opacity_tag, double>;

enum class id_labels { hidden, shown };
enum class label_kind { id, removed };          // at is an id's bottom left and an x's centre
enum class emphasis { none, selected, dimmed }; // dimmed: an earlier skeleton while the next solves

inline constexpr paint_opacity dimmed_opacity{0.6};

struct fill_span
{
    canvas_row row;
    span_left left;
    span_right right;
};

struct canvas_stroke
{
    element_class drawn_as{};
    skeleton_solver_demo::emphasis emphasis{};
    std::array<canvas_point, 2> ends;
};

struct canvas_dot
{
    element_class drawn_as{};
    skeleton_solver_demo::emphasis emphasis{};
    canvas_point centre;
};

struct canvas_label
{
    canvas_point at;
    label_kind kind{};
    std::string text;
};

struct canvas_drawing
{
    region_ground ground{};
    std::vector<fill_span> fill;
    std::vector<canvas_stroke> strokes;
    std::vector<canvas_dot> dots;
    std::vector<canvas_label> labels;
    not_drawn_count not_drawn;
};

// Rows are the canvas's own, row r being the strip from y = r to r + 1 and sampled at its centre. Nothing is
// filled where the canvas is not positive and finite or where any vertex of any loop cannot be mapped, the region
// being filled whole or not at all. Spans are in the canvas, by row and then by left.
[[nodiscard]] std::vector<fill_span> fill_even_odd(solve_input const& input, canvas_view view);
[[nodiscard]] canvas_drawing compose_canvas(session const& shown, canvas_view view, id_labels labels);
}
