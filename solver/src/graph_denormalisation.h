#pragma once

// normalisation.ts denormaliseGraph: positions and present max offsets only; bases, weights and lengths stay.
namespace skeleton_solver
{
struct graph;
struct normalisation;

namespace detail
{
void denormalise_graph(graph& solved, normalisation across);
}
}
