#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/stepped_solve_result.h>

#include <cstddef>
#include <functional>
#include <optional>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/session.h>
#include <variant>

namespace skeleton_solver_demo
{
namespace detail
{
template <typename Alternative>
[[nodiscard]] std::optional<std::reference_wrapper<Alternative const>> find_shown(session const& shown)
{
    shown_outcome const outcome = get_shown_outcome(shown);
    if (!outcome || !std::holds_alternative<Alternative>(outcome->get()))
    {
        return std::nullopt;
    }
    return std::cref(std::get<Alternative>(outcome->get()));
}

// An opened case is unedited exactly when its history stands at its first state with no preview (demo 11).
[[nodiscard]] bool is_unedited_case(session const& shown);
// Nothing where no outcome is shown; a refusal has no snapshots.
[[nodiscard]] std::optional<std::size_t> get_shown_snapshot_count(session const& shown);
[[nodiscard]] selection get_diagnostic_selection(skeleton_solver::diagnostic const& reported);
// Writes in place, as GCC's -Wmaybe-uninitialized rejects the copy of a returned selection that holds only a loop.
void select_refused_element(selection& selected, skeleton_solver::input_refusal const& refused);
}

shown_origin get_shown_origin(session const& shown)
{
    bool const is_record_shown = shown.origin == shown_origin::recorded && detail::is_unedited_case(shown);
    return is_record_shown ? shown_origin::recorded : shown_origin::solved;
}

shown_outcome get_shown_outcome(session const& shown)
{
    if (!shown.opened.has_value() || get_shown_origin(shown) != shown_origin::recorded)
    {
        return std::nullopt;
    }
    return std::cref(shown.opened->outcome);
}

std::optional<std::reference_wrapper<skeleton_solver::graph const>> get_shown_graph(session const& shown)
{
    std::optional<std::reference_wrapper<skeleton_solver::stepped_solve_result const>> const stepped =
        detail::find_shown<skeleton_solver::stepped_solve_result>(shown);
    if (!stepped)
    {
        return std::nullopt;
    }
    skeleton_solver::stepped_solve_result const& outcome = stepped->get();
    bool const is_snapshot = shown.step.has_value() && shown.step->value < outcome.snapshots.size();
    return std::cref(is_snapshot ? outcome.snapshots[shown.step->value] : outcome.result.graph);
}

void show_step(session& changed, std::optional<snapshot_index> step)
{
    std::optional<std::size_t> const count = detail::get_shown_snapshot_count(changed);
    bool const is_past_last = step.has_value() && count.has_value() && step->value >= *count;
    changed.step = is_past_last ? std::nullopt : step;
}

void show_origin(session& changed, shown_origin origin)
{
    if (origin == shown_origin::recorded && !detail::is_unedited_case(changed))
    {
        return;
    }
    changed.origin = origin;
}

void select_element(session& changed, selection element)
{
    changed.selected = element;
}

void select_diagnostic(session& changed, std::size_t place)
{
    std::optional<std::reference_wrapper<skeleton_solver::stepped_solve_result const>> const stepped =
        detail::find_shown<skeleton_solver::stepped_solve_result>(changed);
    if (!stepped || place >= stepped->get().result.diagnostics.size())
    {
        return;
    }
    changed.selected = detail::get_diagnostic_selection(stepped->get().result.diagnostics[place]);
    changed.step = std::nullopt;
}

void select_refusal(session& changed)
{
    std::optional<std::reference_wrapper<skeleton_solver::input_refusal const>> const refused =
        detail::find_shown<skeleton_solver::input_refusal>(changed);
    if (!refused)
    {
        return;
    }
    detail::select_refused_element(changed.selected, refused->get());
}

namespace detail
{
bool is_unedited_case(session const& shown)
{
    return shown.opened.has_value() && !shown.preview.has_value() && shown.history.is_at_first_state();
}

std::optional<std::size_t> get_shown_snapshot_count(session const& shown)
{
    shown_outcome const outcome = get_shown_outcome(shown);
    if (!outcome)
    {
        return std::nullopt;
    }
    if (std::holds_alternative<skeleton_solver::input_refusal>(outcome->get()))
    {
        return std::size_t{0};
    }
    return std::get<skeleton_solver::stepped_solve_result>(outcome->get()).snapshots.size();
}

selection get_diagnostic_selection(skeleton_solver::diagnostic const& reported)
{
    if (!reported.causality)
    {
        return selection{};
    }
    return std::visit([](auto element) { return selection{element}; }, reported.causality->element_id);
}

void select_refused_element(selection& selected, skeleton_solver::input_refusal const& refused)
{
    if (!refused.loop)
    {
        selected = std::monostate{};
    }
    else if (!refused.index)
    {
        selected = *refused.loop;
    }
    else if (std::holds_alternative<skeleton_solver::input_vertex_index>(*refused.index))
    {
        selected =
            loop_vertex{.loop = *refused.loop, .vertex = std::get<skeleton_solver::input_vertex_index>(*refused.index)};
    }
    else
    {
        selected =
            loop_edge{.loop = *refused.loop, .edge = std::get<skeleton_solver::input_edge_index>(*refused.index)};
    }
}
}
}
