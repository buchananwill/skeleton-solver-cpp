cmake_minimum_required(VERSION 3.24)
project(skeleton_solver_oracle_reader LANGUAGES CXX)

add_library(skeleton_solver_oracle_reader STATIC
    src/block_ids.cpp
    src/block_table.cpp
    src/boundary_index.cpp
    src/boundary_record.cpp
    src/case_input_records.cpp
    src/case_paths.cpp
    src/case_record.cpp
    src/diagnostic_names.cpp
    src/first_word.cpp
    src/graph_comparison.cpp
    src/index_entry.cpp
    src/number_vector.cpp
    src/numeric_group.cpp
    src/numeric_index.cpp
    src/outcome_comparison.cpp
    src/outline_records.cpp
    src/parse_token.cpp
    src/provenance.cpp
    src/read_fault.cpp
    src/read_text.cpp
    src/record_reader.cpp
    src/record_runs.cpp
    src/record_values.cpp
    src/recorded_reading.cpp
    src/result_records.cpp
    src/snapshot_records.cpp
    src/solve_index.cpp
    src/text_record.cpp
    src/trace.cpp
    src/value_comparison.cpp)

target_include_directories(skeleton_solver_oracle_reader PUBLIC include)
target_link_libraries(skeleton_solver_oracle_reader PUBLIC skeleton_solver::core)
