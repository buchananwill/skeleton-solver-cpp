cmake_minimum_required(VERSION 3.24)
project(skeleton_solver LANGUAGES CXX)

add_library(skeleton_solver_core STATIC
    src/fp_environment.cpp
    src/number_semantics.cpp
    src/hypotenuse.cpp
    src/binary_exponent.cpp
    src/tolerances.cpp
    src/vector_math.cpp
    src/ray_intersection.cpp
    src/planar_geometry.cpp
    src/loop_crossing.cpp)
add_library(skeleton_solver::core ALIAS skeleton_solver_core)

target_compile_features(skeleton_solver_core PUBLIC cxx_std_20)
set_target_properties(skeleton_solver_core PROPERTIES CXX_EXTENSIONS OFF)
target_include_directories(skeleton_solver_core PUBLIC include)
