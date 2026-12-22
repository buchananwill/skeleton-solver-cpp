#include "panel_widgets.h"

#include "viewer_layout.h"

#include <imgui.h>
#include <optional>
#include <string>

namespace skeleton_solver_demo::detail
{
[[nodiscard]] std::optional<std::string> draw_field(field_label const& label, field_text const& shown,
                                                    ImGuiInputTextFlags flags);

void draw_wrapped_text(std::string const& text)
{
    ImGui::PushTextWrapPos(0.0F);
    ImGui::TextUnformatted(text.c_str());
    ImGui::PopTextWrapPos();
}

void draw_bound_field(field_label const& label, std::string& bound)
{
    if (std::optional<std::string> const typed = draw_field(label, field_text{bound}, ImGuiInputTextFlags_None))
    {
        bound = *typed;
    }
}

std::optional<std::string> draw_entered_field(field_label const& label, field_text const& shown)
{
    return draw_field(label, shown, ImGuiInputTextFlags_EnterReturnsTrue);
}

std::optional<std::string> draw_field(field_label const& label, field_text const& shown, ImGuiInputTextFlags flags)
{
    std::string buffer = shown.value.substr(0, guessed_field_capacity - 1);
    buffer.resize(guessed_field_capacity);
    if (!ImGui::InputText(label.value.c_str(), buffer.data(), buffer.size(), flags))
    {
        return std::nullopt;
    }
    buffer.resize(buffer.find('\0'));
    return buffer;
}
}
