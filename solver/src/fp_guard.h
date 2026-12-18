// No include guard: each source of a unity build must apply it again.
#if defined(__FAST_MATH__) || (defined(__FINITE_MATH_ONLY__) && __FINITE_MATH_ONLY__)
#error "skeleton_solver: fast or finite-only floating point is not supported"
#endif
#if defined(__FLT_EVAL_METHOD__) && __FLT_EVAL_METHOD__ == 2
#error "skeleton_solver: extended intermediate precision is not supported"
#endif
#if defined(__clang__)
#pragma float_control(push)
#pragma float_control(precise, on)
#pragma clang fp contract(off) reassociate(off)
#elif defined(_MSC_VER)
#pragma float_control(push)
#pragma float_control(precise, on)
#pragma fp_contract(off)
#elif defined(__GNUC__)
#pragma GCC push_options
#pragma GCC optimize("fp-contract=off", "no-fast-math")
#endif
static_assert(sizeof(0.1) == sizeof(double), "skeleton_solver: single-precision constants are not supported");
