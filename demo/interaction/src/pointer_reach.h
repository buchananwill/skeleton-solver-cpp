#pragma once

#include "segment_foot.h"

#include <limits>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/selection.h>

namespace skeleton_solver_demo
{
struct solve_input;
}

namespace skeleton_solver_demo::detail
{
// How far in points a press reaches a point or a segment, and a double click keeps clear of an input vertex.
inline constexpr double pick_reach = 8;

struct nearest_pick
{
    selection chosen; // nothing while no candidate in reach has been offered
    squared_distance away{std::numeric_limits<double>::infinity()};
};

// Whether a candidate this far away is within the reach and nearer than what is held, so the first offered wins a tie.
template <typename Held>
[[nodiscard]] bool is_nearer_within(squared_distance away, Held const& held, double reach)
{
    return away.value <= reach * reach && away.value < held.away.value;
}

// The selection is written in place, as GCC's -Wmaybe-uninitialized rejects the copy of one that holds a single id.
template <typename Element>
void offer_element(nearest_pick& best, Element element, squared_distance away)
{
    if (is_nearer_within(away, best, pick_reach))
    {
        best.chosen.emplace<Element>(element);
        best.away = away;
    }
}

[[nodiscard]] bool has_chosen(nearest_pick const& best);
// Offers every vertex of the input, by loop and then by vertex.
void offer_input_vertices(nearest_pick& best, solve_input const& input, canvas_view view, canvas_point pointer);
}
