#pragma once

#include <skeleton_solver/strong_value.h>

#include <limits>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/selection.h>

namespace skeleton_solver_demo
{
struct solve_input;
}

namespace skeleton_solver_demo::detail
{
using squared_distance = skeleton_solver::strong_value<struct squared_distance_tag, double>;

// How far in points a press reaches a point or a segment, and a double click keeps clear of an input vertex.
inline constexpr double pick_reach = 8;

struct segment_foot
{
    double share{}; // of the way from the first end to the second, in [0, 1]
    squared_distance away;
};

struct nearest_pick
{
    selection chosen; // nothing while no candidate in reach has been offered
    squared_distance away{std::numeric_limits<double>::infinity()};
};

// Takes the element where it is in reach and nearer than the one held, so the first offered wins a tie. The selection
// is written in place, as GCC's -Wmaybe-uninitialized rejects the copy of a returned one that holds a single id.
template <typename Element>
void offer_element(nearest_pick& best, Element element, squared_distance away)
{
    bool const is_in_reach = away.value <= pick_reach * pick_reach;
    if (is_in_reach && away.value < best.away.value)
    {
        best.chosen.emplace<Element>(element);
        best.away = away;
    }
}

[[nodiscard]] squared_distance get_squared_distance(canvas_segment ends);
// The closest point of the segment to the pointer; an end too far to measure gives a distance that no reach admits.
[[nodiscard]] segment_foot find_foot(canvas_segment ends, canvas_point pointer);
// Offers every vertex of the input, by loop and then by vertex.
void offer_input_vertices(nearest_pick& best, solve_input const& input, canvas_view view, canvas_point pointer);
}
