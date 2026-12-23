#include "find_shown.h"
#include "loop_site.h"

#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/vector2.h>

#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/edit.h>
#include <skeleton_solver_demo/number_field.h>
#include <skeleton_solver_demo/panel_queries.h>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/solve_input.h>
#include <string_view>
#include <variant>

namespace skeleton_solver_demo
{
bool is_unedited_case(session const& shown)
{
    return shown.opened.has_value() && !shown.preview.has_value() && shown.history.is_at_first_state();
}

std::optional<skeleton_solver::vector2> find_vertex_position(solve_input const& input, loop_vertex chosen)
{
    std::optional<detail::loop_site> const site = detail::find_site(input, chosen.loop, chosen.vertex.value);
    if (!site)
    {
        return std::nullopt;
    }
    return input.loops[site->loop.value].vertices[site->element.value];
}

bool holds_edge(solve_input const& input, loop_edge chosen)
{
    return detail::find_site(input, chosen.loop, chosen.edge.value).has_value();
}

std::optional<edge_weight> find_weight(solve_input const& input, loop_edge chosen)
{
    std::optional<detail::loop_site> const site = detail::find_site(input, chosen.loop, chosen.edge.value);
    if (!site || !detail::is_weighted(input.loops[site->loop.value]))
    {
        return std::nullopt;
    }
    return edge_weight{input.loops[site->loop.value].weights[site->element.value]};
}

std::optional<skeleton_solver::loop_index> find_selected_loop(selection chosen)
{
    if (std::holds_alternative<skeleton_solver::loop_index>(chosen))
    {
        return std::get<skeleton_solver::loop_index>(chosen);
    }
    if (std::holds_alternative<loop_vertex>(chosen))
    {
        return std::get<loop_vertex>(chosen).loop;
    }
    if (std::holds_alternative<loop_edge>(chosen))
    {
        return std::get<loop_edge>(chosen).loop;
    }
    return std::nullopt;
}

std::optional<std::size_t> find_first_failed_snapshot(session const& shown)
{
    auto const stepped = detail::find_current<skeleton_solver::stepped_solve_result>(shown);
    return stepped ? stepped->get().first_failed_snapshot : std::nullopt;
}

std::optional<entered_floor> parse_floor(std::string_view text)
{
    if (text.empty())
    {
        return entered_floor{.value = std::nullopt};
    }
    std::optional<double> const number = parse_number(text);
    return number ? std::optional{entered_floor{.value = number}} : std::nullopt;
}
}
