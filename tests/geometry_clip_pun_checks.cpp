#include "face_clipping.h"
#include "pun_check.h"
#include "tile_union.h"

SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::face_point, node, position, offset);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::crossing_cache, depth, crossings);
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::clip_face));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::drop_repeated_vertices));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver::detail::unite_tiles));
