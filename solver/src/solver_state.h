#pragma once

#include "collision_event.h"
#include "geometry_roles.h"
#include "skeleton_solver/diagnostic.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/floor_lengths.h"
#include "skeleton_solver/graph.h"
#include "wavefront_link_types.h"

#include <vector>

// solver-context.ts, its data alone.
namespace skeleton_solver::detail
{
struct prepared_boundary;

struct solver_tolerances
{
    perceptual_floor_length floor;
    coaxiality_floor_length lane;
    sine_bar resolution;
};

struct solver_state
{
    skeleton_solver::graph graph;           // unit space
    std::vector<bool> accepted;             // by edge id; as long as graph.edges
    std::vector<wavefront_links> wavefront; // by edge id; as long as graph.edges
    collision_memo memo;
    solver_tolerances tolerances;
    std::vector<edge_id> step_members;   // step-scope.ts: the step being handled
    std::vector<diagnostic> diagnostics; // the solve's own reports
};

// makeStraightSkeletonSolverContext
[[nodiscard]] solver_state make_solver_state(prepared_boundary const& prepared);
}
