#include "boundary.h"
#include "canonicalisation.h"
#include "loop_maps.h"
#include "loop_relations.h"
#include "outline_rules.h"
#include "pun_check.h"
#include "refusal.h"
#include "skeleton_normalisation.h"
#include "weight_door.h"

#include <skeleton_solver/solve_options.h>

SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::prepared_boundary, normalisation, loops, loop_maps, vertices,
                             weights, diagnostics, perceptual_floor);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::caller_loop, vertices, weights, loop);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::loop_conflict, kind, loops, edges);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::refusal_place, loop, index);

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::prepare_boundary));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::pass_weight_door));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_weight_change_vertices));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::make_normalisation));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::normalise_ring));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::canonicalise_polygon));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::build_loop_table));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::build_loop_map));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_loop_conflict));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::is_degenerate_ring));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::find_outline_refusal));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::make_refusal));
