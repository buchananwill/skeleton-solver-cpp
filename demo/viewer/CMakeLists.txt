add_library(skeleton_solver_demo_viewer STATIC # the window: the interaction, SDL3 and Dear ImGui
    case_panel.cpp
    draw_viewer.cpp
    input_panel.cpp
    inspection_panel.cpp
    panel_widgets.cpp
    report_panel.cpp
    sdl_host.cpp
    viewer_layout.cpp
    viewer_state.cpp)
target_include_directories(skeleton_solver_demo_viewer PUBLIC .)
target_link_libraries(skeleton_solver_demo_viewer PUBLIC skeleton_solver_demo_interaction skeleton_solver_imgui)
target_compile_definitions(skeleton_solver_demo_viewer PUBLIC
    "SKELETON_SOLVER_ORACLE_DIRECTORY=\"${CMAKE_SOURCE_DIR}/tests/oracle\"")

add_executable(skeleton_viewer main.cpp) # links the window alone
target_link_libraries(skeleton_viewer PRIVATE skeleton_solver_demo_viewer)
skeleton_solver_deploy_sanitizer_runtime(skeleton_viewer)
