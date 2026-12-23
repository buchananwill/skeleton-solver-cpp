#include "refused_element.h"

#include <skeleton_solver/input_refusal.h>

#include <skeleton_solver_demo/selection.h>
#include <variant>

namespace skeleton_solver_demo::detail
{
void set_refused_element(selection& element, skeleton_solver::input_refusal const& refused)
{
    bool const is_nothing_named = !refused.loop && !refused.index;
    if (is_nothing_named)
    {
        element = std::monostate{};
        return;
    }
    skeleton_solver::loop_index const loop = refused.loop.value_or(skeleton_solver::loop_index{0});
    if (!refused.index)
    {
        element = loop;
    }
    else if (std::holds_alternative<skeleton_solver::input_vertex_index>(*refused.index))
    {
        element = loop_vertex{.loop = loop, .vertex = std::get<skeleton_solver::input_vertex_index>(*refused.index)};
    }
    else
    {
        element = loop_edge{.loop = loop, .edge = std::get<skeleton_solver::input_edge_index>(*refused.index)};
    }
}
}
