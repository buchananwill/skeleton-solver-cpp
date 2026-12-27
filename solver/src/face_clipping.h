#pragma once

#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/vector2.h"

#include <map>
#include <span>
#include <utility>
#include <vector>

// makeCrossingLookup, clipFaceToDepth and dropRepeatedVertices of strip-decomposition.ts.
namespace skeleton_solver::detail
{
struct face_point
{
    node_id node;
    vector2 position;
    offset_time offset;
};

// One call's crossings at `depth`, keyed by (lower node id, higher node id), so that the two faces either side of an
// arc are handed the same bits.
struct crossing_cache
{
    offset_time depth;
    std::map<std::pair<int, int>, vector2> crossings;
};

[[nodiscard]] std::vector<vector2> clip_face(std::span<face_point const> face, crossing_cache& crossings);
// Drops each vertex equal to the one kept before it, then each last vertex equal to the first, by exact equality.
[[nodiscard]] std::vector<vector2> drop_repeated_vertices(std::span<vector2 const> ring);
}
