#include "fp_guard.h"

#include "boundary_settings.h"

#include "number_semantics.h"
#include "skeleton_solver/floor_lengths.h"
#include "skeleton_solver/solve_options.h"
#include "tolerance_constants.h"

#include <optional>

namespace skeleton_solver::detail
{
perceptual_floor_length resolve_perceptual_floor(std::optional<perceptual_floor_length> given)
{
    return given.value_or(perceptual_floor_length{default_perceptual_floor});
}

bool is_valid_perceptual_floor(perceptual_floor_length floor)
{
    return is_finite(floor.value) && floor.value > 0;
}

boundary_settings resolve_settings(solve_options options)
{
    perceptual_floor_length const floor = resolve_perceptual_floor(options.perceptual_floor);
    return boundary_settings{.perceptual_floor = floor,
                             .noise_floor = options.noise_floor.value_or(noise_floor_length{floor.value}),
                             .winding = options.winding};
}

// A noise floor of zero is upstream's exact identity, so it stays valid.
bool has_valid_floors(boundary_settings settings)
{
    return is_valid_perceptual_floor(settings.perceptual_floor) && is_finite(settings.noise_floor.value)
           && settings.noise_floor.value >= 0;
}
}

#include "fp_guard_end.h"
