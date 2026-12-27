#include "fp_guard.h"

#include "face_clipping.h"

#include "fusion_probe_definition.h"
#include "geometry_fusion_probe.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/vector2.h"

#include <cstddef>
#include <span>
#include <utility>
#include <vector>

namespace skeleton_solver::detail
{
inline constexpr double clip_depth_epsilon = 1e-9; // CLIP_DEPTH_EPSILON, absolute, in caller units

SKELETON_SOLVER_DEFINE_FUSION_PROBE(face_clipping_avoids_fusion)

[[nodiscard]] bool is_within_depth(face_point point, offset_time depth);
[[nodiscard]] vector2 find_crossing(face_point first, face_point second, crossing_cache& crossings);
[[nodiscard]] vector2 compute_crossing(face_point low, face_point high, offset_time depth);
[[nodiscard]] bool have_equal_coordinates(vector2 first, vector2 second);

std::vector<vector2> clip_face(std::span<face_point const> face, crossing_cache& crossings)
{
    std::vector<vector2> clipped;
    for (std::size_t index = 0; index < face.size(); ++index)
    {
        face_point const current = face[index];
        face_point const next = face[(index + 1) % face.size()];
        bool const is_current_inside = is_within_depth(current, crossings.depth);
        bool const is_next_inside = is_within_depth(next, crossings.depth);
        if (is_current_inside)
        {
            clipped.push_back(current.position);
        }
        if (is_current_inside != is_next_inside)
        {
            clipped.push_back(find_crossing(current, next, crossings));
        }
    }
    return drop_repeated_vertices(clipped);
}

std::vector<vector2> drop_repeated_vertices(std::span<vector2 const> ring)
{
    std::vector<vector2> kept;
    for (vector2 const vertex : ring)
    {
        bool const repeats_last = !kept.empty() && have_equal_coordinates(kept.back(), vertex);
        if (!repeats_last)
        {
            kept.push_back(vertex);
        }
    }
    while (kept.size() > 1 && have_equal_coordinates(kept.front(), kept.back()))
    {
        kept.pop_back();
    }
    return kept;
}

bool is_within_depth(face_point point, offset_time depth)
{
    return point.offset.value <= depth.value + clip_depth_epsilon;
}

vector2 find_crossing(face_point first, face_point second, crossing_cache& crossings)
{
    bool const is_first_low = first.node.value <= second.node.value;
    face_point const low = is_first_low ? first : second;
    face_point const high = is_first_low ? second : first;
    std::pair<int, int> const key{low.node.value, high.node.value};
    auto const cached = crossings.crossings.find(key);
    if (cached != crossings.crossings.end())
    {
        return cached->second;
    }
    vector2 const crossing = compute_crossing(low, high, crossings.depth);
    crossings.crossings.emplace(key, crossing);
    return crossing;
}

// A NaN fraction passes both clamps and interpolates, as upstream's does.
vector2 compute_crossing(face_point low, face_point high, offset_time depth)
{
    double const span = high.offset.value - low.offset.value;
    double const fraction = span == 0 ? 0 : (depth.value - low.offset.value) / span;
    if (fraction <= 0)
    {
        return low.position;
    }
    if (fraction >= 1)
    {
        return high.position;
    }
    return {
        .x = low.position.x + fraction * (high.position.x - low.position.x),
        .y = low.position.y + fraction * (high.position.y - low.position.y),
    };
}

// samePoint: -0 equals +0 and a NaN equals nothing.
bool have_equal_coordinates(vector2 first, vector2 second)
{
    return first.x == second.x && first.y == second.y;
}
}

#include "fp_guard_end.h"
