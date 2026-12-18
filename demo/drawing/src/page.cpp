#include "page.h"

#include "element_class.h"
#include "number_text.h"
#include "panel_canvas.h"
#include "panel_units.h"
#include "spellings.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace skeleton_solver_demo::detail
{
struct page_point // in pixels, y down
{
    int x{};
    int y{};
};

[[nodiscard]] std::string make_report_column(std::vector<std::string> const& report);
void append_key(std::string& column, int top);
void append_key_sample(std::string& column, element_class drawn_as, int middle);
void append_panel(std::string& page, labelled_panel const& panel, page_point origin);
[[nodiscard]] std::string make_full_label(labelled_panel const& panel);
void append_text(std::string& page, std::string_view text_class, page_point at, std::string_view content);

inline constexpr int page_width = 1280;
inline constexpr int large_side = 640;
inline constexpr int step_side = 240;
inline constexpr int step_column_width = 250;
inline constexpr int step_row_height = 260;
inline constexpr int steps_per_row = 5;
inline constexpr int line_height = 16;
inline constexpr int column_left = 660;
inline constexpr int steps_left = 20;
inline constexpr int least_steps_top = 672;

inline constexpr std::array<element_class, 10> key_order{
    element_class::outline,        element_class::hole,   element_class::vertex, element_class::skeleton,
    element_class::newly_targeted, element_class::culled, element_class::open,   element_class::unresolved,
    element_class::mark,           element_class::failed,
};

inline constexpr std::string_view style_sheet = R"(<style>
line{stroke-linecap:round}
text{font:12px monospace;fill:#222222}
.outline{stroke:#222222}
.hole{stroke:#8b4513}
.vertex{fill:#222222}
.skeleton{stroke:#1f6feb}
.new{stroke:#d100b1}
.culled{stroke:#999999}
.open{stroke:#e69500}
.unresolved{stroke:#d11515}
.mark{fill:none;stroke:#d11515}
.failed{fill:#ffdddd}
.large line{stroke-width:24}
.large .new{stroke-width:70}
.large .culled{stroke-dasharray:120 90}
.large .mark{stroke-width:40}
.step line{stroke-width:50}
.step .new{stroke-width:140}
.step .culled{stroke-dasharray:240 180}
.step .mark{stroke-width:80}
.key line{stroke-width:2}
.key .new{stroke-width:5}
.key .culled{stroke-dasharray:6 4}
.key .mark{stroke-width:2}
</style>
)";

std::string compose_page(std::vector<std::string> const& report, labelled_panel const& large,
                         std::vector<labelled_panel> const& steps)
{
    int const key_top = steps_left + static_cast<int>(report.size()) * line_height;
    int const key_bottom = key_top + static_cast<int>(key_order.size()) * line_height;
    int const steps_top = (std::max)(least_steps_top, key_bottom + line_height);
    int const rows = (static_cast<int>(steps.size()) + steps_per_row - 1) / steps_per_row;
    int const height = steps_top + rows * step_row_height;

    std::string page = R"(<svg xmlns="http://www.w3.org/2000/svg")";
    append_attribute(page, "width", page_width);
    append_attribute(page, "height", height);
    page += " viewBox=\"0 0 " + make_integer_text(page_width) + ' ' + make_integer_text(height) + "\">\n";
    page += style_sheet;
    page += R"(<rect fill="#ffffff")";
    append_attribute(page, "width", page_width);
    append_attribute(page, "height", height);
    page += "/>\n";
    append_panel(page, large, page_point{.x = 0, .y = 0});
    page += make_report_column(report);
    for (std::size_t at = 0; at < steps.size(); ++at)
    {
        auto const place = static_cast<int>(at);
        append_panel(page, steps[at],
                     page_point{.x = steps_left + (place % steps_per_row) * step_column_width,
                                .y = steps_top + (place / steps_per_row) * step_row_height});
    }
    page += "</svg>\n";
    return page;
}

std::string make_report_column(std::vector<std::string> const& report)
{
    std::string column;
    int baseline = steps_left;
    for (auto const& line : report)
    {
        append_text(column, "report", page_point{.x = column_left, .y = baseline}, line);
        baseline += line_height;
    }
    append_key(column, baseline);
    return column;
}

void append_key(std::string& column, int top)
{
    column += "<g class=\"key\">\n";
    int middle = top;
    for (auto const& drawn_as : key_order)
    {
        append_key_sample(column, drawn_as, middle);
        append_text(column, "name", page_point{.x = column_left + 40, .y = middle + 4}, spell(drawn_as));
        middle += line_height;
    }
    column += "</g>\n";
}

void append_key_sample(std::string& column, element_class drawn_as, int middle)
{
    bool const is_circle = drawn_as == element_class::vertex || drawn_as == element_class::mark;
    bool const is_ground = drawn_as == element_class::failed;
    std::string_view const line_or_ground = is_ground ? "<rect" : "<line";
    column += is_circle ? std::string_view{"<circle"} : line_or_ground;
    column += " class=\"";
    column += spell(drawn_as);
    column += '"';
    if (is_circle)
    {
        append_attribute(column, "cx", column_left + 15);
        append_attribute(column, "cy", middle);
        append_attribute(column, "r", 4);
    }
    else if (is_ground)
    {
        append_attribute(column, "x", column_left);
        append_attribute(column, "y", middle - 6);
        append_attribute(column, "width", 30);
        append_attribute(column, "height", 12);
    }
    else
    {
        append_attribute(column, "x1", column_left);
        append_attribute(column, "y1", middle);
        append_attribute(column, "x2", column_left + 30);
        append_attribute(column, "y2", middle);
    }
    column += "/>\n";
}

// A nested element clips what lies outside its panel.
void append_panel(std::string& page, labelled_panel const& panel, page_point origin)
{
    bool const is_large = panel.canvas.size == panel_size::large;
    int const side = is_large ? large_side : step_side;
    page += is_large ? "<svg class=\"panel large\"" : "<svg class=\"panel step\"";
    append_attribute(page, "x", origin.x);
    append_attribute(page, "y", origin.y);
    append_attribute(page, "width", side);
    append_attribute(page, "height", side);
    std::string const panel_side = make_integer_text(units_across_panel);
    page += " viewBox=\"0 0 " + panel_side + ' ' + panel_side + "\">\n";
    page += panel.canvas.elements;
    page += "</svg>\n";
    page += R"(<rect fill="none" stroke="#cccccc")";
    append_attribute(page, "x", origin.x);
    append_attribute(page, "y", origin.y);
    append_attribute(page, "width", side);
    append_attribute(page, "height", side);
    page += "/>\n";
    // The large panel's label stands below it, and a step's inside its row, under the panel.
    int const label_drop = is_large ? side + line_height : side + 14;
    append_text(page, "label", page_point{.x = origin.x + 4, .y = origin.y + label_drop}, make_full_label(panel));
}

std::string make_full_label(labelled_panel const& panel)
{
    std::string label = panel.label;
    if (panel.canvas.not_drawn.value > 0)
    {
        label += ", not drawn " + make_integer_text(panel.canvas.not_drawn.value);
    }
    if (panel.canvas.outside.value > 0)
    {
        label += ", outside " + make_integer_text(panel.canvas.outside.value);
    }
    return label;
}

// Every content is fixed words, enumerators' spellings and numbers, so none needs escaping.
void append_text(std::string& page, std::string_view text_class, page_point at, std::string_view content)
{
    page += "<text class=\"";
    page += text_class;
    page += '"';
    append_attribute(page, "x", at.x);
    append_attribute(page, "y", at.y);
    page += '>';
    page += content;
    page += "</text>\n";
}
}
