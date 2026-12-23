# One CTest test per suite that the manifest names, each run through run_suite.cmake (foundation decision 22). The
# runner stops a suite's program after program_seconds, and CTest stops the runner after ctest_seconds.
function(skeleton_solver_register_suites program manifest program_seconds ctest_seconds)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${manifest}")
    file(STRINGS "${manifest}" manifest_lines)

    set(suites "")
    foreach(line IN LISTS manifest_lines)
        string(REGEX REPLACE "#.*$" "" line "${line}")
        string(STRIP "${line}" line)
        if(line STREQUAL "")
            continue()
        endif()
        if(NOT line MATCHES "^(skeleton\\.[a-z0-9_]+)(\\.[a-z0-9_]+)+( known_red [^ ]+)?$")
            cmake_path(GET manifest FILENAME manifest_name)
            message(FATAL_ERROR "${manifest_name}: ill-formed line '${line}'")
        endif()
        list(APPEND suites "${CMAKE_MATCH_1}")
    endforeach()
    list(REMOVE_DUPLICATES suites)

    # A list cannot cross the command line of add_test, so the emulator's words are joined with a bar.
    string(REPLACE ";" "|" emulator "${CMAKE_CROSSCOMPILING_EMULATOR}")
    foreach(suite IN LISTS suites)
        add_test(NAME "${suite}"
            COMMAND "${CMAKE_COMMAND}"
                "-DEXECUTABLE=$<TARGET_FILE:${program}>"
                "-DSUITE=${suite}"
                "-DREPORT=${CMAKE_BINARY_DIR}/test_reports/${suite}.xml"
                "-DEMULATOR=${emulator}"
                "-DSUITE_SECONDS=${program_seconds}"
                -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/run_suite.cmake")
        set_tests_properties("${suite}" PROPERTIES TIMEOUT ${ctest_seconds})
    endforeach()
endfunction()
