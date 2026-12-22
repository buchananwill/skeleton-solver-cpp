#pragma once

#include <span>

// The last pass over the public doubles of a result, after everything that reads them (single-loop decision 40).
namespace skeleton_solver
{
struct diagnostic;
struct graph;

namespace detail
{
// Every -0 becomes +0, and a max offset of +infinity becomes absent; exterior weights, at least 1, hold no zero.
void settle_public_doubles(graph& solved);
// Every causality magnitude of -0 becomes +0.
void settle_public_doubles(std::span<diagnostic> reports);
}
}
