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
    drawing/src/markup.cpp
    drawing/src/number_text.cpp
    drawing/src/page.cpp
    drawing/src/panel_canvas.cpp
    drawing/src/panel_view.cpp
    drawing/src/report.cpp
    drawing/src/report_lines.cpp
    drawing/src/spellings.cpp
    drawing/src/svg.cpp)
target_include_directories(skeleton_solver_demo_drawing PUBLIC drawing/include)
target_link_libraries(skeleton_solver_demo_drawing PUBLIC skeleton_solver::core)

add_library(skeleton_solver_demo_source STATIC source/oracle_source.cpp)
target_include_directories(skeleton_solver_demo_source PUBLIC source)
target_link_libraries(skeleton_solver_demo_source
    PUBLIC skeleton_solver_demo_drawing
    PRIVATE skeleton_solver_oracle_reader)

add_executable(skeleton_svg skeleton_svg/main.cpp)
target_link_libraries(skeleton_svg PRIVATE skeleton_solver_demo_source)
skeleton_solver_deploy_sanitizer_runtime(skeleton_svg)
