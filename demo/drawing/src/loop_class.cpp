#include <cstddef>
#include <skeleton_solver_demo/element_class.h>
#include <skeleton_solver_demo/loop_class.h>

namespace skeleton_solver_demo
{
element_class get_loop_class(std::size_t place)
{
    return place == 0 ? element_class::outline : element_class::hole;
}
}
