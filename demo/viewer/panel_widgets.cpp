#include "panel_widgets.h"

#include <cstddef>
#include <imgui.h>
#include <optional>
#include <string>

namespace skeleton_solver_demo::detail
{
// The most characters a field takes, its terminator included.
inline constexpr std::size_t field_capacity = 1024;

[[nodiscard]] std::optional<std::string> draw_field(field_label const& label, field_text const& shown,
                                                    ImGuiInputTextFlags flags);

void draw_wrapped_text(std::string const& text)
{
    ImGui::PushTextWrapPos(0.0F);
    ImGui::TextUnformatted(text.c_str());
    ImGui::PopTextWrapPos();
}

std::optional<std::string> draw_live_field(field_label const& label, field_text const& shown)
{
    return draw_field(label, shown, ImGuiInputTextFlags_None);
}

std::optional<std::string> draw_entered_field(field_label const& label, field_text const& shown)
{
    return draw_field(label, shown, ImGuiInputTextFlags_EnterReturnsTrue);
}

std::optional<std::string> draw_field(field_label const& label, field_text const& shown, ImGuiInputTextFlags flags)
{
    std::string buffer = shown.value;
    buffer.resize(field_capacity);
    buffer.back() = '\0';
    if (!ImGui::InputText(label.value.c_str(), buffer.data(), buffer.size(), flags))
    {
        return std::nullopt;
    }
    buffer.resize(buffer.find('\0'));
    return buffer;
}
}
