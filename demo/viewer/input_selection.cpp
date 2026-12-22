#include "input_selection.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/loop_map.h>
#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/stepped_solve_result.h>

#include <algorithm>
#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/session.h>
#include <variant>
#include <vector>

namespace skeleton_solver_demo::detail
{
[[nodiscard]] std::optional<loop_vertex> find_mapped_vertex(std::vector<skeleton_solver::loop_map> const& maps,
                                                            skeleton_solver::node_id node);
[[nodiscard]] std::optional<loop_edge> find_mapped_edge(std::vector<skeleton_solver::loop_map> const& maps,
                                                        skeleton_solver::edge_id edge);

selection get_input_selection(session const& shown)
{
    shown_outcome const outcome = get_shown_outcome(shown);
    bool const is_solve = outcome && std::holds_alternative<skeleton_solver::stepped_solve_result>(outcome->get());
    if (!is_solve)
    {
        return shown.selected;
    }
    std::vector<skeleton_solver::loop_map> const& maps =
        std::get<skeleton_solver::stepped_solve_result>(outcome->get()).result.loop_maps;
    if (std::holds_alternative<skeleton_solver::node_id>(shown.selected))
    {
        std::optional<loop_vertex> const vertex =
            find_mapped_vertex(maps, std::get<skeleton_solver::node_id>(shown.selected));
        return vertex ? selection{*vertex} : shown.selected;
    }
    if (std::holds_alternative<skeleton_solver::edge_id>(shown.selected))
    {
        std::optional<loop_edge> const edge =
            find_mapped_edge(maps, std::get<skeleton_solver::edge_id>(shown.selected));
        return edge ? selection{*edge} : shown.selected;
    }
    return shown.selected;
}

std::optional<loop_vertex> find_mapped_vertex(std::vector<skeleton_solver::loop_map> const& maps,
                                              skeleton_solver::node_id node)
{
    for (std::size_t loop = 0; loop < maps.size(); ++loop)
    {
        auto const found = std::ranges::find(maps[loop].vertex_to_node, std::optional{node});
        if (found != maps[loop].vertex_to_node.end())
        {
            auto const at = static_cast<int>(found - maps[loop].vertex_to_node.begin());
            return loop_vertex{.loop = skeleton_solver::loop_index{static_cast<int>(loop)},
                               .vertex = skeleton_solver::input_vertex_index{at}};
        }
    }
    return std::nullopt;
}

std::optional<loop_edge> find_mapped_edge(std::vector<skeleton_solver::loop_map> const& maps,
                                          skeleton_solver::edge_id edge)
{
    for (std::size_t loop = 0; loop < maps.size(); ++loop)
    {
        auto const found = std::ranges::find(maps[loop].edge_to_edge, edge);
        if (found != maps[loop].edge_to_edge.end())
        {
            auto const at = static_cast<int>(found - maps[loop].edge_to_edge.begin());
            return loop_edge{.loop = skeleton_solver::loop_index{static_cast<int>(loop)},
                             .edge = skeleton_solver::input_edge_index{at}};
        }
    }
    return std::nullopt;
}
}
