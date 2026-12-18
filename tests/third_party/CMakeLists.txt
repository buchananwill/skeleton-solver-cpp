cmake_minimum_required(VERSION 3.24)

set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)

add_library(skeleton_solver_googletest STATIC googletest/src/gtest-all.cc)

target_compile_features(skeleton_solver_googletest PUBLIC cxx_std_20)
set_target_properties(skeleton_solver_googletest PROPERTIES CXX_EXTENSIONS OFF)
target_include_directories(skeleton_solver_googletest PRIVATE googletest)
target_include_directories(skeleton_solver_googletest SYSTEM PUBLIC googletest/include)
target_link_libraries(skeleton_solver_googletest PUBLIC Threads::Threads)

if(SKELETON_SOLVER_COMPILER_FAMILY STREQUAL "msvc")
    skeleton_solver_flag_list(framework_options framework_warnings msvc)
else()
    skeleton_solver_flag_list(framework_options framework_warnings gnu_and_clang)
endif()
set(framework_interface_options ${framework_options})
list(FILTER framework_interface_options INCLUDE REGEX "^/external:")
target_compile_options(skeleton_solver_googletest PRIVATE ${framework_options})
target_compile_options(skeleton_solver_googletest INTERFACE ${framework_interface_options})
