#pragma once

#include <skeleton_solver/strong_value.h>

#include <optional>
#include <string>

namespace skeleton_solver_demo::detail
{
using field_label = skeleton_solver::strong_value<struct field_label_tag, std::string>;
using field_text = skeleton_solver::strong_value<struct field_text_tag, std::string>;

void draw_wrapped_text(std::string const& text);
// A text field showing `shown`: the field's text in a frame that changes it.
[[nodiscard]] std::optional<std::string> draw_live_field(field_label const& label, field_text const& shown);
// A text field showing `shown`: the field's text in the frame that Enter is pressed, and nothing while it is typed.
[[nodiscard]] std::optional<std::string> draw_entered_field(field_label const& label, field_text const& shown);
}
