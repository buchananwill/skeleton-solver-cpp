#if defined(_WIN32)
#include <windows.h>
#endif

#undef check
#undef verify
#undef ensure
#undef near
#undef far
#undef small
#undef interface
#define check(condition) (condition)
#define verify(condition) (condition)
#define ensure(condition) (condition)
#define near
#define far
#define small char
#define interface struct

#if defined(_WIN32)
#undef min
#undef max
#define min(left, right) (((left) < (right)) ? (left) : (right))
#define max(left, right) (((left) > (right)) ? (left) : (right))
#endif

#include <skeleton_solver/strong_value.h>
#include <skeleton_solver/version.h>

#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#define SKELETON_SOLVER_SMOKE_DEFINE_FUSION_PROBE(name)                                                                \
    inline double name()                                                                                               \
    {                                                                                                                  \
        double const volatile x = 1.0 + 0x1p-30;                                                                       \
        double const volatile y = 1.0 + 0x1p-29;                                                                       \
        double const ax = x;                                                                                           \
        double const bx = x;                                                                                           \
        double const ay = y;                                                                                           \
        double const by = y;                                                                                           \
        return ax * by - ay * bx;                                                                                      \
    }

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

SKELETON_SOLVER_SMOKE_DEFINE_FUSION_PROBE(fusion_before_sources)
}

#include "fp_environment.cpp"

namespace skeleton_solver_smoke
{
SKELETON_SOLVER_SMOKE_DEFINE_FUSION_PROBE(fusion_after_sources)

inline bool have_same_bits(double left, double right)
{
    return std::bit_cast<std::uint64_t>(left) == std::bit_cast<std::uint64_t>(right);
}
}

int main()
{
    bool const environment_holds = skeleton_solver::detail::is_fp_environment_supported();
    bool const host_modes_agree = skeleton_solver_smoke::have_same_bits(skeleton_solver_smoke::fusion_before_sources(),
                                                                        skeleton_solver_smoke::fusion_after_sources());
    return environment_holds && host_modes_agree ? 0 : 1;
}
