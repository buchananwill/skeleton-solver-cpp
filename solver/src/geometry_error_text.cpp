#include "fp_guard.h"

#include "geometry_error_text.h"

#include "skeleton_solver/geometry_error.h"
#include "unsupported_environment_sentence.h"

#include <string>
#include <string_view>

namespace skeleton_solver::detail
{
[[nodiscard]] std::string_view describe_geometry_error(geometry_error_kind kind);

geometry_error make_geometry_error(geometry_error_kind kind)
{
    return geometry_error{.kind = kind, .detail = std::string{describe_geometry_error(kind)}};
}

std::string_view describe_geometry_error(geometry_error_kind kind)
{
    switch (kind)
    {
    case geometry_error_kind::incomplete_result:
        return "The result is not complete, so geometry does not read it.";
    case geometry_error_kind::invalid_offset:
        return "The offset or depth is not a number of at least zero.";
    case geometry_error_kind::invalid_min_edge_length:
        return "The minimum edge length is not a finite number of at least zero.";
    case geometry_error_kind::invalid_mitre_tolerance:
        return "The mitre tolerance is not a number from zero to pi.";
    case geometry_error_kind::untraceable_face:
        return "A face of the skeleton could not be traced to a closed boundary.";
    case geometry_error_kind::malformed_result:
        return "The result holds an index, a count or a number that is out of range for its graph.";
    case geometry_error_kind::unsupported_floating_point_environment:
        return unsupported_environment_sentence;
    }
    return "The geometry failed for a reason that has no name.";
}
}

#include "fp_guard_end.h"
