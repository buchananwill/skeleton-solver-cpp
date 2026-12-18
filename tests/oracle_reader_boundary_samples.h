#pragma once

#include <string_view>

namespace skeleton_solver_tests
{
// Hand-written files of the boundary data's grammar, with values chosen to be told apart rather than computed.
inline constexpr std::string_view sample_prepared_boundary = R"(skeleton_boundary 1
loops 1
loop 0 4
vertex 0 0 0 0
vertex 0 1 0 8
vertex 0 2 8 8
vertex 0 3 8 0
weights 0 4 1 2 3 4
option perceptual_floor 0.5
option noise_floor -
option winding -
outcome prepared
normalisation 4 2 0.125 8 0
loop_table 1
loop_span 0 0 3
vertex_to_node 0 4 2 1 - 0
edge_to_edge 0 4 1 0 0 2
reversed 0 1
unit_vertex 0 0.5 -0.5
unit_vertex 1 0 0.25
unit_vertex 2 -0.5 -0.25
exterior_weights 3 3 2 1
diagnostics 2
diagnostic 0 vertices_canonicalised
diagnostic 1 winding_normalised
outline 2 crossing contact
for_solve solved 3 1 0.25 2 4
for_solve_vertex 0 -0.5 -0.5
for_solve_vertex 1 -0.5 0.5
for_solve_vertex 2 0.5 0.75
for_solve_remap 4 0 1 - 2
end
)";

inline constexpr std::string_view sample_holed_refused_boundary = R"(skeleton_boundary 1
loops 2
loop 0 3
vertex 0 0 0 0
vertex 0 1 2 4
vertex 0 2 4 0
weights 0 -
loop 1 3
vertex 1 0 1 1
vertex 1 1 3 1
vertex 1 2 2 2
weights 1 3 1 1 1
option perceptual_floor -
option noise_floor -
option winding as_given
outcome refused loop_conflict 1 -
end
)";

inline constexpr std::string_view sample_single_refused_boundary = R"(skeleton_boundary 1
loops 1
loop 0 3
vertex 0 0 0 0
vertex 0 1 2 4
vertex 0 2 4 0
weights 0 -
option perceptual_floor -
option noise_floor 0.25
option winding -
outcome refused extent_out_of_range - -
for_solve refused weight_not_finite_positive 0 edge 2
end
)";

inline constexpr std::string_view sample_boundary_index = R"(skeleton_boundary_index 1
upstream 206b78d9c5604c3f42eea67ad9ea30da7d26be00
runtime node 24.6.0 v8 13.6 win32 x64
compiler typescript 5.9.3 3ae902c9
blocking winding_normalised 0
blocking vertices_canonicalised 0
blocking step_failure 1
blocking unresolved_edges 1
blocking coaxial_completion 0
blocking causality_violation 0
blocking simultaneous_across_rings 1
blocking multi_ring_step_refused 1
blocking holed_topology_violation 1
blocking holed_equal_time_violation 1
blocking holed_time_order_violation 1
blocking holed_planarity_violation 1
blocking holed_unculled_self_loop 0
corpus_outline single two_words 2 degenerate zero_perimeter
cases 2
case winding first_case
case extent second_case
end
)";
}
