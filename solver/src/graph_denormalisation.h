#pragma once

#include "skeleton_solver/normalisation.h"

// normalisation.ts denormaliseGraph: positions and present max offsets only; bases, weights and lengths stay.
namespace skeleton_solver
{
struct graph;

namespace detail
{
void denormalise_graph(graph& solved, normalisation across);
}
}
