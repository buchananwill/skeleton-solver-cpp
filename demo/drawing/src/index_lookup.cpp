#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/index_lookup.h>
#include <utility>

namespace skeleton_solver_demo
{
std::optional<std::size_t> find_index(int id, std::size_t count)
{
    bool const is_beyond = id < 0 || std::cmp_greater_equal(id, count);
    if (is_beyond)
    {
        return std::nullopt;
    }
    return static_cast<std::size_t>(id);
}
}
