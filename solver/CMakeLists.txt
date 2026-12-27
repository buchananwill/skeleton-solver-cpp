cmake_minimum_required(VERSION 3.24)
project(skeleton_solver LANGUAGES CXX)

add_library(skeleton_solver_core STATIC
    src/fp_environment.cpp
    src/number_semantics.cpp
    src/index_checks.cpp
    src/vector_finiteness.cpp
    src/hypotenuse.cpp
    src/binary_exponent.cpp
    src/tolerances.cpp
    src/vector_math.cpp
    src/ray_intersection.cpp
    src/planar_geometry.cpp
    src/ring.cpp
    src/loop_crossing.cpp
    src/refusal.cpp
    src/skeleton_normalisation.cpp
    src/normalisation_conversions.cpp
    src/weight_door.cpp
    src/canonicalisation.cpp
    src/loop_maps.cpp
    src/loop_relations.cpp
    src/outline_rules.cpp
    src/boundary_settings.cpp
    src/input_checks.cpp
    src/loop_winding.cpp
    src/boundary.cpp
    src/canonicalise_for_solve.cpp
    src/diagnostic_blocking.cpp
    src/skeleton_hole_count.cpp
    src/step_driver.cpp
    src/step_failure.cpp
    src/exterior_graph.cpp
    src/graph_edits.cpp
    src/edge_queries.cpp
    src/solver_state.cpp
    src/wall_time.cpp
    src/causality_readers.cpp
    src/causality_check.cpp
    src/holed_guard.cpp
    src/graph_denormalisation.cpp
    src/wavefront_links.cpp
    src/arrivals.cpp
    src/wall_queries.cpp
    src/split_validation.cpp
    src/split_offset.cpp
    src/split_events.cpp
    src/bisection.cpp
    src/diagnostic_construction.cpp
    src/terminal_ladder.cpp
    src/parallel_closure.cpp
    src/edge_ray_intersection.cpp
    src/pair_snap.cpp
    src/terminal_solve.cpp
    src/terminal_cases.cpp
    src/event_order.cpp
    src/event_precedence.cpp
    src/layer_events.cpp
    src/collision_handling.cpp
    src/coincident_events.cpp
    src/layer_births.cpp
    src/layer_children.cpp
    src/vertex_event.cpp
    src/cross_ring_runs.cpp
    src/whole_events.cpp
    src/third_fronts.cpp
    src/ring_components.cpp
    src/layer_refusals.cpp
    src/flat_rings.cpp
    src/flat_ring_closing.cpp
    src/ring_children.cpp
    src/several_rings.cpp
    src/layer.cpp
    src/layer_resolution.cpp
    src/unaccepted_edges.cpp
    src/collision.cpp
    src/layer_links.cpp
    src/layer_link_slots.cpp
    src/layer_link_partitions.cpp
    src/public_doubles.cpp
    src/solve_summary.cpp
    src/solve_pipeline.cpp
    src/solve_skeleton.cpp
    src/solve_skeleton_stepped.cpp)
add_library(skeleton_solver::core ALIAS skeleton_solver_core)

target_compile_features(skeleton_solver_core PUBLIC cxx_std_20)
set_target_properties(skeleton_solver_core PROPERTIES CXX_EXTENSIONS OFF)
target_include_directories(skeleton_solver_core PUBLIC include)

add_library(skeleton_solver_geometry STATIC
    src/direction_angle.cpp
    src/geometry_environment.cpp
    src/geometry_error_text.cpp
    src/geometry_checks.cpp
    src/geometry_measures.cpp
    src/same_value_zero_key.cpp
    src/node_times.cpp
    src/node_offsets.cpp)
add_library(skeleton_solver::geometry ALIAS skeleton_solver_geometry)

target_link_libraries(skeleton_solver_geometry PUBLIC skeleton_solver::core)
set_target_properties(skeleton_solver_geometry PROPERTIES CXX_EXTENSIONS OFF)
