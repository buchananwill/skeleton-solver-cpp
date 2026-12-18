#include "look.h"

#include "element_class.h"
#include "markup.h"
#include "spellings.h"

#include <cstdint>
#include <string>

namespace skeleton_solver_demo::detail
{
[[nodiscard]] element_shape get_sample_shape(element_class drawn_as);
void append_key_sample(std::string& markup, element_class drawn_as, markup_point middle_left);

inline constexpr int sample_width = 30;
inline constexpr int sample_height = 12;
inline constexpr int sample_radius = 4;
inline constexpr int name_left = 40;    // from the sample's left
inline constexpr int baseline_drop = 4; // from a sample's middle to its name's baseline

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
