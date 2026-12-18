#pragma once

#if defined(_WIN32)
#include <windows.h>
#undef near
#undef far
#undef interface
#undef min
#undef max
#endif

#define check(condition) (condition)
#define verify(condition) (condition)
#define ensure(condition) (condition)
#define near
#define far
#define small char
#define interface struct

#if defined(_WIN32)
#define min(left, right) (((left) < (right)) ? (left) : (right))
#define max(left, right) (((left) > (right)) ? (left) : (right))
#endif

namespace skeleton_solver_smoke
{
interface host_interface
{
    int near near_member;
    int far far_member;
    small small_member;
};

static_assert(check(true) && verify(true) && ensure(true));
static_assert(sizeof(host_interface) > 0);
#if defined(_WIN32)
static_assert(min(1, 2) == 1 && max(1, 2) == 2);
#endif
}
