#include "fp_guard.h"

#include "step_failure.h"

#include "skeleton_solver/diagnostic.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <ranges>
#include <string_view>

namespace skeleton_solver::detail
{
struct step_failure_row
{
    step_failure_kind kind;
    std::string_view description;
    std::optional<diagnostic_kind> refusal{};
};

// The row of a value that names no failure.
inline constexpr step_failure_row unnamed_step_failure_row{
    .kind = step_failure_kind::count, .description = "The step failed for a reason that has no name."};

[[nodiscard]] step_failure_row get_failure_row(step_failure_kind kind);

inline constexpr std::array<step_failure_row, 11> step_failure_rows{{
    {.kind = step_failure_kind::several_rings,
     .description = "The step spans several rings, which the solver does not yet take.",
     .refusal = diagnostic_kind::multi_ring_step_refused},
    {.kind = step_failure_kind::broken_wavefront_link,
     .description = "A wall's segment ends on a bisector that is not live: the wavefront's links are broken."},
    {.kind = step_failure_kind::accepted_parent,
     .description = "A bisector was to be born with a parent wall that is already accepted."},
    {.kind = step_failure_kind::non_finite_node,
     .description = "A node was to be placed at a position that is not finite."},
    {.kind = step_failure_kind::unanchored_merge, .description = "A merge of the layer has no anchoring edge."},
    {.kind = step_failure_kind::non_adjacent_collapse,
     .description = "A collapse joined two edges that are not neighbours on the wavefront."},
    {.kind = step_failure_kind::no_pair_event, .description = "The pair of bisectors has no event that closes it."},
    {.kind = step_failure_kind::no_triangle_event,
     .description = "The three bisectors have no event that closes them."},
    {.kind = step_failure_kind::no_layer_event, .description = "The layer has no collision event to handle."},
    {.kind = step_failure_kind::one_bisector_child, .description = "A step left a child region of one bisector."},
    {.kind = step_failure_kind::step_limit_reached,
     .description = "The step limit was reached before the wavefront closed."},
}};

static_assert(step_failure_rows.size() == static_cast<std::size_t>(step_failure_kind::count));
static_assert(std::ranges::all_of(std::views::iota(std::size_t{0}, step_failure_rows.size()), [](std::size_t index) {
    return step_failure_rows[index].kind == static_cast<step_failure_kind>(index);
}));
static_assert(std::ranges::none_of(step_failure_rows,
                                   [](step_failure_row const& row) { return row.description.empty(); }));
static_assert(std::ranges::all_of(step_failure_rows, [](step_failure_row const& row) {
    return std::ranges::count(step_failure_rows, row.description, &step_failure_row::description) == 1;
}));

std::string_view describe_step_failure(step_failure_kind kind)
{
    return get_failure_row(kind).description;
}

std::optional<diagnostic_kind> find_refusal_diagnostic(step_failure_kind kind)
{
    return get_failure_row(kind).refusal;
}

step_failure_row get_failure_row(step_failure_kind kind)
{
    auto const index = static_cast<std::size_t>(kind);
    return index < step_failure_rows.size() ? step_failure_rows[index] : unnamed_step_failure_row;
}
}

#include "fp_guard_end.h"
