#include "disableable_button.h"
#include "key_focus.h"
#include "panels.h"
#include "step_positions.h"
#include "viewer_state.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <imgui.h>
#include <limits>
#include <optional>
#include <skeleton_solver_demo/session.h>
#include <string>

namespace skeleton_solver_demo::detail
{
struct step_key
{
    ImGuiKey key;
    step_move move;
};

inline constexpr std::array<step_key, 4> step_keys{{
    {.key = ImGuiKey_LeftArrow, .move = step_move::back},
    {.key = ImGuiKey_RightArrow, .move = step_move::forward},
    {.key = ImGuiKey_Home, .move = step_move::first},
    {.key = ImGuiKey_End, .move = step_move::last},
}};

// A guess: the spec gives no figure for the slider's width, and none is measured.
inline constexpr float guessed_slider_share = 0.5F;

[[nodiscard]] std::string get_move_label(step_move move);
[[nodiscard]] int get_slider_value(std::size_t value);
void handle_step_keys(session& shown, snapshot_count count);
void draw_step_button(session& shown, step_move move, snapshot_count count);
void draw_step_slider(session& shown, snapshot_count count);

void draw_step_bar(viewer_state& state)
{
    snapshot_count const count = get_snapshot_count(state.current);
    handle_step_keys(state.current, count);
    ImGui::BeginDisabled(count.value == 0);
    draw_step_button(state.current, step_move::first, count);
    ImGui::SameLine();
    draw_step_button(state.current, step_move::back, count);
    ImGui::SameLine();
    draw_step_slider(state.current, count);
    ImGui::SameLine();
    draw_step_button(state.current, step_move::forward, count);
    ImGui::SameLine();
    draw_step_button(state.current, step_move::last, count);
    ImGui::SameLine();
    ImGui::TextUnformatted(make_position_text(state.current.step, count).c_str());
    ImGui::EndDisabled();
}

std::string get_move_label(step_move move)
{
    switch (move)
    {
    case step_move::first:
        return "first";
    case step_move::back:
        return "back";
    case step_move::forward:
        return "forward";
    case step_move::last:
        return "last";
    }
    return "";
}

int get_slider_value(std::size_t value)
{
    return static_cast<int>((std::min)(value, static_cast<std::size_t>((std::numeric_limits<int>::max)())));
}

// Without a snapshot the bar is disabled, keys included, and the session keeps the step it holds (demo 33).
void handle_step_keys(session& shown, snapshot_count count)
{
    bool const is_listening = count.value > 0 && may_keys_act();
    if (!is_listening)
    {
        return;
    }
    for (step_key const& bound : step_keys)
    {
        if (ImGui::IsKeyPressed(bound.key))
        {
            show_step(shown, move_step(shown.step, bound.move, count));
        }
    }
}

// Disabled where the move would leave the position as it is: first and back at snapshot 0, forward and last at the
// result (viewer 35).
void draw_step_button(session& shown, step_move move, snapshot_count count)
{
    std::optional<snapshot_index> const moved = move_step(shown.step, move, count);
    bool const is_still = get_step_position(moved, count) == get_step_position(shown.step, count);
    if (draw_disableable_button(get_move_label(move), is_still ? button_state::disabled : button_state::enabled))
    {
        show_step(shown, moved);
    }
}

void draw_step_slider(session& shown, snapshot_count count)
{
    int position = get_slider_value(get_step_position(shown.step, count).value);
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x * guessed_slider_share);
    if (ImGui::SliderInt("##step", &position, 0, get_slider_value(count.value), "",
                         ImGuiSliderFlags_NoInput | ImGuiSliderFlags_AlwaysClamp))
    {
        show_step(shown, get_step_at(step_position{static_cast<std::size_t>((std::max)(position, 0))}, count));
    }
}
}
