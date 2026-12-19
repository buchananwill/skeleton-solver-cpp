#pragma once

#include "markup.h"

#include <skeleton_solver_demo/element_class.h>
#include <string>

namespace skeleton_solver_demo::detail
{
// How each class looks: the style sheet, and the key that names them.
[[nodiscard]] std::string make_style_sheet();
[[nodiscard]] std::string make_background_fill();

inline constexpr box_paint panel_border_paint{R"(fill="none" stroke="#cccccc")"};

inline constexpr int line_height = 16;
inline constexpr int key_height = element_class_count * line_height;

// A sample of each class beside its name, the first sample centred at the height of the point given.
void append_key(std::string& markup, markup_point top_left);
}
