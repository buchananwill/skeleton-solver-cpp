#include "fp_guard.h"

#include "solve_arcs.h"

#include "segment.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <set>
#include <skeleton_solver_oracle/case_record.h>
#include <string>
#include <utility>
#include <vector>

namespace skeleton_solver_tests::detail
{
inline constexpr double relative_rounding = 1e-9;

rounding_bar make_rounding_bar(skeleton_solver_oracle::case_input const& input)
{
    double extent = 1;
    for (skeleton_solver_oracle::case_loop const& given : input.loops)
    {
        for (skeleton_solver::vector2 const vertex : given.vertices)
        {
            extent = std::max({extent, std::fabs(vertex.x), std::fabs(vertex.y)});
        }
    }
    return rounding_bar{relative_rounding * extent};
}

std::vector<solve_arc> list_solve_arcs(skeleton_solver::graph const& solved)
{
    std::vector<solve_arc> arcs;
    std::set<std::pair<int, int>> seen;
    for (skeleton_solver::interior_edge const& interior : solved.interior_edges)
    {
        skeleton_solver::edge const& travelled = solved.edges[static_cast<std::size_t>(interior.edge_id.value)];
        bool const is_arc = !interior.culled && travelled.target && travelled.target->value != travelled.source.value;
        if (is_arc && seen.insert(std::minmax(travelled.source.value, travelled.target->value)).second)
        {
            arcs.push_back({.source = travelled.source,
                            .target = *travelled.target,
                            .line = {.start =
                                         skeleton_solver::detail::segment_start{
                                             solved.nodes[static_cast<std::size_t>(travelled.source.value)].position},
                                     .end = skeleton_solver::detail::segment_end{
                                         solved.nodes[static_cast<std::size_t>(travelled.target->value)].position}}});
        }
    }
    return arcs;
}

std::string spell(solve_arc arc)
{
    return std::to_string(arc.source.value) + "-" + std::to_string(arc.target.value);
}
}

#include "fp_guard_end.h"
