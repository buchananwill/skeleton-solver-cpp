cmake_minimum_required(VERSION 3.24)

foreach(required PRESET EXPECTED_BUILD_TYPE SOURCE_DIR)
    if(NOT DEFINED ${required})
        message(FATAL_ERROR "check_preset_build_type.cmake: ${required} is not set")
    endif()
endforeach()

execute_process(
    COMMAND "${CMAKE_COMMAND}" --preset "${PRESET}" -N
    WORKING_DIRECTORY "${SOURCE_DIR}"
    OUTPUT_VARIABLE listing
    RESULT_VARIABLE exit_code)
if(NOT exit_code EQUAL 0)
    message(FATAL_ERROR "check_preset_build_type.cmake: cmake --preset ${PRESET} -N failed with exit ${exit_code}")
endif()

if(NOT listing MATCHES "CMAKE_BUILD_TYPE(:[A-Z]+)?=\"?([A-Za-z]+)")
    message(FATAL_ERROR "check_preset_build_type.cmake: ${PRESET} lists no CMAKE_BUILD_TYPE:\n${listing}")
endif()
if(NOT CMAKE_MATCH_2 STREQUAL EXPECTED_BUILD_TYPE)
    message(FATAL_ERROR "check_preset_build_type.cmake: ${PRESET} builds ${CMAKE_MATCH_2} and ${EXPECTED_BUILD_TYPE} is expected")
endif()
