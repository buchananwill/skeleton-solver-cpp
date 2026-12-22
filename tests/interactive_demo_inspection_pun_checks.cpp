#include "pun_check.h"

#include <skeleton_solver_demo/inspection.h>
#include <skeleton_solver_demo/report_line.h>
#include <skeleton_solver_demo/session.h>

SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::report_line, text, selects);

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::compose_inspection));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::compose_report));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::count_removed_vertices));
