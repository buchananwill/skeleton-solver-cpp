#include "pun_check.h"
#include "replay_source.h"

#include <skeleton_solver_demo/input_file.h>
#include <skeleton_solver_demo/located_failure.h>
#include <skeleton_solver_demo/number_field.h>
#include <skeleton_solver_demo/solve_input.h>
#include <skeleton_solver_demo/text_file.h>

SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::input_loop, vertices, weights);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::solve_input, loops, perceptual_floor, noise_floor, winding);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::parsed_case, input, ending);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::failure_position, path, line);

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::parse_case));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::format_solve_input));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::read_case_file));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::write_solve_input));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::make_located_failure));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::format_number));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::parse_number));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::did_write_text));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::read_replay_scene));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::read_replay_case));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::read_replay_list));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::make_solve_input));
