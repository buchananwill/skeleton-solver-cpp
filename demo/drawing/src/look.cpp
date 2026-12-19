#include "look.h"

#include "markup.h"
#include "number_text.h"

#include <cstddef>
#include <cstdint>
#include <skeleton_solver_demo/element_class.h>
#include <skeleton_solver_demo/element_colour.h>
#include <skeleton_solver_demo/page_colour.h>
#include <string>
#include <string_view>

namespace skeleton_solver_demo::detail
{
[[nodiscard]] element_shape get_sample_shape(element_class drawn_as);
void append_key_sample(std::string& markup, element_class drawn_as, markup_point middle_left);
[[nodiscard]] std::string make_colour_text(element_colour colour);
void append_rule(std::string& sheet, std::string_view before_colour, element_colour colour,
                 std::string_view after_colour);

inline constexpr int sample_width = 30;
inline constexpr int sample_height = 12;
inline constexpr int sample_radius = 4;
inline constexpr int name_left = 40;    // from the sample's left
inline constexpr int baseline_drop = 4; // from a sample's middle to its name's baseline

inline constexpr std::string_view rule_end = "}\n";
inline constexpr int hex_digits_in_colour = 6;

inline constexpr std::string_view style_sheet_head = R"(<style>
line{stroke-linecap:round}
)";

inline constexpr std::string_view style_sheet_tail = R"(.large line{stroke-width:24}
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

std::string make_style_sheet()
{
    std::string sheet{style_sheet_head};
    append_rule(sheet, "text{font:12px monospace;fill:", ink_colour, rule_end);
    append_rule(sheet, ".outline{stroke:", get_colour(element_class::outline), rule_end);
    append_rule(sheet, ".hole{stroke:", get_colour(element_class::hole), rule_end);
    append_rule(sheet, ".vertex{fill:", get_colour(element_class::vertex), rule_end);
    append_rule(sheet, ".skeleton{stroke:", get_colour(element_class::skeleton), rule_end);
    append_rule(sheet, ".new{stroke:", get_colour(element_class::newly_targeted), rule_end);
    append_rule(sheet, ".culled{stroke:", get_colour(element_class::culled), rule_end);
    append_rule(sheet, ".open{stroke:", get_colour(element_class::open), rule_end);
    append_rule(sheet, ".unresolved{stroke:", get_colour(element_class::unresolved), rule_end);
    append_rule(sheet, ".mark{fill:none;stroke:", get_colour(element_class::mark), rule_end);
    append_rule(sheet, ".failed{fill:", get_colour(element_class::failed), rule_end);
    append_rule(sheet, "path.outline{fill:", get_region_colour(region_ground::plain), ";stroke:none}\n");
    append_rule(sheet, ".failed~path.outline{fill:", get_region_colour(region_ground::failed), rule_end);
    sheet += style_sheet_tail;
    return sheet;
}

std::string make_background_fill()
{
    return R"(fill=")" + make_colour_text(background_colour) + '"';
}

std::string make_colour_text(element_colour colour)
{
    std::string const digits = make_digit_text(colour.value, 16);
    std::size_t const padding = digits.size() < hex_digits_in_colour ? hex_digits_in_colour - digits.size() : 0;
    return "#" + std::string(padding, '0') + digits;
}

void append_rule(std::string& sheet, std::string_view before_colour, element_colour colour,
                 std::string_view after_colour)
{
    sheet += before_colour;
    sheet += make_colour_text(colour);
    sheet += after_colour;
}

void append_key(std::string& markup, markup_point top_left)
{
    markup += "<g class=\"key\">\n";
    for (int place = 0; place < element_class_count; ++place)
    {
        auto const drawn_as = static_cast<element_class>(place);
        markup_point const middle{.x = top_left.x, .y = top_left.y + std::int64_t{place} * line_height};
        append_key_sample(markup, drawn_as, middle);
        append_text(markup, text_role::name, markup_point{.x = middle.x + name_left, .y = middle.y + baseline_drop},
                    text_content{spell(drawn_as)});
    }
    markup += "</g>\n";
}

element_shape get_sample_shape(element_class drawn_as)
{
    bool const is_dot_or_ring = drawn_as == element_class::vertex || drawn_as == element_class::mark;
    if (is_dot_or_ring)
    {
        return element_shape::circle;
    }
    return drawn_as == element_class::failed ? element_shape::rect : element_shape::line;
}

void append_key_sample(std::string& markup, element_class drawn_as, markup_point middle_left)
{
    element_shape const shape = get_sample_shape(drawn_as);
    if (shape == element_shape::circle)
    {
        append_circle(markup, drawn_as, markup_point{.x = middle_left.x + sample_width / 2, .y = middle_left.y},
                      circle_radius{sample_radius});
    }
    else if (shape == element_shape::rect)
    {
        open_element(markup, shape, drawn_as);
        append_box(markup, markup_point{.x = middle_left.x, .y = middle_left.y - sample_height / 2},
                   box_size{.width = box_width{sample_width}, .height = box_height{sample_height}});
        markup += "/>\n";
    }
    else
    {
        append_line(markup, drawn_as,
                    {middle_left, markup_point{.x = middle_left.x + sample_width, .y = middle_left.y}});
    }
}
}
