#include "inspection_lines.h"
#include "point_text.h"
#include "shown_result.h"
#include "vector_element.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/normalisation.h>
#include <skeleton_solver/solve_result.h>

#include <algorithm>
#include <cstddef>
#include <functional>
#include <optional>
#include <skeleton_solver_demo/index_lookup.h>
#include <skeleton_solver_demo/number_field.h>
#include <skeleton_solver_demo/session.h>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_demo::detail
{
template <typename Element>
[[nodiscard]] std::optional<std::reference_wrapper<Element const>>
find_stepped_element(std::vector<Element> const& elements, int id)
{
    std::optional<std::size_t> const at = find_index(id, elements.size());
    return at ? find_element(elements, *at) : std::nullopt;
}

[[nodiscard]] std::string make_edge_list_text(std::vector<skeleton_solver::edge_id> const& edges);
void append_interior_lines(skeleton_solver::graph const& stepped, skeleton_solver::edge_id selected,
                           inspection_lines& lines);

inspection_lines inspect(session const& shown, std::monostate)
{
    auto const result = find_current_result(shown);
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
    auto const held = stepped ? find_stepped_element(stepped->get().nodes, selected.value) : std::nullopt;
    if (!held)
    {
        return {name + " not in this step"};
    }
    skeleton_solver::node const& node = held->get();
    return {name, "position " + make_point_text(node.position), "in edges " + make_edge_list_text(node.in_edges.value),
            "out edges " + make_edge_list_text(node.out_edges.value)};
}

inspection_lines inspect(session const& shown, skeleton_solver::edge_id selected)
{
    std::string const name = "edge " + std::to_string(selected.value);
    auto const stepped = get_shown_graph(shown);
    auto const held = stepped ? find_stepped_element(stepped->get().edges, selected.value) : std::nullopt;
    if (!stepped || !held)
    {
        return {name + " not in this step"};
    }
    skeleton_solver::edge const& edge = held->get();
    inspection_lines lines{name, "source " + std::to_string(edge.source.value),
                           edge.target ? "target " + std::to_string(edge.target->value) : "target none",
                           "basis " + make_point_text(edge.basis)};
    append_interior_lines(stepped->get(), selected, lines);
    std::optional<double> const weight = find_exterior_weight(stepped->get(), selected);
    if (weight)
    {
        lines.push_back("weight " + format_number(*weight));
    }
    return lines;
}

std::optional<double> find_exterior_weight(skeleton_solver::graph const& stepped, skeleton_solver::edge_id selected)
{
    std::optional<std::size_t> const at = find_index(selected.value, stepped.exterior_weights.size());
    bool const is_exterior = at && selected.value < stepped.num_exterior_nodes;
    return is_exterior ? std::optional<double>{stepped.exterior_weights[*at]} : std::nullopt;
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
}
