cmake_minimum_required(VERSION 3.24)

set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)

add_library(skeleton_solver_googletest STATIC googletest/src/gtest-all.cc)

target_compile_features(skeleton_solver_googletest PUBLIC cxx_std_20)
target_include_directories(skeleton_solver_googletest PRIVATE googletest)
target_include_directories(skeleton_solver_googletest SYSTEM PUBLIC googletest/include)
target_link_libraries(skeleton_solver_googletest PUBLIC Threads::Threads)

skeleton_solver_read_flag_list(framework_options framework_warnings ${flag_style})
target_compile_options(skeleton_solver_googletest PRIVATE ${framework_options})
