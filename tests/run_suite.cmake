cmake_minimum_required(VERSION 3.24)

foreach(required EXECUTABLE SUITE REPORT)
    if(NOT DEFINED ${required})
        message(FATAL_ERROR "run_suite.cmake: ${required} is not set")
    endif()
endforeach()

set(pending "${REPORT}.pending")
file(REMOVE "${REPORT}" "${pending}")

set(filter "$ENV{SKELETON_SOLVER_TEST_FILTER}")
if(NOT filter MATCHES "^([a-z0-9_]+(\\.[a-z0-9_]+)*)?$")
    message(FATAL_ERROR "run_suite.cmake: the filter '${filter}' is not a run of lower-case components joined by dots")
endif()
string(FIND "${SUITE}." "${filter}." filter_position_in_suite)
string(FIND "${filter}." "${SUITE}." suite_position_in_filter)
if(filter STREQUAL "" OR filter_position_in_suite EQUAL 0)
    set(gtest_filter "${SUITE}.*")
elseif(suite_position_in_filter EQUAL 0)
    set(gtest_filter "${filter}:${filter}.*")
else()
    message(FATAL_ERROR "run_suite.cmake: the filter '${filter}' selects nothing in ${SUITE}")
endif()

# Under CTest's own limit, which stops this script alone and would leave the suite's program running.
set(suite_seconds 270)
set(sanitizer_exit_code 86)
set(ENV{ASAN_OPTIONS} "exitcode=${sanitizer_exit_code}")
set(ENV{UBSAN_OPTIONS} "exitcode=${sanitizer_exit_code}")
string(REPLACE "|" ";" emulator "${EMULATOR}")
execute_process(
    COMMAND ${emulator} "${EXECUTABLE}" "--gtest_filter=${gtest_filter}" "--gtest_output=xml:${pending}"
        "--gtest_catch_exceptions=0"
    RESULT_VARIABLE exit_code
    TIMEOUT ${suite_seconds})

set(ran_count 0)
set(has_failure FALSE)
if(EXISTS "${pending}")
    file(READ "${pending}" report_text)
    string(REGEX MATCHALL "<testcase [^>]*result=\"completed\"" ran_cases "${report_text}")
    list(LENGTH ran_cases ran_count)
    if(report_text MATCHES "<failure")
        set(has_failure TRUE)
    endif()
endif()

set(publishes FALSE)
if(ran_count GREATER 0)
    if(exit_code STREQUAL "0" AND NOT has_failure)
        set(publishes TRUE)
    elseif(exit_code STREQUAL "1" AND has_failure)
        set(publishes TRUE)
    endif()
endif()

if(publishes)
    file(RENAME "${pending}" "${REPORT}")
else()
    file(REMOVE "${pending}")
endif()

if(NOT (exit_code STREQUAL "0" AND publishes))
    message(FATAL_ERROR "run_suite.cmake: ${SUITE} failed with exit ${exit_code}, ${ran_count} tests ran, "
        "failure in report: ${has_failure}, report published: ${publishes}")
endif()
