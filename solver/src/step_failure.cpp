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

inline constexpr std::array<step_failure_row, 33> step_failure_rows{{
    {.kind = step_failure_kind::several_rings,
     .description = "A step of several rings holds a ring of fewer than three bisectors.",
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
    {.kind = step_failure_kind::no_event_across_rings,
     .description = "A step of several rings produced no event.",
     .refusal = diagnostic_kind::multi_ring_step_refused},
    {.kind = step_failure_kind::ring_crosses_itself,
     .description = "A ring's polygon crosses itself, so the sign of its area cannot classify it as outer or inner.",
     .refusal = diagnostic_kind::multi_ring_step_refused},
    {.kind = step_failure_kind::ring_without_area,
     .description =
         "A ring's area is at or under the degenerate-area bar, so it cannot be classified as outer or inner.",
     .refusal = diagnostic_kind::multi_ring_step_refused},
    {.kind = step_failure_kind::witness_beside_outer_ring,
     .description =
         "An inner ring's witness lies within the floor of an outer ring, so which ring holds it cannot be read.",
     .refusal = diagnostic_kind::multi_ring_step_refused},
    {.kind = step_failure_kind::witness_in_no_outer_ring,
     .description = "An inner ring's witness lies in no outer ring.",
     .refusal = diagnostic_kind::multi_ring_step_refused},
    {.kind = step_failure_kind::flat_segment_against_wall,
     .description = "A degenerate ring is not a flat termination: a segment between its nodes does not run along its "
                    "wall's basis.",
     .refusal = diagnostic_kind::multi_ring_step_refused},
    {.kind = step_failure_kind::flat_segment_off_front,
     .description = "A degenerate ring is not a flat termination: a node of a segment lies off its wall's front at the "
                    "layer's time.",
     .refusal = diagnostic_kind::multi_ring_step_refused},
    {.kind = step_failure_kind::flat_stretch_cover_count,
     .description = "A degenerate ring is not a flat termination: a stretch is not covered once each way.",
     .refusal = diagnostic_kind::multi_ring_step_refused},
    {.kind = step_failure_kind::flat_stretch_same_way,
     .description = "A degenerate ring is not a flat termination: a stretch is covered twice the same way.",
     .refusal = diagnostic_kind::multi_ring_step_refused},
    {.kind = step_failure_kind::flat_stretch_walls_not_antiparallel,
     .description = "A degenerate ring is not a flat termination: a stretch lies on walls that are not antiparallel.",
     .refusal = diagnostic_kind::multi_ring_step_refused},
    {.kind = step_failure_kind::flat_stretches_meet,
     .description =
         "A degenerate ring is not a flat termination: two stretches cross or overlap away from a shared node.",
     .refusal = diagnostic_kind::multi_ring_step_refused},
    {.kind = step_failure_kind::flat_not_a_tree,
     .description = "A degenerate ring is not a flat termination: its stretches do not join its nodes as a tree.",
     .refusal = diagnostic_kind::multi_ring_step_refused},
    {.kind = step_failure_kind::flat_not_one_line,
     .description = "A degenerate ring is not a flat termination: its stretches do not lie on one line.",
     .refusal = diagnostic_kind::multi_ring_step_refused},
    {.kind = step_failure_kind::flat_stretch_under_bar,
     .description = "A degenerate ring is not a flat termination: a stretch is no longer than the flat stretch bar.",
     .refusal = diagnostic_kind::multi_ring_step_refused},
    {.kind = step_failure_kind::flat_level_not_newborn,
     .description = "A degenerate ring is not a flat termination: a level member was not born in this layer.",
     .refusal = diagnostic_kind::multi_ring_step_refused},
    {.kind = step_failure_kind::flat_level_off_stretch,
     .description = "A degenerate ring is not a flat termination: a level member runs along no stretch of its parents.",
     .refusal = diagnostic_kind::multi_ring_step_refused},
    {.kind = step_failure_kind::flat_level_doubled,
     .description =
         "A degenerate ring is not a flat termination: two level members run the same way along one stretch.",
     .refusal = diagnostic_kind::multi_ring_step_refused},
    {.kind = step_failure_kind::third_front_refused,
     .description = "A vertex event meets a third front whose resolution is refused.",
     .refusal = diagnostic_kind::simultaneous_across_rings},
    {.kind = step_failure_kind::merge_across_rings_unpaired,
     .description = "A vertex event gathers bisectors of several rings in other than one run on each of two, so its "
                    "pairing would depend on the angular order round its node.",
     .refusal = diagnostic_kind::simultaneous_across_rings},
    {.kind = step_failure_kind::merges_share_across_rings,
     .description =
         "Two vertex events of the layer share a bisector, and an interior event meets bisectors of two rings.",
     .refusal = diagnostic_kind::simultaneous_across_rings},
    {.kind = step_failure_kind::split_meets_third_front,
     .description = "A split meets a third front: its instigator arrives at a vertex event that neither end of its "
                    "struck segment reaches.",
     .refusal = diagnostic_kind::simultaneous_across_rings},
    {.kind = step_failure_kind::no_final_event,
     .description = "A layer of several rings has an empty final event set, so it has no time."},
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
