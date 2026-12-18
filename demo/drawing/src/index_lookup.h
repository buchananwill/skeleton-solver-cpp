#pragma once

#include <cstddef>
#include <optional>
#include <variant>

namespace skeleton_solver_demo::detail
{
// The index an id names among `count` elements, or nothing where it names none.
[[nodiscard]] std::optional<std::size_t> find_index(int id, std::size_t count);

// The number of whichever id the variant holds.
template <typename... Ids>
[[nodiscard]] int get_value(std::variant<Ids...> named)
{
    return std::visit([](auto id) { return id.value; }, named);
}
}
