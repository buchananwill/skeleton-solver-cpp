#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>

#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/edge_class.h>
#include <skeleton_solver_demo/element_class.h>
#include <skeleton_solver_demo/index_lookup.h>

namespace skeleton_solver_demo
{
namespace detail
{
[[nodiscard]] bool is_newly_targeted(previous_edges before, skeleton_solver::edge_id id,
                                     skeleton_solver::node_id target);
}

std::optional<element_class> classify_interior_edge(skeleton_solver::edge shown, skeleton_solver::interior_edge record,
                                                    previous_edges before, shown_moment moment)
{
    if (!shown.target)
    {
        if (record.culled)
        {
            return std::nullopt;
        }
        return moment == shown_moment::result ? element_class::unresolved : element_class::open;
    }
    if (record.culled)
    {
        return element_class::culled;
    }
    bool const is_new = detail::is_newly_targeted(before, record.edge_id, *shown.target);
    return is_new ? element_class::newly_targeted : element_class::skeleton;
}

namespace detail
{
bool is_newly_targeted(previous_edges before, skeleton_solver::edge_id id, skeleton_solver::node_id target)
{
    if (!before)
    {
        return false;
    }
    std::optional<std::size_t> const at = find_index(id.value, before->size());
    bool const had_target = at && (*before)[*at].target == target;
    return !had_target;
}
}
}
