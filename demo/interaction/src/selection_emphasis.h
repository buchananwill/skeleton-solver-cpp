#pragma once

#include <optional>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/selection.h>
#include <variant>

namespace skeleton_solver_demo::detail
{
template <typename Element>
[[nodiscard]] bool is_selection(selection const& selected, std::optional<Element> element)
{
    return element && std::holds_alternative<Element>(selected) && std::get<Element>(selected) == *element;
}

// Selected where the selection is any of these, each being what would select the thing drawn.
template <typename... Elements>
[[nodiscard]] emphasis get_emphasis(selection const& selected, Elements... elements)
{
    bool const is_selected = (is_selection(selected, std::optional{elements}) || ...);
    return is_selected ? emphasis::selected : emphasis::none;
}
}
