#include "id_count.h"
#include "input_emphasis.h"
#include "shown_result.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/loop_map.h>
#include <skeleton_solver/stepped_solve_result.h>

#include <algorithm>
#include <cstddef>
#include <optional>
#include <ranges>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/input_selection.h>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/session.h>
#include <variant>
#include <vector>

namespace skeleton_solver_demo
{
namespace detail
{
[[nodiscard]] std::optional<loop_vertex> find_haloed_vertex(shown_solve solve, selection const& selected);
[[nodiscard]] std::optional<loop_edge> find_haloed_edge(shown_solve solve, selection const& selected);
}

selection get_input_selection(session const& shown)
{
    std::optional<detail::shown_solve> const solve = detail::find_current_solve(shown);
    if (!solve)
    {
        return shown.selected;
    }
    if (std::holds_alternative<skeleton_solver::node_id>(shown.selected))
    {
        std::optional<loop_vertex> const vertex = detail::find_haloed_vertex(*solve, shown.selected);
        return vertex ? selection{*vertex} : shown.selected;
    }
    if (std::holds_alternative<skeleton_solver::edge_id>(shown.selected))
    {
        std::optional<loop_edge> const edge = detail::find_haloed_edge(*solve, shown.selected);
        return edge ? selection{*edge} : shown.selected;
    }
    return shown.selected;
}

namespace detail
{
std::optional<loop_vertex> find_haloed_vertex(shown_solve solve, selection const& selected)
{
    std::vector<skeleton_solver::loop_map> const& maps = solve.stepped.get().result.loop_maps;
    for (int loop = 0; loop < get_id_count(maps.size()); ++loop)
    {
        skeleton_solver::loop_index const held{loop};
        auto const vertices =
            std::views::iota(0, get_id_count(maps[static_cast<std::size_t>(loop)].vertex_to_node.size()));
        auto const found = std::ranges::find_if(vertices, [solve, &selected, held](int vertex) {
            loop_vertex const drawn{.loop = held, .vertex = skeleton_solver::input_vertex_index{vertex}};
            return get_vertex_emphasis(solve, selected, drawn) == emphasis::selected;
        });
        if (found != vertices.end())
        {
            return loop_vertex{.loop = held, .vertex = skeleton_solver::input_vertex_index{*found}};
        }
    }
    return std::nullopt;
}

std::optional<loop_edge> find_haloed_edge(shown_solve solve, selection const& selected)
{
    std::vector<skeleton_solver::loop_map> const& maps = solve.stepped.get().result.loop_maps;
    for (int loop = 0; loop < get_id_count(maps.size()); ++loop)
    {
        skeleton_solver::loop_index const held{loop};
        auto const edges = std::views::iota(0, get_id_count(maps[static_cast<std::size_t>(loop)].edge_to_edge.size()));
        auto const found = std::ranges::find_if(edges, [solve, &selected, held](int edge) {
            loop_edge const drawn{.loop = held, .edge = skeleton_solver::input_edge_index{edge}};
            return get_edge_emphasis(solve, selected, drawn) == emphasis::selected;
        });
        if (found != edges.end())
        {
            return loop_edge{.loop = held, .edge = skeleton_solver::input_edge_index{*found}};
        }
    }
    return std::nullopt;
}
}
}
