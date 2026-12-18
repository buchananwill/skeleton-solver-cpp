cmake_minimum_required(VERSION 3.24)

foreach(required EXECUTABLE SUITE REPORT)
    if(NOT DEFINED ${required})
        message(FATAL_ERROR "run_suite.cmake: ${required} is not set")
    endif()
endforeach()

set(pending "${REPORT}.pending")
file(REMOVE "${REPORT}" "${pending}")

set(filter "$ENV{SKELETON_SOLVER_TEST_FILTER}")
string(FIND "${SUITE}." "${filter}." suite_starts_with_filter)
string(FIND "${filter}." "${SUITE}." filter_starts_with_suite)
if(filter STREQUAL "" OR suite_starts_with_filter EQUAL 0)
    set(gtest_filter "${SUITE}.*")
elseif(filter_starts_with_suite EQUAL 0)
    set(gtest_filter "${filter}:${filter}.*")
else()
    message(FATAL_ERROR "run_suite.cmake: the filter '${filter}' selects nothing in ${SUITE}")
endif()

set(ENV{ASAN_OPTIONS} "exitcode=86")
set(ENV{UBSAN_OPTIONS} "exitcode=86")
string(REPLACE "|" ";" emulator "${EMULATOR}")
execute_process(
    COMMAND ${emulator} "${EXECUTABLE}" "--gtest_filter=${gtest_filter}" "--gtest_output=xml:${pending}"
        "--gtest_catch_exceptions=0"
    RESULT_VARIABLE exit_code)

set(case_count 0)
set(has_failure FALSE)
if(EXISTS "${pending}")
    file(READ "${pending}" report_text)
    string(REGEX MATCHALL "<testcase " cases "${report_text}")
    list(LENGTH cases case_count)
    if(report_text MATCHES "<failure")
        set(has_failure TRUE)
    endif()
endif()

set(publishes FALSE)
if(case_count GREATER 0)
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
    message(FATAL_ERROR "run_suite.cmake: ${SUITE} failed with exit ${exit_code}, ${case_count} test cases, "
        "failure in report: ${has_failure}, report published: ${publishes}")
endif()
