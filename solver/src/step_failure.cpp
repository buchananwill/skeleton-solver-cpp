#include "fp_guard.h"

#include "step_failure.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <string_view>

namespace skeleton_solver::detail
{
struct step_failure_row
{
    step_failure_kind kind;
    std::string_view description;
};

[[nodiscard]] constexpr bool is_each_row_at_its_kind();

inline constexpr std::string_view unnamed_step_failure{"The step failed for a reason that has no name."};

inline constexpr std::array step_failure_rows{
    step_failure_row{.kind = step_failure_kind::several_rings,
                     .description = "The step spans several rings, which the solver does not yet take."},
    step_failure_row{.kind = step_failure_kind::broken_wavefront_link,
                     .description =
                         "A wall's segment ends on a bisector that is not live: the wavefront's links are broken."},
    step_failure_row{.kind = step_failure_kind::accepted_parent,
                     .description = "A bisector was to be born with a parent wall that is already accepted."},
    step_failure_row{.kind = step_failure_kind::non_finite_node,
                     .description = "A node was to be placed at a position that is not finite."},
    step_failure_row{.kind = step_failure_kind::unanchored_merge,
                     .description = "A merge of the layer has no anchoring edge."},
    step_failure_row{.kind = step_failure_kind::non_adjacent_collapse,
                     .description = "A collapse joined two edges that are not neighbours on the wavefront."},
    step_failure_row{.kind = step_failure_kind::no_pair_event,
                     .description = "The pair of bisectors has no event that closes it."},
    step_failure_row{.kind = step_failure_kind::no_triangle_event,
                     .description = "The three bisectors have no event that closes them."},
    step_failure_row{.kind = step_failure_kind::no_layer_event,
                     .description = "The layer has no collision event to handle."},
    step_failure_row{.kind = step_failure_kind::one_bisector_child,
                     .description = "A step left a child region of one bisector."},
    step_failure_row{.kind = step_failure_kind::step_limit_reached,
                     .description = "The step limit was reached before the wavefront closed."}};

constexpr bool is_each_row_at_its_kind()
{
    for (std::size_t index = 0; index < step_failure_rows.size(); ++index)
    {
        if (step_failure_rows[index].kind != static_cast<step_failure_kind>(index))
        {
            return false;
        }
    }
    return true;
}

static_assert(step_failure_rows.size() == static_cast<std::size_t>(step_failure_kind::count));
static_assert(is_each_row_at_its_kind());
static_assert(std::ranges::none_of(step_failure_rows,
                                   [](step_failure_row const& row) { return row.description.empty(); }));
static_assert(std::ranges::all_of(step_failure_rows, [](step_failure_row const& row) {
    return std::ranges::count(step_failure_rows, row.description, &step_failure_row::description) == 1;
}));

std::string_view describe_step_failure(step_failure_kind kind)
{
    auto const index = static_cast<std::size_t>(kind);
    return index < step_failure_rows.size() ? step_failure_rows[index].description : unnamed_step_failure;
}
}

#include "fp_guard_end.h"
