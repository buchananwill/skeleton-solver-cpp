#pragma once

#include <optional>
#include <string_view>
#include <variant>

// The throws that stepAlgorithm catches.
namespace skeleton_solver
{
enum class diagnostic_kind;

namespace detail
{
enum class step_failure_kind {
    several_rings,
    broken_wavefront_link,
    accepted_parent,
    non_finite_node,
    unanchored_merge,
    non_adjacent_collapse,
    no_pair_event,
    no_triangle_event,
    no_layer_event,
    one_bisector_child,
    step_limit_reached,
    no_event_across_rings,
    ring_crosses_itself,
    ring_without_area,
    witness_beside_outer_ring,
    witness_in_no_outer_ring,
    flat_segment_against_wall,
    flat_segment_off_front,
    flat_stretch_cover_count,
    flat_stretch_same_way,
    flat_stretch_walls_not_antiparallel,
    flat_stretches_meet,
    flat_not_a_tree,
    flat_not_one_line,
    flat_stretch_under_bar,
    flat_level_not_newborn,
    flat_level_off_stretch,
    flat_level_doubled,
    third_front_refused,
    merge_across_rings_unpaired,
    merges_share_across_rings,
    split_meets_third_front,
    no_final_event,
    count, // the number of kinds, no failure
};

template <typename Value>
using step_result = std::variant<Value, step_failure_kind>;

[[nodiscard]] std::string_view describe_step_failure(step_failure_kind kind); // the diagnostic's detail
// The diagnostic a refusal adds to the result, and nothing for a failure that is no refusal.
[[nodiscard]] std::optional<diagnostic_kind> find_refusal_diagnostic(step_failure_kind kind);
}
}
