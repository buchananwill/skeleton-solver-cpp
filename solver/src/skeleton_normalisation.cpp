#include "fp_guard.h"

#include "skeleton_normalisation.h"

#include "binary_exponent.h"
#include "geometry_roles.h"
#include "number_semantics.h"
#include "skeleton_solver/normalisation.h"
#include "skeleton_solver/normalisation_conversions.h"
#include "skeleton_solver/strong_value.h"
#include "skeleton_solver/vector2.h"
#include "tolerance_constants.h"
#include "vector_math.h"

#include <algorithm>
#include <iterator>
#include <optional>
#include <ranges>
#include <span>
#include <vector>

namespace skeleton_solver::detail
{
using low_corner = strong_value<struct low_corner_tag, vector2>;
using high_corner = strong_value<struct high_corner_tag, vector2>;

struct bounding_box
{
    low_corner low;
    high_corner high;
};

inline constexpr int least_exact_scale_exponent = -1022;
inline constexpr int greatest_exact_scale_exponent = 1022;

[[nodiscard]] std::optional<bounding_box> find_bounding_box(std::span<std::span<vector2 const> const> loops);
void widen_to_hold(bounding_box& box, vector2 vertex);
[[nodiscard]] normalisation make_identity_normalisation(vector2 centre);

normalisation make_normalisation(std::span<std::span<vector2 const> const> loops)
{
    std::optional<bounding_box> const box = find_bounding_box(loops);
    if (!box)
    {
        return make_identity_normalisation(vector2{});
    }
    // Halved before summing, so that a box across most of the double range does not overflow.
    vector2 const centre = add(scale(box->low.value, scale_factor{0.5}), scale(box->high.value, scale_factor{0.5}));
    vector2 const spans = subtract(box->high.value, box->low.value);
    double const longest_side = maximum(spans.x, spans.y);

    bool const is_usable = is_finite(longest_side) && longest_side >= smallest_normal_double;
    if (!is_usable)
    {
        return make_identity_normalisation(centre);
    }
    int const exponent = nearest_exponent(longest_side);
    bool const is_beyond_exact_scales =
        exponent < least_exact_scale_exponent || exponent > greatest_exact_scale_exponent;
    if (is_beyond_exact_scales)
    {
        return make_identity_normalisation(centre);
    }
    return normalisation{.centre = centre,
                         .to_unit_scale = to_unit_factor{power_of_two(-exponent)},
                         .from_unit_scale = from_unit_factor{power_of_two(exponent)},
                         .degenerate_extent = false};
}

std::vector<vector2> normalise_ring(std::span<vector2 const> ring, normalisation across)
{
    std::vector<vector2> carried;
    carried.reserve(ring.size());
    std::ranges::transform(ring, std::back_inserter(carried),
                           [across](vector2 vertex) { return normalise_position(across, vertex); });
    return carried;
}

std::optional<bounding_box> find_bounding_box(std::span<std::span<vector2 const> const> loops)
{
    std::optional<bounding_box> box;
    for (auto const& vertex : loops | std::views::join)
    {
        if (!box)
        {
            box = bounding_box{.low = low_corner{vertex}, .high = high_corner{vertex}};
        }
        widen_to_hold(*box, vertex);
    }
    return box;
}

// Strict comparisons, which keep the first of two zeros of either sign.
void widen_to_hold(bounding_box& box, vector2 vertex)
{
    if (vertex.x < box.low.value.x)
    {
        box.low.value.x = vertex.x;
    }
    if (vertex.y < box.low.value.y)
    {
        box.low.value.y = vertex.y;
    }
    if (vertex.x > box.high.value.x)
    {
        box.high.value.x = vertex.x;
    }
    if (vertex.y > box.high.value.y)
    {
        box.high.value.y = vertex.y;
    }
}

normalisation make_identity_normalisation(vector2 centre)
{
    return normalisation{.centre = centre,
                         .to_unit_scale = to_unit_factor{1},
                         .from_unit_scale = from_unit_factor{1},
                         .degenerate_extent = true};
}
}

#include "fp_guard_end.h"
