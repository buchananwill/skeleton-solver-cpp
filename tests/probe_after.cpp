#include "probe_after.h"

#include "fp_environment.h"
#include "fp_environment_scope.h"
#include "geometry_environment.h"
#include "probe_result.h"

#include <functional>

namespace skeleton_solver_tests::detail
{
probe_result probe_after(std::function<bool()> const& change, probed_layer layer)
{
    fp_environment_scope const scope;
    bool const changed = change();
    bool const supported = layer == probed_layer::geometry
                               ? skeleton_solver::detail::is_geometry_environment_supported()
                               : skeleton_solver::detail::is_fp_environment_supported();
    return {.changed = change_applied{changed}, .supported = environment_supported{supported}};
}
}
