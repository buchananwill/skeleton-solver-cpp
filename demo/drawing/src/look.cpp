#include "look.h"

#include "markup.h"
#include "number_text.h"

#include <skeleton_solver/strong_value.h>

#include <cstdint>
#include <skeleton_solver_demo/element_class.h>
#include <skeleton_solver_demo/element_colour.h>
#include <skeleton_solver_demo/page_colour.h>
#include <string>
#include <string_view>

namespace skeleton_solver_demo::detail
{
using rule_selector = skeleton_solver::strong_value<struct rule_selector_tag, std::string_view>;
using rule_property = skeleton_solver::strong_value<struct rule_property_tag, std::string_view>; // up to the colour
using rule_trailer = skeleton_solver::strong_value<struct rule_trailer_tag, std::string_view>;   // after the colour

[[nodiscard]] element_shape get_sample_shape(element_class drawn_as);
void append_key_sample(std::string& markup, element_class drawn_as, markup_point middle_left);
[[nodiscard]] std::string make_colour_text(element_colour colour);
[[nodiscard]] std::string make_rule(rule_selector selector, rule_property property, element_colour colour,
                                    rule_trailer trailer);
[[nodiscard]] std::string make_class_rule(element_class drawn_as, rule_property property);
[[nodiscard]] std::string make_region_rules();

inline constexpr int sample_width = 30;
inline constexpr int sample_height = 12;
inline constexpr int sample_radius = 4;
inline constexpr int name_left = 40;    // from the sample's left
inline constexpr int baseline_drop = 4; // from a sample's middle to its name's baseline

inline constexpr element_colour panel_border_colour{0xcccccc};

// A colour is six hex digits: the marker bit, set above them, makes the conversion write all six and one more.
inline constexpr std::uint32_t colour_bits = 0xffffff;
inline constexpr std::uint32_t digit_marker = 0x1000000;

inline constexpr rule_property stroke_property{"stroke:"};
inline constexpr rule_property fill_property{"fill:"};
inline constexpr rule_property ring_property{"fill:none;stroke:"};
inline constexpr rule_trailer no_trailer{};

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
    sheet += make_rule(rule_selector{"text"}, rule_property{"font:12px monospace;fill:"}, ink_colour, no_trailer);
    sheet += make_class_rule(element_class::outline, stroke_property);
    sheet += make_class_rule(element_class::hole, stroke_property);
    sheet += make_class_rule(element_class::vertex, fill_property);
    sheet += make_class_rule(element_class::skeleton, stroke_property);
    sheet += make_class_rule(element_class::newly_targeted, stroke_property);
    sheet += make_class_rule(element_class::culled, stroke_property);
    sheet += make_class_rule(element_class::open, stroke_property);
    sheet += make_class_rule(element_class::unresolved, stroke_property);
    sheet += make_class_rule(element_class::mark, ring_property);
    sheet += make_class_rule(element_class::failed, fill_property);
    sheet += make_region_rules();
    sheet += style_sheet_tail;
    return sheet;
}

std::string make_background_fill()
{
    return R"(fill=")" + make_colour_text(background_colour) + '"';
}

std::string make_panel_border_paint()
{
    return R"(fill="none" stroke=")" + make_colour_text(panel_border_colour) + '"';
}

std::string make_colour_text(element_colour colour)
{
    std::string const digits = make_digit_text((colour.value & colour_bits) | digit_marker, 16);
    return "#" + digits.substr(1);
}

std::string make_rule(rule_selector selector, rule_property property, element_colour colour, rule_trailer trailer)
{
    std::string rule{selector.value};
    rule += '{';
    rule += property.value;
    rule += make_colour_text(colour);
    rule += trailer.value;
    rule += "}\n";
    return rule;
}

std::string make_class_rule(element_class drawn_as, rule_property property)
{
    std::string const selector = "." + std::string{spell(drawn_as)};
    return make_rule(rule_selector{selector}, property, get_colour(drawn_as), no_trailer);
}

std::string make_region_rules()
{
    std::string const region = "path." + std::string{spell(element_class::outline)};
    std::string const failed_region = "." + std::string{spell(element_class::failed)} + "~" + region;
    return make_rule(rule_selector{region}, fill_property, get_region_colour(region_ground::plain),
                     rule_trailer{";stroke:none"})
           + make_rule(rule_selector{failed_region}, fill_property, get_region_colour(region_ground::failed),
                       no_trailer);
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
