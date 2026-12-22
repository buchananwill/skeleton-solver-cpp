#include "inspection_lines.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/normalisation.h>
#include <skeleton_solver/solve_result.h>

#include <algorithm>
#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/index_lookup.h>
#include <skeleton_solver_demo/number_field.h>
#include <skeleton_solver_demo/session.h>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_demo::detail
{
[[nodiscard]] std::string make_edge_list_text(std::vector<skeleton_solver::edge_id> const& edges);
void append_interior_lines(skeleton_solver::graph const& stepped, skeleton_solver::edge_id selected,
                           inspection_lines& lines);
void append_exterior_weight_line(skeleton_solver::graph const& stepped, skeleton_solver::edge_id selected,
                                 inspection_lines& lines);

inspection_lines inspect(session const& shown, std::monostate)
{
    auto const result = find_shown_result(shown);
    auto const stepped = get_shown_graph(shown);
    if (!result || !stepped)
    {
        return {};
    }
    skeleton_solver::normalisation const& normalised = result->get().normalisation;
    return {"normalisation centre " + make_point_text(normalised.centre),
            "normalisation to unit " + format_number(normalised.to_unit_scale.value),
            "normalisation from unit " + format_number(normalised.from_unit_scale.value),
            normalised.degenerate_extent ? "normalisation degenerate extent yes" : "normalisation degenerate extent no",
            result->get().complete ? "complete yes" : "complete no",
            "nodes " + std::to_string(stepped->get().nodes.size()),
            "edges " + std::to_string(stepped->get().edges.size())};
}

inspection_lines inspect(session const& shown, skeleton_solver::node_id selected)
{
    std::string const name = "node " + std::to_string(selected.value);
    auto const stepped = get_shown_graph(shown);
    std::optional<std::size_t> const at =
        stepped ? find_index(selected.value, stepped->get().nodes.size()) : std::nullopt;
    if (!at)
    {
        return {name + " not in this step"};
    }
    skeleton_solver::node const& held = stepped->get().nodes[*at];
    return {name, "position " + make_point_text(held.position), "in edges " + make_edge_list_text(held.in_edges.value),
            "out edges " + make_edge_list_text(held.out_edges.value)};
}

inspection_lines inspect(session const& shown, skeleton_solver::edge_id selected)
{
    std::string const name = "edge " + std::to_string(selected.value);
    auto const stepped = get_shown_graph(shown);
    std::optional<std::size_t> const at =
        stepped ? find_index(selected.value, stepped->get().edges.size()) : std::nullopt;
    if (!at)
    {
        return {name + " not in this step"};
    }
    skeleton_solver::edge const& held = stepped->get().edges[*at];
    inspection_lines lines{name, "source " + std::to_string(held.source.value),
                           held.target ? "target " + std::to_string(held.target->value) : "target none",
                           "basis " + make_point_text(held.basis)};
    append_interior_lines(stepped->get(), selected, lines);
    append_exterior_weight_line(stepped->get(), selected, lines);
    return lines;
}

std::string make_edge_list_text(std::vector<skeleton_solver::edge_id> const& edges)
{
    if (edges.empty())
    {
        return "none";
    }
    std::string text;
    for (skeleton_solver::edge_id const edge : edges)
    {
        if (!text.empty())
        {
            text += ", ";
        }
        text += std::to_string(edge.value);
    }
    return text;
}

void append_interior_lines(skeleton_solver::graph const& stepped, skeleton_solver::edge_id selected,
                           inspection_lines& lines)
{
    auto const found =
        std::ranges::find_if(stepped.interior_edges, [selected](skeleton_solver::interior_edge const& held) {
            return held.edge_id == selected;
        });
    if (found == stepped.interior_edges.end())
    {
        return;
    }
    lines.push_back("clockwise parent " + std::to_string(found->clockwise_parent.value.value));
    lines.push_back("widdershins parent " + std::to_string(found->widdershins_parent.value.value));
    lines.emplace_back(found->culled ? "culled yes" : "culled no");
    lines.push_back(found->max_offset ? "max offset " + format_number(found->max_offset->value) : "max offset none");
}

void append_exterior_weight_line(skeleton_solver::graph const& stepped, skeleton_solver::edge_id selected,
                                 inspection_lines& lines)
{
    std::optional<std::size_t> const at = find_index(selected.value, stepped.exterior_weights.size());
    bool const is_exterior = at && selected.value < stepped.num_exterior_nodes;
    if (is_exterior)
    {
        lines.push_back("weight " + format_number(stepped.exterior_weights[*at]));
    }
}
}
