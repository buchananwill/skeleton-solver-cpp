#include "text_field_checks.h"

#include "canvas_mapping.h"
#include "frame_driver.h"
#include "style_scale.h"
#include "viewer_state.h"

#include <skeleton_solver/input_refusal.h>

#include <cstddef>
#include <imgui.h>
#include <optional>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/source_failure.h>

namespace skeleton_solver_tests::detail
{
using skeleton_solver_demo::source_failure;
using skeleton_solver_demo::detail::window_position;

// Canvas points: where the pointer goes down the left column in search of a text field, and how far apart.
inline constexpr double field_searched_across = 30;
inline constexpr double field_searched_every = 8;

[[nodiscard]] std::optional<source_failure> focus_text_field(case_window& window);
[[nodiscard]] std::optional<source_failure> click_text_field(case_window& window, window_position at);

std::optional<source_failure> find_acting_key_in_field(case_window& window)
{
    if (std::optional<source_failure> failed = focus_text_field(window))
    {
        return failed;
    }
    std::size_t const vertices = count_outline(window.state);
    skeleton_solver_demo::select_element(window.state.current, first_vertex);
    if (std::optional<source_failure> failed = push_key(window, delete_key))
    {
        return failed;
    }
    if (count_outline(window.state) != vertices)
    {
        return source_failure{.message = "Delete took a vertex while a text field had the focus"};
    }
    if (std::optional<source_failure> failed = push_key(window, escape_key))
    {
        return failed;
    }
    if (std::optional<source_failure> failed = push_key(window, delete_key))
    {
        return failed;
    }
    if (count_outline(window.state) != vertices - 1)
    {
        return source_failure{.message = "Delete took no vertex once the text field let go"};
    }
    return std::nullopt;
}

// Only the field is clicked, found by the pointer's cursor over it, as a click on the way would press a button.
std::optional<source_failure> focus_text_field(case_window& window)
{
    auto const scale = static_cast<double>(skeleton_solver_demo::detail::get_style_scale().value);
    auto const height = static_cast<double>(ImGui::GetIO().DisplaySize.y);
    for (int place = 0; place * field_searched_every * scale < height; ++place)
    {
        window_position const at{.x = field_searched_across * scale, .y = place * field_searched_every * scale};
        if (std::optional<source_failure> failed = push_motion(window, at))
        {
            return failed;
        }
        if (ImGui::GetMouseCursor() == ImGuiMouseCursor_TextInput)
        {
            return click_text_field(window, at);
        }
    }
    return source_failure{.message = "the pointer met no text field down the left column"};
}

std::optional<source_failure> click_text_field(case_window& window, window_position at)
{
    if (std::optional<source_failure> failed = push_click(window, at))
    {
        return failed;
    }
    // Dear ImGui says that a field wants text one frame after it takes the focus.
    if (std::optional<source_failure> failed = draw_frame(window))
    {
        return failed;
    }
    if (!ImGui::GetIO().WantTextInput)
    {
        return source_failure{.message = "a click on a text field did not focus it"};
    }
    return std::nullopt;
}
}
