#include "solve_case_marks.h"

#include "solve_case_list.h"

#include <algorithm>
#include <array>
#include <string_view>

namespace skeleton_solver_tests::detail
{
// Upstream's record of each fails a soundness rule, so each has a known-red soundness row and an issue note.
inline constexpr std::array<std::string_view, 59> unsound_cases{
    "single_offset_cross_junction",
    "sweep_corpus_corpus_0_000001_offset_cross_junction",
    "sweep_fine_fine_circle48_2000000000",
    "sweep_fine_fine_circle48_40000000000",
    "sweep_fine_fine_circle48_50000000000",
    "sweep_fine_fine_circle48_60000000000",
    "sweep_fine_fine_circle48_200000000000",
    "sweep_fine_fine_circle48_300000000000",
    "sweep_fine_fine_circle48_400000000000",
    "sweep_fine_fine_circle48_500000000000",
    "sweep_fine_fine_circle48_5000000000000",
    "sweep_fine_fine_circle48_6000000000000",
    "sweep_fine_fine_circle48_7000000000000",
    "sweep_fine_fine_circle48_8000000000000",
    "sweep_fine_fine_circle48_9000000000000",
    "sweep_fine_fine_circle48_10000000000000",
    "sweep_fine_fine_rosette40_40000000000",
    "sweep_fine_fine_rosette40_50000000000",
    "sweep_fine_fine_rosette40_60000000000",
    "sweep_fine_fine_rosette40_70000000000",
    "sweep_fine_fine_rosette40_80000000000",
    "sweep_fine_fine_rosette40_90000000000",
    "sweep_fine_fine_rosette40_100000000000",
    "sweep_fine_fine_rosette40_5000000000000",
    "sweep_fine_fine_rosette40_6000000000000",
    "sweep_fine_fine_rosette40_7000000000000",
    "sweep_fine_fine_rosette40_8000000000000",
    "sweep_fine_fine_rosette40_9000000000000",
    "sweep_fine_fine_rosette40_10000000000000",
    "sweep_offedge_offedge_l_k2_s55433",
    "sweep_offedge_offedge_l_k8_s47514",
    "sweep_offedge_offedge_plus_k4_s7919",
    "sweep_offedge_offedge_plus_k4_s47514",
    "sweep_offedge_offedge_plus_k6_s15838",
    "sweep_offedge_offedge_plus_k7_s31676",
    "sweep_offedge_offedge_plus_k8_s63352",
    "sweep_offedge_offedge_plus_k9_s63352",
    "sweep_offedge_offedge_plus_k10_s15838",
    "sweep_offedge_offedge_plus_k10_s23757",
    "sweep_offedge_offedge_plus_k10_s63352",
    "sweep_ladder_ladder_1x_s1",
    "sweep_ladder_ladder_1x_s2",
    "sweep_ladder_ladder_1x_s5",
    "sweep_ladder_ladder_1x_s6",
    "sweep_ladder_ladder_3x_s2",
    "sweep_ladder_ladder_3x_s3",
    "sweep_ladder_ladder_3x_s6",
    "sweep_ladder_ladder_3x_s7",
    "sweep_ladder_ladder_10x_s4",
    "exhibits_seed_795",
    "exhibits_collinear_samples",
    "exhibits_fuzz_147",
    "exhibits_fuzz_138",
    "roster_reversed_single_offset_cross_junction",
    "weighted_rosters_missing_edge_at_node_11",
    "weighted_rosters_premature_split_octagon",
    "weighted_rosters_premature_bisector_split_fails",
    "weighted_rosters_premature_bisector_split_passes",
    "weighted_rosters_slightly_deformed_peanut_1",
};

inline constexpr std::array<std::string_view, 6> refused_cases{
    "weighted_weighted_invisible_vertex_rectangle_weight_change_at_the_invisible_vertex",
    "weighted_weighted_dormer_square_collinear_weight_changes",
    "roster_reversed_weighted_weighted_invisible_vertex_rectangle_weight_change_at_the_invisible_vertex",
    "roster_reversed_weighted_weighted_dormer_square_collinear_weight_changes",
    "weighted_rosters_long_unbroken_side_then_extreme_acute_angle",
    "weighted_rosters_invisible_vertex_rectangle",
};

[[nodiscard]] bool is_refused(listed_case const& listed);

bool has_step_row(listed_case const& listed)
{
    bool const is_single = listed.shape == case_shape::single_loop;
    bool const is_unmarked = listed.mark == index_mark::none;
    return is_single && is_unmarked && std::ranges::find(unsound_cases, listed.id.value) == unsound_cases.end();
}

bool has_soundness_row(listed_case const& listed)
{
    return listed.shape == case_shape::single_loop && !is_refused(listed);
}

bool is_solved_single_loop(listed_case const& listed)
{
    bool const is_single = listed.shape == case_shape::single_loop || listed.shape == case_shape::unwound;
    return is_single && !is_refused(listed);
}

bool is_refused(listed_case const& listed)
{
    return std::ranges::find(refused_cases, listed.id.value) != refused_cases.end();
}
}
