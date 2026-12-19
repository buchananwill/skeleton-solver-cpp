#include "graph_elements.h"
#include "input_elements.h"
#include "number_text.h"
#include "page.h"
#include "panel_canvas.h"
#include "report.h"

#include <skeleton_solver/graph.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/stepped_solve_result.h>

#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/edge_class.h>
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
// Each panel with its label and size, and nothing drawn in it.
[[nodiscard]] std::vector<labelled_panel> make_blank_panels(skeleton_solver::stepped_solve_outcome const& outcome);
[[nodiscard]] labelled_panel make_blank_panel(std::string label, panel_size size);
[[nodiscard]] panel_drawing make_blank_drawing(panel_size size);
void draw_panels(std::vector<labelled_panel>& panels, panel_view view, scene const& drawn);
[[nodiscard]] panel_drawing draw_refused_panel(panel_view view, input_loops const& loops,
                                               skeleton_solver::input_refusal const& refusal);
[[nodiscard]] panel_drawing draw_result_panel(panel_view view, input_loops const& loops,
                                              skeleton_solver::stepped_solve_result const& stepped);
[[nodiscard]] panel_drawing draw_step_panel(panel_view view, input_loops const& loops,
                                            skeleton_solver::stepped_solve_result const& stepped, std::size_t step);
void draw_graph_panel(panel_canvas& canvas, input_loops const& loops, skeleton_solver::graph const& graph,
                      previous_edges before);
}

std::string draw_svg(scene const& drawn)
{
    std::optional<panel_view> const view = fit_view(drawn);
    std::vector<detail::labelled_panel> panels = detail::make_blank_panels(drawn.outcome);
    // With no view nothing is drawn and nothing is counted.
    if (view)
    {
        detail::draw_panels(panels, *view, drawn);
    }
    return detail::compose_page(detail::compose_report(drawn, view), panels);
}

namespace detail
{
std::vector<labelled_panel> make_blank_panels(skeleton_solver::stepped_solve_outcome const& outcome)
{
    if (std::holds_alternative<skeleton_solver::input_refusal>(outcome))
    {
        return {make_blank_panel("input", panel_size::large)};
    }
    std::vector<labelled_panel> panels{make_blank_panel("result", panel_size::large)};
    std::size_t const steps = std::get<skeleton_solver::stepped_solve_result>(outcome).snapshots.size();
    for (std::size_t step = 0; step < steps; ++step)
    {
        panels.push_back(make_blank_panel("step " + make_integer_text(step), panel_size::step));
    }
    return panels;
}

labelled_panel make_blank_panel(std::string label, panel_size size)
{
    return labelled_panel{.label = std::move(label), .drawing = make_blank_drawing(size)};
}

panel_drawing make_blank_drawing(panel_size size)
{
    return panel_drawing{.size = size, .elements = {}, .not_drawn = {}, .outside = {}};
}

void draw_panels(std::vector<labelled_panel>& panels, panel_view view, scene const& drawn)
{
    if (std::holds_alternative<skeleton_solver::input_refusal>(drawn.outcome))
    {
        auto const& refusal = std::get<skeleton_solver::input_refusal>(drawn.outcome);
        panels.front().drawing = draw_refused_panel(view, drawn.loops, refusal);
        return;
    }
    auto const& stepped = std::get<skeleton_solver::stepped_solve_result>(drawn.outcome);
    panels.front().drawing = draw_result_panel(view, drawn.loops, stepped);
    for (std::size_t step = 0; step < stepped.snapshots.size(); ++step)
    {
        panels[step + 1].drawing = draw_step_panel(view, drawn.loops, stepped, step);
    }
}

panel_drawing draw_refused_panel(panel_view view, input_loops const& loops,
                                 skeleton_solver::input_refusal const& refusal)
{
    panel_canvas canvas{.view = view, .drawing = make_blank_drawing(panel_size::large)};
    draw_input_edges(canvas, loops);
    draw_input_vertices(canvas, loops);
    draw_refusal_mark(canvas, loops, refusal);
    return std::move(canvas.drawing);
}

panel_drawing draw_result_panel(panel_view view, input_loops const& loops,
                                skeleton_solver::stepped_solve_result const& stepped)
{
    panel_canvas canvas{.view = view, .drawing = make_blank_drawing(panel_size::large)};
    draw_graph_panel(canvas, loops, stepped.result.graph, std::nullopt);
    draw_diagnostic_marks(canvas, stepped.result);
    // A failed step that no snapshot holds has no panel to colour.
    bool const names_no_step =
        stepped.first_failed_snapshot && *stepped.first_failed_snapshot >= stepped.snapshots.size();
    if (names_no_step)
    {
        count_not_drawn(canvas);
    }
    return std::move(canvas.drawing);
}

panel_drawing draw_step_panel(panel_view view, input_loops const& loops,
                              skeleton_solver::stepped_solve_result const& stepped, std::size_t step)
{
    panel_canvas canvas{.view = view, .drawing = make_blank_drawing(panel_size::step)};
    if (stepped.first_failed_snapshot == step)
    {
        draw_failed_ground(canvas);
    }
    previous_edges const before =
        step > 0 ? previous_edges{std::span{stepped.snapshots[step - 1].edges}} : std::nullopt;
    draw_graph_panel(canvas, loops, stepped.snapshots[step], before);
    return std::move(canvas.drawing);
}

void draw_graph_panel(panel_canvas& canvas, input_loops const& loops, skeleton_solver::graph const& graph,
                      previous_edges before)
{
    draw_input_edges(canvas, loops);
    draw_interior_edges(canvas, graph, before);
    draw_input_vertices(canvas, loops);
}
}
}
