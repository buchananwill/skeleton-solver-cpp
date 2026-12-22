#include "fp_guard.h"

#include "unaccepted_edges.h"

#include "edge_queries.h"
#include "skeleton_solver/element_ids.h"
#include "solver_state.h"

#include <algorithm>
#include <iterator>
#include <span>
#include <vector>

namespace skeleton_solver::detail
{
std::vector<edge_id> find_unaccepted(solver_state const& state, std::span<edge_id const> members)
{
    std::vector<edge_id> unaccepted;
    std::ranges::copy_if(members, std::back_inserter(unaccepted),
                         [&state](edge_id member) { return !is_accepted(state, member); });
    return unaccepted;
}
}

#include "fp_guard_end.h"
