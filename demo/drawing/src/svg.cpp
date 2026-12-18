#include "element_class.h"
#include "graph_elements.h"
#include "number_text.h"
#include "page.h"
#include "panel_canvas.h"
#include "panel_units.h"
#include "report.h"
#include "spellings.h"

#include <skeleton_solver/graph.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/stepped_solve_result.h>

#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/panel_view.h>
#include <skeleton_solver_demo/scene.h>
#include <skeleton_solver_demo/svg.h>
#include <span>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver_demo
{
namespace detail
{
[[nodiscard]] labelled_panel make_empty_panel(std::string label, panel_size size,
                                              std::optional<panel_view> const& view);
[[nodiscard]] labelled_panel draw_refused_panel(input_loops const& loops, std::optional<panel_view> const& view,
                                                skeleton_solver::input_refusal const& refusal);
[[nodiscard]] labelled_panel draw_result_panel(input_loops const& loops, std::optional<panel_view> const& view,
                                               skeleton_solver::stepped_solve_result const& stepped);
[[nodiscard]] std::vector<labelled_panel> draw_step_panels(input_loops const& loops,
                                                           std::optional<panel_view> const& view,
                                                           skeleton_solver::stepped_solve_result const& stepped);
[[nodiscard]] labelled_panel draw_step_panel(input_loops const& loops, std::optional<panel_view> const& view,
                                             skeleton_solver::stepped_solve_result const& stepped, std::size_t step);
void draw_graph_panel(panel_canvas& canvas, input_loops const& loops, skeleton_solver::graph const& graph,
                      panel_history const& history);
void draw_failed_ground(panel_canvas& canvas);
}

std::string draw_svg(scene const& drawn)
{
    std::optional<panel_view> const view = fit_view(drawn);
    std::vector<std::string> const report = detail::compose_report(drawn, view);
    if (std::holds_alternative<skeleton_solver::input_refusal>(drawn.outcome))
    {
        auto const& refusal = std::get<skeleton_solver::input_refusal>(drawn.outcome);
        return detail::compose_page(report, detail::draw_refused_panel(drawn.loops, view, refusal), {});
    }
    auto const& stepped = std::get<skeleton_solver::stepped_solve_result>(drawn.outcome);
    return detail::compose_page(report, detail::draw_result_panel(drawn.loops, view, stepped),
                                detail::draw_step_panels(drawn.loops, view, stepped));
}

namespace detail
{
labelled_panel make_empty_panel(std::string label, panel_size size, std::optional<panel_view> const& view)
{
    return labelled_panel{
        .label = std::move(label),
        .canvas = {.view = view.value_or(panel_view{}), .size = size, .elements = {}, .not_drawn = {}, .outside = {}}};
}

// With no view nothing is drawn and nothing is counted, here and in the other panels.
labelled_panel draw_refused_panel(input_loops const& loops, std::optional<panel_view> const& view,
                                  skeleton_solver::input_refusal const& refusal)
{
    labelled_panel panel = make_empty_panel("input", panel_size::large, view);
    if (view)
    {
        draw_input_edges(panel.canvas, loops);
        draw_input_vertices(panel.canvas, loops);
        draw_refusal_mark(panel.canvas, loops, refusal);
    }
    return panel;
}

labelled_panel draw_result_panel(input_loops const& loops, std::optional<panel_view> const& view,
                                 skeleton_solver::stepped_solve_result const& stepped)
{
    labelled_panel panel = make_empty_panel("result", panel_size::large, view);
    if (!view)
    {
        return panel;
    }
    draw_graph_panel(panel.canvas, loops, stepped.result.graph,
                     panel_history{.stub = element_class::unresolved, .before = std::nullopt});
    draw_diagnostic_marks(panel.canvas, stepped.result);
    // A failed step that no snapshot holds has no panel to colour.
    bool const names_no_step =
        stepped.first_failed_snapshot && *stepped.first_failed_snapshot >= stepped.snapshots.size();
    if (names_no_step)
    {
        count_not_drawn(panel.canvas);
    }
    return panel;
}

std::vector<labelled_panel> draw_step_panels(input_loops const& loops, std::optional<panel_view> const& view,
                                             skeleton_solver::stepped_solve_result const& stepped)
{
    std::vector<labelled_panel> panels;
    for (std::size_t step = 0; step < stepped.snapshots.size(); ++step)
    {
        panels.push_back(draw_step_panel(loops, view, stepped, step));
    }
    return panels;
}

labelled_panel draw_step_panel(input_loops const& loops, std::optional<panel_view> const& view,
                               skeleton_solver::stepped_solve_result const& stepped, std::size_t step)
{
    labelled_panel panel = make_empty_panel("step " + make_integer_text(step), panel_size::step, view);
    if (!view)
    {
        return panel;
    }
    if (stepped.first_failed_snapshot == step)
    {
        draw_failed_ground(panel.canvas);
    }
    std::optional<std::span<skeleton_solver::edge const>> before;
    if (step > 0)
    {
        before = std::span{stepped.snapshots[step - 1].edges};
    }
    draw_graph_panel(panel.canvas, loops, stepped.snapshots[step],
                     panel_history{.stub = element_class::open, .before = before});
    return panel;
}

void draw_graph_panel(panel_canvas& canvas, input_loops const& loops, skeleton_solver::graph const& graph,
                      panel_history const& history)
{
    draw_input_edges(canvas, loops);
    draw_interior_edges(canvas, graph, history);
    draw_input_vertices(canvas, loops);
}

void draw_failed_ground(panel_canvas& canvas)
{
    canvas.elements += "<rect class=\"";
    canvas.elements += spell(element_class::failed);
    canvas.elements += R"(" x="0" y="0")";
    append_attribute(canvas.elements, "width", units_across_panel);
    append_attribute(canvas.elements, "height", units_across_panel);
    canvas.elements += "/>\n";
}
}
}
