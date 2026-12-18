#include "loop_crossing.h"
#include "planar_geometry.h"
#include "pun_check.h"
#include "ray.h"
#include "ray_intersection.h"
#include "segment.h"
#include "vector_math.h"

#include <skeleton_solver_oracle/numeric_group.h>
#include <skeleton_solver_oracle/numeric_index_entry.h>

SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::segment, start, end);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::ray, source, basis);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::normalised_vector, direction, length);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::ray_intersection, first, second, kind);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::segment_intersection, first, second, point);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::loop_crossing, first, second);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_oracle::numeric_index_entry, primitive, group, count);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_oracle::numeric_vector, inputs, results);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_oracle::numeric_group, primitive, group, vectors);
