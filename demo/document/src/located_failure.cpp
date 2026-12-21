#include "input_failure.h"

#include <skeleton_solver_demo/located_failure.h>
#include <skeleton_solver_demo/source_failure.h>
#include <string_view>

namespace skeleton_solver_demo
{
source_failure make_located_failure(failure_position const& position, std::string_view fault)
{
    return source_failure{.message = position.path + ':' + detail::describe_fault_line(position.line, fault)};
}
}
