#pragma once

#if !defined(SKELETON_SOLVER_EXPECT_EXCEPTIONS_AND_RTTI)
#error "skeleton_solver: the expected exceptions-and-RTTI mode is not set"
#endif

#if defined(_MSC_VER) && !defined(__clang__)
#if defined(_CPPUNWIND) != SKELETON_SOLVER_EXPECT_EXCEPTIONS_AND_RTTI
#error "skeleton_solver: this build's exceptions switch is not the one it expects"
#endif
#if defined(_CPPRTTI) != SKELETON_SOLVER_EXPECT_EXCEPTIONS_AND_RTTI
#error "skeleton_solver: this build's RTTI switch is not the one it expects"
#endif
#else
#if defined(__cpp_exceptions) != SKELETON_SOLVER_EXPECT_EXCEPTIONS_AND_RTTI
#error "skeleton_solver: this build's exceptions switch is not the one it expects"
#endif
#if defined(__cpp_rtti) != SKELETON_SOLVER_EXPECT_EXCEPTIONS_AND_RTTI
#error "skeleton_solver: this build's RTTI switch is not the one it expects"
#endif
#endif

#if defined(_HAS_EXCEPTIONS)
#if (!!_HAS_EXCEPTIONS) != SKELETON_SOLVER_EXPECT_EXCEPTIONS_AND_RTTI
#error "skeleton_solver: the library's exceptions switch is not the one this build expects"
#endif
#elif defined(_WIN32) && !SKELETON_SOLVER_EXPECT_EXCEPTIONS_AND_RTTI
#error "skeleton_solver: this build expects the library's exceptions off and Windows does not say so"
#endif
