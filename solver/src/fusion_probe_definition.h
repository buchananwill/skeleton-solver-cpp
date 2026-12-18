#pragma once

// Declares `difference`, which is zero unless the code of the source that expands this fused.
#define SKELETON_SOLVER_DECLARE_FUSION_DIFFERENCE(difference)                                                          \
    double const volatile x = 1.0 + 0x1p-30;                                                                           \
    double const volatile y = 1.0 + 0x1p-29;                                                                           \
    double const ax = x;                                                                                               \
    double const bx = x;                                                                                               \
    double const ay = y;                                                                                               \
    double const by = y;                                                                                               \
    double const difference = ax * by - ay * bx

// True where that source did not fuse; an inline function would be shared between sources.
#define SKELETON_SOLVER_DEFINE_FUSION_PROBE(name)                                                                      \
    bool name()                                                                                                        \
    {                                                                                                                  \
        SKELETON_SOLVER_DECLARE_FUSION_DIFFERENCE(difference);                                                         \
        return difference == 0.0;                                                                                      \
    }
