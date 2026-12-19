#pragma once

#include "element_ids.h"
#include "graph.h"
#include "strong_value.h"
#include "vector2.h"

#include <functional>
#include <optional>
#include <vector>

namespace skeleton_solver
{
enum class corner_assignment { previous, next, none };

using strip_index = strong_value<struct strip_index_tag, int>;
using frontage_length = strong_value<struct frontage_length_tag, double>;
using wall_length = strong_value<struct wall_length_tag, double>;

struct corner_side // one strip's half of a corner_context
{
    std::vector<exterior_id> walls; // previous or next walls
    frontage_length frontage;       // previous or next frontage length
    wall_length wall;               // previous or next wall length
    strip_index strip;              // previous or next strip index
};

using previous_side = strong_value<struct previous_side_tag, corner_side>;
using next_side = strong_value<struct next_side_tag, corner_side>;
using interior_angle = strong_value<struct interior_angle_tag, double>; // radians, in (0, 2 pi]

struct corner_context
{
    vector2 vertex;
    previous_side previous;
    next_side next;
    skeleton_solver::interior_angle interior_angle;
    offset_time depth;
};

using min_edge_length = strong_value<struct min_edge_length_tag, double>;
using mitre_tolerance = strong_value<struct mitre_tolerance_tag, double>;          // radians
using same_street_predicate = std::function<bool(exterior_id, exterior_id)>;       // empty: never merge
using corner_classifier = std::function<corner_assignment(corner_context const&)>; // empty: no correction by the caller

struct strip_options
{
    offset_time depth;
    std::optional<skeleton_solver::min_edge_length> min_edge_length;
    std::optional<skeleton_solver::mitre_tolerance> mitre_tolerance;
    same_street_predicate same_logical_street;
    corner_classifier classify_corner;
};
}
