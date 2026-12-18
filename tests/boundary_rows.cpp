#include "boundary_rows.h"

#include "boundary_checks.h"
#include "deviation.h"

#include <skeleton_solver/input_refusal.h>

#include <algorithm>
#include <skeleton_solver_oracle/outline_predicate.h>
#include <string>
#include <utility>
#include <vector>

namespace skeleton_solver_tests::detail
{
[[nodiscard]] deviation refuse_outline(std::string group, skeleton_solver::refusal_kind kind);

// In the order the outline rules run (boundary decision 39).
deviation place_outline(std::vector<skeleton_solver_oracle::outline_predicate> const& holding)
{
    using skeleton_solver_oracle::outline_predicate;
    if (std::ranges::count(holding, outline_predicate::crossing) > 0)
    {
        return refuse_outline("diff_02", skeleton_solver::refusal_kind::self_intersecting);
    }
    if (std::ranges::count(holding, outline_predicate::degenerate) > 0)
    {
        return refuse_outline("diff_03", skeleton_solver::refusal_kind::outline_without_area);
    }
    if (std::ranges::count(holding, outline_predicate::zero_perimeter) > 0)
    {
        return refuse_outline("diff_66", skeleton_solver::refusal_kind::outline_without_area);
    }
    return refuse_outline("diff_03", skeleton_solver::refusal_kind::outline_touches_itself);
}

deviation refuse_outline(std::string group, skeleton_solver::refusal_kind kind)
{
    return deviation{.group = std::move(group), .refusal = make_expected_refusal(kind, skeleton_solver::loop_index{0})};
}
}
