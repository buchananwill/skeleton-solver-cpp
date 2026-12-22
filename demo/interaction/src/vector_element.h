#pragma once

#include <cstddef>
#include <functional>
#include <optional>
#include <vector>

namespace skeleton_solver_demo::detail
{
// The element at that place, or nothing where the vector holds none there.
template <typename Element>
[[nodiscard]] std::optional<std::reference_wrapper<Element const>> find_element(std::vector<Element> const& elements,
                                                                                std::size_t place)
{
    if (place >= elements.size())
    {
        return std::nullopt;
    }
    return std::cref(elements[place]);
}
}
