#include "environment_listener.h"
#include "suites.h"

#include <gtest/gtest.h>

#include <iostream>

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    if (argc > 1)
    {
        std::cerr << "skeleton_solver_tests: unrecognised argument " << argv[1] << '\n';
        return 2;
    }
    skeleton_solver_tests::add_fp_environment_listener();
    skeleton_solver_tests::add_version_tests();
    skeleton_solver_tests::add_same_bits_tests();
    skeleton_solver_tests::add_strong_value_tests();
    skeleton_solver_tests::add_fp_environment_tests();
    skeleton_solver_tests::add_pun_check_tests();
    skeleton_solver_tests::add_oracle_reader_tests();
    skeleton_solver_tests::add_oracle_reader_planted_tests();
    skeleton_solver_tests::add_oracle_reader_token_tests();
    skeleton_solver_tests::add_oracle_reader_value_tests();
    skeleton_solver_tests::add_oracle_reader_boundary_tests();
    skeleton_solver_tests::add_oracle_reader_boundary_planted_tests();
    skeleton_solver_tests::add_oracle_reader_boundary_value_tests();
    skeleton_solver_tests::add_numeric_tests();
    skeleton_solver_tests::add_numeric_sort_tests();
    skeleton_solver_tests::add_numeric_hypotenuse_tests();
    skeleton_solver_tests::add_numeric_reader_tests();
    skeleton_solver_tests::add_boundary_tests();
    skeleton_solver_tests::add_solve_stages_tests();
    skeleton_solver_tests::add_solve_invariants_tests();
    skeleton_solver_tests::add_wavefront_invariants_tests();
    skeleton_solver_tests::add_solve_comparison_tests();
    skeleton_solver_tests::add_geometry_tests();
    skeleton_solver_tests::add_headless_demo_tests();
    skeleton_solver_tests::add_headless_demo_scene_tests();
    skeleton_solver_tests::add_headless_demo_report_tests();
    skeleton_solver_tests::add_headless_demo_mapping_tests();
    skeleton_solver_tests::add_headless_demo_refusal_tests();
    skeleton_solver_tests::add_headless_demo_source_tests();
    skeleton_solver_tests::add_headless_demo_class_tests();
    skeleton_solver_tests::add_headless_demo_look_tests();
    skeleton_solver_tests::add_interactive_demo_tests();
    skeleton_solver_tests::add_oracle_reader_outcome_tests();
    skeleton_solver_tests::add_oracle_reader_solve_index_tests();
    skeleton_solver_tests::add_solve_steps_tests();
    skeleton_solver_tests::add_solve_sound_tests();
    skeleton_solver_tests::add_single_loop_tests();
    skeleton_solver_tests::add_solve_exhibit_tests();
    skeleton_solver_tests::add_holed_tests();
    skeleton_solver_tests::add_package_bits_tests();
    return RUN_ALL_TESTS();
}
