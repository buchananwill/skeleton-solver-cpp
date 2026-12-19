#include "page.h"

#include "look.h"
#include "markup.h"
#include "number_text.h"
#include "panel_canvas.h"
#include "panel_units.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <span>
#include <string>
#include <vector>

namespace skeleton_solver_demo::detail
{
void append_report_column(std::string& page, std::vector<std::string> const& report);
void append_panel(std::string& page, labelled_panel const& panel, markup_point origin);
[[nodiscard]] int get_label_drop(panel_size size);
[[nodiscard]] std::string make_full_label(labelled_panel const& panel);

inline constexpr int page_width = 1280;
inline constexpr int large_side = 640;
inline constexpr int step_side = 240;
inline constexpr int step_column_width = 250;
inline constexpr int step_row_height = 260;
inline constexpr int steps_per_row = 5;
inline constexpr int report_left = 660;
inline constexpr int report_top = 20;
inline constexpr int steps_left = 20;
inline constexpr std::int64_t least_steps_top = large_side + 2 * line_height;
inline constexpr int label_inset = 4;
// The large panel's label stands a line below it, and a step's within its row.
inline constexpr int large_label_drop = line_height;
inline constexpr int step_label_drop = 14;

std::string compose_page(std::vector<std::string> const& report, std::span<labelled_panel const> panels)
{
    std::span<labelled_panel const> const steps = panels.subspan(1);
    std::int64_t const key_top = report_top + std::ssize(report) * line_height;
    std::int64_t const steps_top = (std::max)(least_steps_top, key_top + key_height + line_height);
    std::int64_t const rows = (std::ssize(steps) + steps_per_row - 1) / steps_per_row;
    box_size const size{.width = box_width{page_width}, .height = box_height{steps_top + rows * step_row_height}};

    std::string page = R"(<svg xmlns="http://www.w3.org/2000/svg")";
    append_attribute(page, attribute_name{"width"}, size.width.value);
    append_attribute(page, attribute_name{"height"}, size.height.value);
    append_view_box(page, size);
    page += ">\n";
    page += make_style_sheet();
    std::string const background_fill = make_background_fill();
    append_painted_box(page, box_paint{background_fill}, markup_point{.x = 0, .y = 0}, size);
    append_panel(page, panels.front(), markup_point{.x = 0, .y = 0});
    append_report_column(page, report);
    append_key(page, markup_point{.x = report_left, .y = key_top});
    for (std::size_t at = 0; at < steps.size(); ++at)
    {
        auto const place = static_cast<std::int64_t>(at);
        append_panel(page, steps[at],
                     markup_point{.x = steps_left + (place % steps_per_row) * step_column_width,
                                  .y = steps_top + (place / steps_per_row) * step_row_height});
    }
    page += "</svg>\n";
    return page;
}

void append_report_column(std::string& page, std::vector<std::string> const& report)
{
    std::int64_t baseline = report_top;
    for (auto const& line : report)
    {
        append_text(page, text_role::report, markup_point{.x = report_left, .y = baseline}, text_content{line});
        baseline += line_height;
    }
}

// A nested element clips what lies outside its panel.
void append_panel(std::string& page, labelled_panel const& panel, markup_point origin)
{
    bool const is_large = panel.drawing.size == panel_size::large;
    int const side = is_large ? large_side : step_side;
    page += is_large ? "<svg class=\"panel large\"" : "<svg class=\"panel step\"";
    append_box(page, origin, make_square(side));
    append_view_box(page, make_square(units_across_panel));
    page += ">\n";
    page += panel.drawing.elements;
    page += "</svg>\n";
    std::string const border_paint = make_panel_border_paint();
    append_painted_box(page, box_paint{border_paint}, origin, make_square(side));
    std::string const label = make_full_label(panel);
    append_text(page, text_role::label,
                markup_point{.x = origin.x + label_inset, .y = origin.y + side + get_label_drop(panel.drawing.size)},
                text_content{label});
}

int get_label_drop(panel_size size)
{
    return size == panel_size::large ? large_label_drop : step_label_drop;
}

std::string make_full_label(labelled_panel const& panel)
{
    std::string label = panel.label;
    if (panel.drawing.not_drawn.value > 0)
    {
        label += ", not drawn " + make_integer_text(panel.drawing.not_drawn.value);
    }
    if (panel.drawing.outside.value > 0)
    {
        label += ", outside " + make_integer_text(panel.drawing.outside.value);
    }
    return label;
}
}
