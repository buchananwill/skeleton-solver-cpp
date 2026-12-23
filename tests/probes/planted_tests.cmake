cmake_minimum_required(VERSION 3.24)

# The gate writes this over tests/CMakeLists.txt in a scratch copy, so that the planted programs take a preset's own
# flags and run through run_suite.cmake as the suites do (foundation decision 35).
function(add_planted program)
    target_include_directories(${program} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(${program} PRIVATE skeleton_solver_googletest)

    set(manifest "${CMAKE_CURRENT_SOURCE_DIR}/probes/${program}_manifest.txt")
    file(STRINGS "${manifest}" lines REGEX "^skeleton\\.")
    set(suites "")
    foreach(line IN LISTS lines)
        string(REGEX MATCH "^skeleton\\.[a-z0-9_]+" suite "${line}")
        list(APPEND suites "${suite}")
    endforeach()
    list(REMOVE_DUPLICATES suites)

    string(REPLACE ";" "|" emulator "${CMAKE_CROSSCOMPILING_EMULATOR}")
    foreach(suite IN LISTS suites)
        add_test(NAME "${suite}"
            COMMAND "${CMAKE_COMMAND}"
                "-DEXECUTABLE=$<TARGET_FILE:${program}>"
                "-DSUITE=${suite}"
                "-DREPORT=${CMAKE_BINARY_DIR}/test_reports/${suite}.xml"
                "-DEMULATOR=${emulator}"
                -DSUITE_SECONDS=270
                -P "${CMAKE_CURRENT_SOURCE_DIR}/run_suite.cmake")
    endforeach()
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
