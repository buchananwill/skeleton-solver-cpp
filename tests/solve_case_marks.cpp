#include "solve_case_marks.h"

#include "solve_case_list.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <fstream>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace skeleton_solver_tests::detail
{
inline constexpr std::array<std::string_view, 43> refused_cases{
    "weighted_weighted_invisible_vertex_rectangle_weight_change_at_the_invisible_vertex",
    "weighted_weighted_dormer_square_collinear_weight_changes",
    "roster_reversed_weighted_weighted_invisible_vertex_rectangle_weight_change_at_the_invisible_vertex",
    "roster_reversed_weighted_weighted_dormer_square_collinear_weight_changes",
    "weighted_rosters_long_unbroken_side_then_extreme_acute_angle",
    "weighted_rosters_invisible_vertex_rectangle",
    "sweep_holed_holed_holed_a_the_concentric_square_jitter1x_s0",
    "sweep_holed_holed_holed_a_the_concentric_square_jitter1x_s2",
    "sweep_holed_holed_holed_a_the_concentric_square_jitter1x_s6",
    "sweep_holed_holed_holed_a_the_concentric_square_jitter1x_s7",
    "sweep_holed_holed_holed_a_prime_the_chamfered_concentric_square_10000000000",
    "sweep_holed_holed_holed_a_prime_the_chamfered_concentric_square_jitter1x_s2",
    "sweep_holed_holed_holed_a_prime_the_chamfered_concentric_square_jitter1x_s3",
    "sweep_holed_holed_holed_a_prime_the_chamfered_concentric_square_jitter1x_s5",
    "sweep_holed_holed_holed_a_prime_the_chamfered_concentric_square_jitter1x_s6",
    "sweep_holed_holed_holed_a_prime_the_chamfered_concentric_square_jitter1x_s7",
    "sweep_holed_holed_holed_b_the_off_centre_rectangle_jitter1x_s7",
    "sweep_holed_holed_holed_c1_a_with_the_hole_of_weight_2_jitter1x_s0",
    "sweep_holed_holed_holed_c1_a_with_the_hole_of_weight_2_jitter1x_s1",
    "sweep_holed_holed_holed_c1_a_with_the_hole_of_weight_2_jitter1x_s2",
    "sweep_holed_holed_holed_c1_a_with_the_hole_of_weight_2_jitter1x_s3",
    "sweep_holed_holed_holed_c1_a_with_the_hole_of_weight_2_jitter1x_s4",
    "sweep_holed_holed_holed_c1_a_with_the_hole_of_weight_2_jitter1x_s5",
    "sweep_holed_holed_holed_c1_a_with_the_hole_of_weight_2_jitter1x_s6",
    "sweep_holed_holed_holed_c1_a_with_the_hole_of_weight_2_jitter1x_s7",
    "sweep_holed_holed_holed_d_the_courtyard_with_wings_jitter1x_s6",
    "sweep_holed_holed_holed_e_two_holes_jitter1x_s7",
    "sweep_holed_holed_holed_f_an_octagon_in_an_octagon_jitter1x_s0",
    "sweep_holed_holed_holed_f_an_octagon_in_an_octagon_jitter1x_s1",
    "sweep_holed_holed_holed_f_an_octagon_in_an_octagon_jitter1x_s2",
    "sweep_holed_holed_holed_f_an_octagon_in_an_octagon_jitter1x_s3",
    "sweep_holed_holed_holed_f_an_octagon_in_an_octagon_jitter1x_s4",
    "sweep_holed_holed_holed_f_an_octagon_in_an_octagon_jitter1x_s5",
    "sweep_holed_holed_holed_f_an_octagon_in_an_octagon_jitter1x_s6",
    "sweep_holed_holed_holed_f_an_octagon_in_an_octagon_jitter1x_s7",
    "holed_exhibits_grid_523",
    "holed_exhibits_grid_1977",
    "holed_branches_flat_stretch_covered_other_than_twice",
    "holed_branches_cross_ring_merge_not_one_run_on_each_of_two",
    "holed_branches_facing_gaps_other_than_one",
    "holed_branches_gap_between_same_facing_walls",
    "holed_branches_flat_segment_against_its_wall",
    "holed_branches_flat_level_member_not_newborn",
};

[[nodiscard]] bool is_refused(listed_case const& listed);

std::vector<std::string> list_known_red_rows()
{
    std::ifstream manifest{SKELETON_SOLVER_TEST_MANIFEST};
    if (!manifest)
    {
        ADD_FAILURE() << "cannot open " << SKELETON_SOLVER_TEST_MANIFEST;
        return {};
    }
    std::vector<std::string> known_reds;
    for (std::string line; std::getline(manifest, line);)
    {
        std::istringstream words{line};
        std::string name;
        std::string mark;
        words >> name >> mark;
        if (mark == "known_red")
        {
            known_reds.push_back(name);
        }
    }
    return known_reds;
}

bool has_step_row(listed_case const& listed, std::vector<std::string> const& known_reds)
{
    bool const is_wound = listed.shape != case_shape::unwound;
    bool const is_unmarked = listed.mark == index_mark::none;
    bool const is_unsound = std::ranges::find(known_reds, make_row_name("solve_sound", listed)) != known_reds.end();
    return is_wound && is_unmarked && !is_unsound;
}

bool has_soundness_row(listed_case const& listed)
{
    return listed.shape != case_shape::unwound && !is_refused(listed);
}

bool is_refused_holed(listed_case const& listed)
{
    return is_holed(listed.shape) && is_refused(listed);
}

bool is_solved_holed(listed_case const& listed)
{
    return is_holed(listed.shape);
}

bool has_single_loop_demo_row(listed_case const& listed, std::vector<std::string> const& known_reds)
{
    bool const is_single_loop_corpus = listed.origin == case_origin::corpus && !is_holed(listed.shape);
    return is_single_loop_corpus && has_step_row(listed, known_reds);
}

bool has_holed_demo_row(listed_case const& listed, std::vector<std::string> const& known_reds)
{
    bool const is_holed_corpus = listed.origin == case_origin::corpus && is_holed(listed.shape);
    return is_holed_corpus && has_step_row(listed, known_reds);
}

bool is_solved_single_loop(listed_case const& listed)
{
    return !is_holed(listed.shape) && !is_refused(listed);
}

bool is_refused(listed_case const& listed)
{
    return std::ranges::find(refused_cases, listed.id.value) != refused_cases.end();
}
}
