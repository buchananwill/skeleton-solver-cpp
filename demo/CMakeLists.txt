cmake_minimum_required(VERSION 3.24)
project(skeleton_solver_demo LANGUAGES CXX)

add_library(skeleton_solver_demo_drawing STATIC
    drawing/src/edge_class.cpp
    drawing/src/element_class.cpp
    drawing/src/element_colour.cpp
    drawing/src/graph_elements.cpp
    drawing/src/index_lookup.cpp
    drawing/src/input_elements.cpp
    drawing/src/look.cpp
    drawing/src/loop_class.cpp
    drawing/src/markup.cpp
    drawing/src/number_text.cpp
    drawing/src/page.cpp
    drawing/src/panel_canvas.cpp
    drawing/src/panel_view.cpp
    drawing/src/report.cpp
    drawing/src/report_lines.cpp
    drawing/src/spellings.cpp
    drawing/src/svg.cpp
    drawing/src/vertex_box.cpp)
target_include_directories(skeleton_solver_demo_drawing PUBLIC drawing/include)
target_link_libraries(skeleton_solver_demo_drawing PUBLIC skeleton_solver::core)

add_library(skeleton_solver_demo_document STATIC
    document/src/case_body.cpp
    document/src/case_file.cpp
    document/src/count_field.cpp
    document/src/field_readers.cpp
    document/src/format_input.cpp
    document/src/input_failure.cpp
    document/src/input_records.cpp
    document/src/located_failure.cpp
    document/src/number_field.cpp
    document/src/number_grammar.cpp
    document/src/parse_case.cpp
    document/src/parse_case_text.cpp
    document/src/record_cursor.cpp
    document/src/record_text.cpp
    document/src/record_words.cpp
    document/src/solve_input.cpp
    document/src/solve_stepped.cpp
    document/src/text_file.cpp)
target_include_directories(skeleton_solver_demo_document PUBLIC document/include)
target_link_libraries(skeleton_solver_demo_document PUBLIC skeleton_solver::core)

add_library(skeleton_solver_demo_replay STATIC replay/replay_source.cpp)
target_include_directories(skeleton_solver_demo_replay PUBLIC replay)
target_link_libraries(skeleton_solver_demo_replay
    PUBLIC skeleton_solver_demo_document skeleton_solver_demo_drawing skeleton_solver_oracle_reader)

add_library(skeleton_solver_demo_source STATIC source/solve_source.cpp)
target_include_directories(skeleton_solver_demo_source PUBLIC source)
target_link_libraries(skeleton_solver_demo_source
    PUBLIC skeleton_solver_demo_document skeleton_solver_demo_drawing)

find_package(Threads REQUIRED)
add_library(skeleton_solver_demo_interaction STATIC
    interaction/src/canvas_arithmetic.cpp
    interaction/src/canvas_graph_parts.cpp
    interaction/src/canvas_input_parts.cpp
    interaction/src/canvas_labels.cpp
    interaction/src/canvas_lines.cpp
    interaction/src/canvas_look.cpp
    interaction/src/canvas_refusal_marks.cpp
    interaction/src/canvas_view.cpp
    interaction/src/compose_canvas.cpp
    interaction/src/compose_report.cpp
    interaction/src/edit.cpp
    interaction/src/edit_history.cpp
    interaction/src/even_odd_fill.cpp
    interaction/src/graph_inspection.cpp
    interaction/src/graph_lines.cpp
    interaction/src/graph_nodes.cpp
    interaction/src/hole_placement.cpp
    interaction/src/input_emphasis.cpp
    interaction/src/input_lines.cpp
    interaction/src/input_points.cpp
    interaction/src/input_selection.cpp
    interaction/src/inspection.cpp
    interaction/src/kept_selection.cpp
    interaction/src/live_solve.cpp
    interaction/src/loop_site.cpp
    interaction/src/opened_input.cpp
    interaction/src/panel_queries.cpp
    interaction/src/point_text.cpp
    interaction/src/pointer.cpp
    interaction/src/pointer_edits.cpp
    interaction/src/pointer_reach.cpp
    interaction/src/refused_element.cpp
    interaction/src/removed_vertices.cpp
    interaction/src/segment_foot.cpp
    interaction/src/session.cpp
    interaction/src/session_shown.cpp
    interaction/src/shown_result.cpp
    interaction/src/solve_worker.cpp
    interaction/src/solved_elements.cpp)
target_include_directories(skeleton_solver_demo_interaction PUBLIC interaction/include)
target_link_libraries(skeleton_solver_demo_interaction
    PUBLIC skeleton_solver_demo_document skeleton_solver_demo_drawing skeleton_solver_demo_replay Threads::Threads)

add_executable(skeleton_svg skeleton_svg/main.cpp)
target_link_libraries(skeleton_svg PRIVATE skeleton_solver_demo_source)
skeleton_solver_deploy_sanitizer_runtime(skeleton_svg)

if(SKELETON_SOLVER_VIEWER)
    add_subdirectory(viewer)
endif()
