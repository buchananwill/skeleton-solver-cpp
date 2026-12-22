add_library(skeleton_solver_demo_viewer STATIC # the window: the interaction, SDL3 and Dear ImGui
    canvas_commands.cpp
    canvas_input.cpp
    canvas_keys.cpp
    canvas_mapping.cpp
    canvas_paint.cpp
    canvas_panel.cpp
    case_files.cpp
    case_panel.cpp
    colour_channels.cpp
    disableable_button.cpp
    draw_viewer.cpp
    edit_buttons.cpp
    input_panel.cpp
    input_selection.cpp
    inspection_panel.cpp
    key_focus.cpp
    option_fields.cpp
    outcome_switches.cpp
    panel_widgets.cpp
    report_panel.cpp
    sdl_host.cpp
    step_bar.cpp
    step_positions.cpp
    style_scale.cpp
    view_buttons.cpp
    viewer_layout.cpp
    viewer_state.cpp)
target_include_directories(skeleton_solver_demo_viewer PUBLIC .)
# The fields give UTF-8, and Windows reads a narrow path as UTF-8 only in a program whose manifest says so.
target_sources(skeleton_solver_demo_viewer INTERFACE utf8_paths.manifest)
target_link_libraries(skeleton_solver_demo_viewer PUBLIC skeleton_solver_demo_interaction skeleton_solver_imgui)
target_compile_definitions(skeleton_solver_demo_viewer PUBLIC
    "SKELETON_SOLVER_ORACLE_DIRECTORY=\"${CMAKE_SOURCE_DIR}/tests/oracle\"")

add_executable(skeleton_viewer main.cpp) # links the window alone
target_link_libraries(skeleton_viewer PRIVATE skeleton_solver_demo_viewer)
skeleton_solver_deploy_sanitizer_runtime(skeleton_viewer)
