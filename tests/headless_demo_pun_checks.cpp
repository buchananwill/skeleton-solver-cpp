#include "pun_check.h"
#include "source.h"

#include <skeleton_solver_demo/panel_view.h>
#include <skeleton_solver_demo/scene.h>
#include <skeleton_solver_demo/source_failure.h>
#include <skeleton_solver_demo/vertex_box.h>

// A panel_point is a point, whose (x, y) is scope 68's exemption, so it holds no pair to check.
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::scene, loops, outcome);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::panel_view, inset, top_left, unit);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::source_failure, message);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::vertex_box, least, greatest);

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::map_point));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::read_scene));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::append_finite_vertices));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::find_vertex_box));
