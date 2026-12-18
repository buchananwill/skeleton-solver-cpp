cmake_minimum_required(VERSION 3.24)

add_executable(skeleton_solver_tests
    test_main.cpp
    test_registry.cpp
    same_bits.cpp
    fp_control_register.cpp
    fp_environment_scope.cpp
    environment_listener.cpp
    version_tests.cpp
    same_bits_tests.cpp
    fp_environment_tests.cpp
    pun_check_tests.cpp)
target_include_directories(skeleton_solver_tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/../solver/src")
target_link_libraries(skeleton_solver_tests PRIVATE skeleton_solver::core skeleton_solver_googletest)

# The smoke is one translation unit that includes the library's sources, so it links no library and runs outside CTest.
add_executable(skeleton_solver_smoke smoke/unity_smoke.cpp)
target_compile_features(skeleton_solver_smoke PRIVATE cxx_std_20)
target_include_directories(skeleton_solver_smoke PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../solver/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/../solver/src")

set(manifest "${CMAKE_CURRENT_SOURCE_DIR}/test_manifest.txt")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${manifest}")
file(STRINGS "${manifest}" manifest_lines)

set(suites "")
foreach(line IN LISTS manifest_lines)
    string(REGEX REPLACE "#.*$" "" line "${line}")
    string(STRIP "${line}" line)
    if(line STREQUAL "")
        continue()
    endif()
    if(NOT line MATCHES "^(skeleton\\.[a-z0-9_]+)\\.[a-z0-9_.]+( known_red [^ ]+)?$")
        message(FATAL_ERROR "test_manifest.txt: ill-formed line '${line}'")
    endif()
    list(APPEND suites "${CMAKE_MATCH_1}")
endforeach()
list(REMOVE_DUPLICATES suites)

# A list cannot cross the command line of add_test, so the emulator's words are joined with a bar.
string(REPLACE ";" "|" emulator "${CMAKE_CROSSCOMPILING_EMULATOR}")
set(reports "${CMAKE_BINARY_DIR}/test_reports")

foreach(suite IN LISTS suites)
    add_test(NAME "${suite}"
        COMMAND "${CMAKE_COMMAND}"
            "-DEXECUTABLE=$<TARGET_FILE:skeleton_solver_tests>"
            "-DSUITE=${suite}"
            "-DREPORT=${reports}/${suite}.xml"
            "-DEMULATOR=${emulator}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/run_suite.cmake")
    set_tests_properties("${suite}" PROPERTIES TIMEOUT 300)
endforeach()
