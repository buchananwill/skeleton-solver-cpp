#include "solve_invariants.h"

#include "solve_causality_oracles.h"
#include "solve_index_invariants.h"
#include "solve_topology_invariants.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/solve_result.h>

#include <cstddef>
#include <iterator>
#include <skeleton_solver_oracle/diagnostic_names.h>
#include <string>
#include <vector>

namespace skeleton_solver_tests
{
namespace detail
{
[[nodiscard]] std::vector<std::string> find_status_breaches(skeleton_solver::solve_result const& result);
void append_findings(std::vector<std::string>& found, std::vector<std::string> more);
}

std::vector<std::string> find_unsoundness(skeleton_solver::solve_result const& result,
                                          skeleton_solver::perceptual_floor_length floor)
{
    std::vector<std::string> found = detail::find_status_breaches(result);
    std::vector<std::string> const out_of_range = detail::find_range_breaches(result.graph);
    // Every later rule reads ids unchecked, so a graph that breaks the ranges is read no further.
    if (!out_of_range.empty())
    {
        detail::append_findings(found, out_of_range);
        return found;
    }
    detail::append_findings(found, detail::find_adjacency_breaches(result.graph));
    detail::append_findings(found, detail::find_culling_breaches(result.graph));
    detail::append_findings(found, detail::find_connectivity_breaches(result.graph));
    detail::append_findings(found, detail::find_face_breaches(result.graph));
    detail::append_findings(found,
                            detail::find_causality_breaches(result.graph, floor, result.normalisation.to_unit_scale));
    return found;
}

namespace detail
{
std::vector<std::string> find_status_breaches(skeleton_solver::solve_result const& result)
{
    std::vector<std::string> found;
    if (!result.complete)
    {
        found.emplace_back("the solve is not complete");
    }
    for (std::size_t at = 0; at < result.diagnostics.size(); ++at)
    {
        skeleton_solver::diagnostic_kind const kind = result.diagnostics[at].kind;
        bool const is_allowed = kind == skeleton_solver::diagnostic_kind::winding_normalised
                                || kind == skeleton_solver::diagnostic_kind::vertices_canonicalised;
        if (!is_allowed)
        {
            found.push_back("diagnostic " + std::to_string(at) + " of kind "
                            + std::string{skeleton_solver_oracle::spell(kind)}
                            + " is neither winding_normalised nor vertices_canonicalised");
        }
    }
    return found;
}

void append_findings(std::vector<std::string>& found, std::vector<std::string> more)
{
    found.insert(found.end(), std::make_move_iterator(more.begin()), std::make_move_iterator(more.end()));
}
}
}
