#include "panel_widgets.h"
#include "panels.h"
#include "viewer_state.h"

#include <imgui.h>
#include <skeleton_solver_demo/inspection.h>
#include <skeleton_solver_demo/report_line.h>
#include <skeleton_solver_demo/session.h>
#include <variant>
#include <vector>

namespace skeleton_solver_demo::detail
{
void press_line(session& changed, std::monostate);
void press_line(session& changed, diagnostic_place pressed);
void press_line(session& changed, refusal_place);
void press_target(session& changed, report_target selects);

void draw_report_panel(viewer_state& state)
{
    ImGui::SeparatorText("report");
    std::vector<report_line> const lines = compose_report(state.current, state.listed);
    for (report_line const& line : lines)
    {
        draw_wrapped_text(line.text);
        if (ImGui::IsItemClicked())
        {
            press_target(state.current, line.selects);
        }
    }
}

void press_target(session& changed, report_target selects)
{
    std::visit([&changed](auto pressed) { press_line(changed, pressed); }, selects);
}

void press_line(session&, std::monostate) {}

void press_line(session& changed, diagnostic_place pressed)
{
    select_diagnostic(changed, pressed.value);
}

void press_line(session& changed, refusal_place)
{
    select_refusal(changed);
}
}
