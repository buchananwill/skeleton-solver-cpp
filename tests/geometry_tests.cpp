#include "geometry_rows.h"
#include "suites.h"

namespace skeleton_solver_tests
{
void add_geometry_tests()
{
    detail::add_check_rows();
    detail::add_shape_rows();
    detail::add_loop_rows();
    detail::add_environment_rows();
    detail::add_direction_angle_rows();
    detail::add_measure_rows();
    detail::add_node_time_rows();
    detail::add_malformed_rows();
}
}
