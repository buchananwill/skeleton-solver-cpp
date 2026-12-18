#pragma once

#if !defined(SKELETON_SOLVER_EXPECT_EXCEPTIONS_AND_RTTI)
#define SKELETON_SOLVER_EXPECT_EXCEPTIONS_AND_RTTI 0
#endif

#if SKELETON_SOLVER_EXPECT_EXCEPTIONS_AND_RTTI
#if defined(_MSC_VER) && !defined(__clang__)
#if !defined(_CPPUNWIND)
#error "skeleton_solver: this build expects exceptions on and they are off"
#endif
#if !defined(_CPPRTTI)
#error "skeleton_solver: this build expects RTTI on and it is off"
#endif
#else
#if !defined(__cpp_exceptions)
#error "skeleton_solver: this build expects exceptions on and they are off"
#endif
#if !defined(__cpp_rtti)
#error "skeleton_solver: this build expects RTTI on and it is off"
#endif
#endif
#if defined(_HAS_EXCEPTIONS) && !_HAS_EXCEPTIONS
#error "skeleton_solver: this build expects the library's exceptions on and they are off"
#endif
#else
#if defined(_MSC_VER) && !defined(__clang__)
#if defined(_CPPUNWIND)
#error "skeleton_solver: this build expects exceptions off and they are on"
#endif
#if defined(_CPPRTTI)
#error "skeleton_solver: this build expects RTTI off and it is on"
#endif
#else
#if defined(__cpp_exceptions)
#error "skeleton_solver: this build expects exceptions off and they are on"
#endif
#if defined(__cpp_rtti)
#error "skeleton_solver: this build expects RTTI off and it is on"
#endif
#endif
#if defined(_HAS_EXCEPTIONS) && _HAS_EXCEPTIONS
#error "skeleton_solver: this build expects the library's exceptions off and they are on"
#endif
#if defined(_WIN32) && !defined(_HAS_EXCEPTIONS)
#error "skeleton_solver: this build expects the library's exceptions off and Windows does not say so"
#endif
#endif
