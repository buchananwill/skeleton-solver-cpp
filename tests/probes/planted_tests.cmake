cmake_minimum_required(VERSION 3.24)

# The gate writes this over tests/CMakeLists.txt in a scratch copy, so that the planted programs take a preset's own
# flags and run through run_suite.cmake as the suites do (foundation decision 35).
include("${CMAKE_CURRENT_SOURCE_DIR}/register_suites.cmake")

# Short limits, so that the planted hang costs seconds.
function(add_planted program)
    target_include_directories(${program} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(${program} PRIVATE skeleton_solver_googletest)
    skeleton_solver_register_suites(${program} "${CMAKE_CURRENT_SOURCE_DIR}/probes/${program}_manifest.txt" 30 60)
endfunction()

add_executable(planted_results probes/planted_results_main.cpp test_registry.cpp fail_run.cpp
    environment_listener.cpp fp_control_register.cpp)
add_planted(planted_results)
skeleton_solver_deploy_sanitizer_runtime(planted_results)

add_executable(planted_faults probes/planted_faults_main.cpp test_registry.cpp fail_run.cpp)
add_planted(planted_faults)
skeleton_solver_deploy_sanitizer_runtime(planted_faults)

if(WIN32)
    add_executable(planted_import EXCLUDE_FROM_ALL probes/planted_import_main.cpp
        probes/planted_import_definition.cpp)
    skeleton_solver_deploy_sanitizer_runtime(planted_import)
else()
    add_executable(planted_entry EXCLUDE_FROM_ALL probes/planted_entry_main.cpp)
    target_link_options(planted_entry PRIVATE "LINKER:-e,planted_absent_symbol")
    skeleton_solver_deploy_sanitizer_runtime(planted_entry)
endif()
