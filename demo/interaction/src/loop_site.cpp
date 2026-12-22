#include "loop_site.h"

#include <skeleton_solver/input_refusal.h>

#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/index_lookup.h>
#include <skeleton_solver_demo/solve_input.h>

namespace skeleton_solver_demo::detail
{
std::optional<loop_site> find_site(solve_input const& input, skeleton_solver::loop_index loop, int element)
{
    std::optional<std::size_t> const loop_at = find_index(loop.value, input.loops.size());
    if (!loop_at)
    {
        return std::nullopt;
    }
    std::optional<std::size_t> const element_at = find_index(element, input.loops[*loop_at].vertices.size());
    if (!element_at)
    {
        return std::nullopt;
    }
    return loop_site{.loop = loop_slot{*loop_at}, .element = element_slot{*element_at}};
}

bool is_weighted(input_loop const& loop)
{
    return !loop.weights.empty() && loop.weights.size() == loop.vertices.size();
}

element_slot get_insertion_slot(loop_site const& site)
{
    return element_slot{site.element.value + 1};
}
}
