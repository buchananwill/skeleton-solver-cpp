cmake_minimum_required(VERSION 3.24)

get_target_property(core_include_directories skeleton_solver_core INTERFACE_INCLUDE_DIRECTORIES)
get_target_property(core_compile_features skeleton_solver_core INTERFACE_COMPILE_FEATURES)
get_target_property(core_extensions skeleton_solver_core CXX_EXTENSIONS)
get_target_property(core_sources skeleton_solver_core SOURCES)
get_target_property(geometry_sources skeleton_solver_geometry SOURCES)
get_target_property(core_source_directory skeleton_solver_core SOURCE_DIR)
string(REPLACE "cxx_std_" "" core_standard "${core_compile_features}")
set(core_private_directory "${core_source_directory}/src")

# What the suites and the parity check both walk and compare the solve's cases with.
add_library(skeleton_solver_solve_cases STATIC
    case_observation.cpp
    case_options.cpp
    case_solve.cpp
    corpus_read.cpp
    finding_lines.cpp
    listed_trace_comparison.cpp
    double_bytes.cpp
    package_bits/package_input.cpp
    package_bits/refusal_inputs.cpp
    parity/parity_verdict.cpp
    solve_case_list.cpp
    solve_comparison.cpp
    solve_outcome_bits.cpp
    solve_wall_count.cpp
    trace_boundary_comparison.cpp)
target_include_directories(skeleton_solver_solve_cases PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${core_private_directory}")
target_link_libraries(skeleton_solver_solve_cases
    PUBLIC skeleton_solver::core skeleton_solver_oracle_reader skeleton_solver_googletest)
target_compile_definitions(skeleton_solver_solve_cases
    PUBLIC "SKELETON_SOLVER_ORACLE_DIRECTORY=\"${CMAKE_CURRENT_SOURCE_DIR}/oracle\""
    PRIVATE "SKELETON_SOLVER_PACKAGE_REFUSALS=\"${CMAKE_CURRENT_SOURCE_DIR}/package_bits/refusals\"")

add_executable(skeleton_solver_tests
    test_main.cpp
    test_registry.cpp
    fail_run.cpp
    same_bits.cpp
    hex_digits.cpp
    fp_control_register.cpp
    fp_environment_scope.cpp
    environment_listener.cpp
    version_tests.cpp
    same_bits_tests.cpp
    strong_value_tests.cpp
    fp_environment_tests.cpp
    probe_after.cpp
    refused_change.cpp
    pun_check_tests.cpp
    oracle_reader_tests.cpp
    oracle_reader_planted_tests.cpp
    oracle_reader_token_tests.cpp
    oracle_reader_value_tests.cpp
    oracle_reader_boundary_tests.cpp
    oracle_reader_boundary_planted_tests.cpp
    oracle_reader_boundary_value_tests.cpp
    planted_rows.cpp
    planted_text.cpp
    public_types_pun_checks.cpp
    numeric_tests.cpp
    token_reader.cpp
    numeric_answers.cpp
    numeric_scalar_evaluations.cpp
    numeric_vector_evaluations.cpp
    numeric_planar_evaluations.cpp
    numeric_sort_evaluations.cpp
    numeric_sort_tests.cpp
    numeric_hypotenuse_tests.cpp
    numeric_pun_checks.cpp
    numeric_reader_tests.cpp
    boundary_checks.cpp
    boundary_tests.cpp
    boundary_rows.cpp
    boundary_corpus_tests.cpp
    boundary_record_tests.cpp
    boundary_public_tests.cpp
    boundary_front_tests.cpp
    boundary_pun_checks.cpp
    demo_scenes.cpp
    picture_reading.cpp
    graph_fixtures.cpp
    headless_demo_class_counts.cpp
    headless_demo_tests.cpp
    headless_demo_scene_tests.cpp
    headless_demo_report_tests.cpp
    headless_demo_mapping_tests.cpp
    headless_demo_refusal_tests.cpp
    headless_demo_source_tests.cpp
    headless_demo_class_tests.cpp
    headless_demo_look_tests.cpp
    headless_demo_pun_checks.cpp
    solve_stages_checks.cpp
    solve_stages_colliding_pair.cpp
    solve_stages_secondary_bisector.cpp
    solve_stages_tests.cpp
    solve_stages_state_tests.cpp
    solve_stages_state_reflex_rows.cpp
    solve_stages_state_reflex_corner_rows.cpp
    solve_stages_graph_edit_tests.cpp
    solve_stages_pun_checks.cpp
    solve_stages_wall_time_tests.cpp
    solve_stages_causality_checks.cpp
    solve_stages_causality_scenes.cpp
    solve_stages_causality_tests.cpp
    solve_stages_causality_rate_rows.cpp
    solve_stages_denormalisation_tests.cpp
    solve_stages_link_states.cpp
    solve_stages_link_rings_tests.cpp
    solve_stages_link_queries_tests.cpp
    solve_stages_arrival_values.cpp
    solve_stages_arrival_comparison_tests.cpp
    solve_stages_arrival_construction_tests.cpp
    solve_stages_causality_pun_checks.cpp
    solve_stages_birth_states.cpp
    solve_stages_births_tests.cpp
    solve_stages_births_partition_tests.cpp
    solve_stages_births_refusal_tests.cpp
    solve_stages_children_tests.cpp
    solve_stages_births_pun_checks.cpp
    solve_stages_denormalisation_pun_checks.cpp
    solve_stages_split_states.cpp
    solve_stages_split_checks.cpp
    solve_stages_split_calls.cpp
    solve_stages_split_validation_rows.cpp
    solve_stages_split_event_rows.cpp
    solve_stages_split_offset_rows.cpp
    solve_stages_splits_pun_checks.cpp
    solve_stages_links_pun_checks.cpp
    solve_stages_arrivals_pun_checks.cpp
    solve_stages_layer_events_gather_rows.cpp
    solve_stages_layer_events_window_rows.cpp
    solve_stages_layer_events_handle_rows.cpp
    solve_stages_layer_events_pun_checks.cpp
    solve_stages_layer_link_states.cpp
    solve_stages_layer_links_birth_tests.cpp
    solve_stages_layer_links_split_tests.cpp
    solve_stages_layer_links_strike_tests.cpp
    solve_stages_layer_links_partition_tests.cpp
    solve_stages_layer_links_pun_checks.cpp
    solve_stages_third_fronts_link_tests.cpp
    solve_stages_merge_states.cpp
    solve_stages_whole_merge_states.cpp
    solve_stages_merges_runs_tests.cpp
    solve_stages_merges_bear_tests.cpp
    solve_stages_merges_whole_tests.cpp
    solve_stages_merges_pun_checks.cpp
    solve_stages_cross_rings_runs_tests.cpp
    solve_stages_cross_rings_whole_tests.cpp
    solve_stages_cross_rings_pun_checks.cpp
    solve_stages_third_fronts_facing_tests.cpp
    solve_stages_third_fronts_find_tests.cpp
    solve_stages_third_fronts_bear_tests.cpp
    solve_stages_third_fronts_attach_tests.cpp
    solve_stages_third_fronts_pun_checks.cpp
    solve_stages_layer_refusals_tests.cpp
    solve_stages_layer_refusals_pun_checks.cpp
    solve_stages_flat_ring_states.cpp
    solve_stages_flat_ring_scenes.cpp
    solve_stages_flat_rings_tests.cpp
    solve_stages_flat_rings_refusal_tests.cpp
    solve_stages_flat_rings_close_tests.cpp
    solve_stages_flat_rings_pun_checks.cpp
    solve_stages_builders.cpp
    solve_stages_layer_tests.cpp
    solve_stages_layer_refusals_step_tests.cpp
    solve_stages_layer_pun_checks.cpp
    solve_comparison_tests.cpp
    solve_stages_pipeline_tests.cpp
    solve_stages_summary_tests.cpp
    solve_stages_public_doubles_tests.cpp
    solve_stages_pipeline_pun_checks.cpp
    solve_stages_wound_rings.cpp
    solve_stages_components_tests.cpp
    solve_stages_components_pun_checks.cpp
    solve_stages_ring_children_tests.cpp
    solve_stages_ring_children_pun_checks.cpp
    solve_stages_holed_guard_tests.cpp
    solve_stages_holed_guard_pipeline_tests.cpp
    solve_stages_holed_guard_pun_checks.cpp
    solve_stages_scan_2072.cpp
    solve_stages_holed_driver_tests.cpp
    solve_stages_holed_driver_pun_checks.cpp
    solve_input_bits.cpp
    demo_case_fixtures.cpp
    number_rows.cpp
    interactive_demo_tests.cpp
    interactive_demo_input_file_tests.cpp
    interactive_demo_starting_input_tests.cpp
    interactive_demo_fault_tests.cpp
    interactive_demo_accepted_tests.cpp
    interactive_demo_file_tests.cpp
    interactive_demo_saving_tests.cpp
    scratch_directory.cpp
    interactive_demo_number_tests.cpp
    interactive_demo_replay_tests.cpp
    interactive_demo_edit_tests.cpp
    interactive_demo_edit_vertex_rows.cpp
    interactive_demo_edit_loop_rows.cpp
    interactive_demo_edit_weight_rows.cpp
    interactive_demo_panel_query_tests.cpp
    interactive_demo_session_tests.cpp
    interactive_demo_session_history_tests.cpp
    interactive_demo_session_kept_tests.cpp
    interactive_demo_session_preview_tests.cpp
    interactive_demo_session_opening_tests.cpp
    interactive_demo_session_position_tests.cpp
    interactive_demo_session_origin_tests.cpp
    interactive_demo_session_selecting_tests.cpp
    interactive_demo_session_fixtures.cpp
    interactive_demo_solve_fixtures.cpp
    interactive_demo_solved_tests.cpp
    interactive_demo_comparison_tests.cpp
    interactive_demo_inspection_tests.cpp
    interactive_demo_inspection_fixtures.cpp
    interactive_demo_inspection_input_rows.cpp
    interactive_demo_inspection_graph_rows.cpp
    interactive_demo_inspection_report_rows.cpp
    interactive_demo_inspection_numbering_rows.cpp
    interactive_demo_inspection_pun_checks.cpp
    interactive_demo_mapping_tests.cpp
    interactive_demo_camera_tests.cpp
    interactive_demo_camera_rows.cpp
    interactive_demo_wheel_rows.cpp
    interactive_demo_fill_tests.cpp
    interactive_demo_fill_rows.cpp
    interactive_demo_look_tests.cpp
    interactive_demo_look_rows.cpp
    interactive_demo_pointer_rows.cpp
    interactive_demo_picking_tests.cpp
    interactive_demo_picking_input_rows.cpp
    interactive_demo_picking_graph_rows.cpp
    interactive_demo_drag_tests.cpp
    interactive_demo_click_tests.cpp
    interactive_demo_placement_tests.cpp
    interactive_demo_canvas_fixtures.cpp
    interactive_demo_canvas_case_tests.cpp
    interactive_demo_canvas_tests.cpp
    interactive_demo_canvas_selection_tests.cpp
    interactive_demo_numbering_tests.cpp
    interactive_demo_solve_stepped_tests.cpp
    interactive_demo_worker_tests.cpp
    outcome_checks.cpp
    interactive_demo_dimmed_tests.cpp
    interactive_demo_pun_checks.cpp
    oracle_reader_outcome_rows.cpp
    oracle_reader_outcome_tests.cpp
    oracle_reader_solve_index_tests.cpp
    solve_index_invariants.cpp
    solve_topology_invariants.cpp
    solve_causality_oracles.cpp
    solve_invariants.cpp
    solve_invariants_rows.cpp
    solve_invariants_tests.cpp
    solve_stages_bisector_scenes.cpp
    solve_stages_bisector_birth_tests.cpp
    solve_stages_bisector_bound_tests.cpp
    solve_stages_bisector_first_tests.cpp
    solve_stages_bisectors_pun_checks.cpp
    solve_stages_ladder_states.cpp
    solve_stages_ladder_tests.cpp
    solve_stages_ladder_apply_tests.cpp
    solve_stages_ladder_pun_checks.cpp
    solve_stages_terminal_states.cpp
    solve_stages_pair_snap_tests.cpp
    solve_stages_pair_order_tests.cpp
    solve_stages_pair_ladder_tests.cpp
    solve_stages_triangle_solve_tests.cpp
    solve_stages_triangle_tests.cpp
    solve_stages_terminal_pun_checks.cpp
    solve_stages_hand_events.cpp
    solve_stages_event_order_tests.cpp
    solve_stages_coincidence_tests.cpp
    solve_stages_event_order_pun_checks.cpp
    solve_stages_coincidence_pun_checks.cpp
    solve_stages_pricing_checks.cpp
    solve_stages_pricing_states.cpp
    solve_stages_pricing_kind_rows.cpp
    solve_stages_pricing_head_on_rows.cpp
    solve_stages_pricing_event_rows.cpp
    solve_stages_pricing_bound_rows.cpp
    solve_stages_memo_rows.cpp
    solve_stages_best_event_rows.cpp
    solve_stages_driver_tests.cpp
    solve_stages_driver_step_tests.cpp
    solve_stages_driver_states.cpp
    solve_stages_driver_pun_checks.cpp
    solve_stages_refusals_tests.cpp
    solve_stages_refusals_pun_checks.cpp
    wavefront_invariants.cpp
    wavefront_invariants_tests.cpp
    solve_stages_pricing_pun_checks.cpp
    geometry_tests.cpp
    geometry_scenes.cpp
    geometry_check_tests.cpp
    geometry_shape_tests.cpp
    geometry_loop_tests.cpp
    geometry_environment_tests.cpp
    geometry_direction_angle_tests.cpp
    geometry_check_pun_checks.cpp
    geometry_environment_pun_checks.cpp
    geometry_direction_angle_pun_checks.cpp
    geometry_measure_tests.cpp
    solve_case_marks.cpp
    solve_steps_tests.cpp
    solve_arcs.cpp
    collinear_samples_checks.cpp
    solve_exhibit_checks.cpp
    solve_sound_tests.cpp
    unsettled_doubles.cpp
    diagnostic_queries.cpp
    repeated_solve.cpp
    solved_listed_case.cpp
    solve_exhibit_plants.cpp
    solve_exhibit_tests.cpp
    single_loop_tests.cpp
    single_loop_unwound_rows.cpp
    single_loop_invariant_rows.cpp
    single_loop_step_limit_rows.cpp
    single_loop_deviation_rows.cpp
    single_loop_parity_rows.cpp
    single_loop_demo_rows.cpp
    demo_row.cpp
    step_limit_row.cpp
    holed_tests.cpp
    holed_refused_rows.cpp
    holed_diff_07_rows.cpp
    holed_demo_rows.cpp
    package_bits_tests.cpp)
target_link_libraries(skeleton_solver_tests
    PRIVATE skeleton_solver_solve_cases skeleton_solver::geometry skeleton_solver_demo_replay
        skeleton_solver_demo_document skeleton_solver_demo_interaction skeleton_solver_demo_source)
target_compile_definitions(skeleton_solver_tests
    PRIVATE "SKELETON_SOLVER_TEST_MANIFEST=\"${CMAKE_CURRENT_SOURCE_DIR}/test_manifest.txt\"")
skeleton_solver_deploy_sanitizer_runtime(skeleton_solver_tests)

# The parity check runs outside CTest, so no suite's figure holds it.
# It spreads its cases across threads, so it links the threads library as the demo's worker does (SSC.D660).
find_package(Threads REQUIRED)
add_executable(skeleton_solver_parity parity/main.cpp parity/case_spreading.cpp)
target_link_libraries(skeleton_solver_parity PRIVATE skeleton_solver_solve_cases Threads::Threads)
target_compile_definitions(skeleton_solver_parity
    PRIVATE "SKELETON_SOLVER_DIFFERENCE_REGISTER=\"${PROJECT_SOURCE_DIR}/Notes/core/difference-register.md\"")
skeleton_solver_deploy_sanitizer_runtime(skeleton_solver_parity)

# What the Godot package's check compares its transcripts with (Godot package decisions 51 and 55 to 58); built by every
# preset, and run by `godot check` from the host's reference preset.
add_executable(skeleton_solver_package_bits package_bits/main.cpp)
target_link_libraries(skeleton_solver_package_bits PRIVATE skeleton_solver_solve_cases skeleton_solver_demo_document)
skeleton_solver_deploy_sanitizer_runtime(skeleton_solver_package_bits)

# The smoke is one translation unit that includes the library's sources, so it links no library and runs outside CTest.
add_executable(skeleton_solver_smoke smoke/unity_smoke.cpp)
target_compile_features(skeleton_solver_smoke PRIVATE ${core_compile_features})
target_include_directories(skeleton_solver_smoke PRIVATE
    ${core_include_directories}
    "${core_private_directory}")
skeleton_solver_deploy_sanitizer_runtime(skeleton_solver_smoke)

# The smoke lists its includes by hand, so configuring fails when a public header or a library source is missing, core's
# or geometry's; the unity probe, which nothing here compiles, is held to the library sources too.
set(smoke_source "${CMAKE_CURRENT_SOURCE_DIR}/smoke/unity_smoke.cpp")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${smoke_source}")
file(READ "${smoke_source}" smoke_text)
foreach(directory IN LISTS core_include_directories)
    file(GLOB_RECURSE public_headers CONFIGURE_DEPENDS RELATIVE "${directory}" "${directory}/*.h")
    foreach(header IN LISTS public_headers)
        string(FIND "${smoke_text}" "#include <${header}>" position)
        if(position EQUAL -1)
            message(FATAL_ERROR "unity_smoke.cpp does not include the public header <${header}>")
        endif()
    endforeach()
endforeach()
set(unity_probe "${CMAKE_CURRENT_SOURCE_DIR}/probes/numeric_unity.cpp")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${unity_probe}")
foreach(unit IN ITEMS "${smoke_source}" "${unity_probe}")
    file(READ "${unit}" unit_text)
    cmake_path(GET unit FILENAME unit_name)
    foreach(source IN LISTS core_sources geometry_sources)
        cmake_path(GET source FILENAME source_name)
        string(FIND "${unit_text}" "#include \"${source_name}\"" position)
        if(position EQUAL -1)
            message(FATAL_ERROR "${unit_name} does not include the library source \"${source_name}\"")
        endif()
    endforeach()
endforeach()

# A probe is compiled alone, as a static library so that it needs no main, with the preset's own compiler.
function(expect_pun_probe probe expectation diagnostic)
    set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
    try_compile(probe_compiled "${CMAKE_CURRENT_BINARY_DIR}/probes/${probe}"
        SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/probes/${probe}.cpp"
        CMAKE_FLAGS "-DINCLUDE_DIRECTORIES=${CMAKE_CURRENT_SOURCE_DIR};${core_include_directories}"
        CXX_STANDARD "${core_standard}"
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS "${core_extensions}"
        OUTPUT_VARIABLE probe_output)
    if(expectation STREQUAL "compiles")
        if(NOT probe_compiled)
            message(FATAL_ERROR "pun probe ${probe} must compile:\n${probe_output}")
        endif()
    else()
        if(probe_compiled)
            message(FATAL_ERROR "pun probe ${probe} must fail to compile")
        endif()
        if(NOT probe_output MATCHES "${diagnostic}")
            message(FATAL_ERROR "pun probe ${probe} must fail with '${diagnostic}':\n${probe_output}")
        endif()
    endif()
endfunction()

expect_pun_probe(pun_good compiles "")
expect_pun_probe(pun_field fails "accidental type pun")
expect_pun_probe(pun_parameter fails "accidental type pun")
expect_pun_probe(pun_missed_field fails "decomposes into|names were provided|names provided|number of identifiers")

include("${CMAKE_CURRENT_SOURCE_DIR}/register_suites.cmake")
# The runner stops a suite's program before CTest stops the runner, which would leave the program running.
set(suite_program_seconds 270)
set(suite_ctest_seconds 300)
skeleton_solver_register_suites(skeleton_solver_tests "${CMAKE_CURRENT_SOURCE_DIR}/test_manifest.txt"
    ${suite_program_seconds} ${suite_ctest_seconds})

if(SKELETON_SOLVER_VIEWER)
    add_executable(skeleton_solver_viewer_check viewer_check/canvas_checks.cpp viewer_check/drag_checks.cpp
        viewer_check/file_checks.cpp viewer_check/frame_driver.cpp viewer_check/frame_reading.cpp
        viewer_check/gesture_checks.cpp viewer_check/layout_checks.cpp viewer_check/main.cpp
        viewer_check/show_checks.cpp viewer_check/step_checks.cpp viewer_check/text_field_checks.cpp
        viewer_check/viewer_pun_checks.cpp)
    target_include_directories(skeleton_solver_viewer_check PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(skeleton_solver_viewer_check PRIVATE skeleton_solver_demo_viewer)
    skeleton_solver_deploy_sanitizer_runtime(skeleton_solver_viewer_check)
endif()
