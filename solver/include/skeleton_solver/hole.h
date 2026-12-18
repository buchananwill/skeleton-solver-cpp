#pragma once

#include "vector2.h"

#include <span>

namespace skeleton_solver
{
struct hole
{
    std::span<vector2 const> vertices;
    std::span<double const> weights; // empty: all ones
};
}
