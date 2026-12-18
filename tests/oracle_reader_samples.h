#pragma once

#include <string_view>

namespace skeleton_solver_tests
{
// Hand-written files of the oracle's grammar, with values chosen to be told apart rather than solved.
inline constexpr std::string_view sample_solved_case = R"(skeleton_case 1
loops 1
loop 0 3
vertex 0 0 0 0
vertex 0 1 2 4
vertex 0 2 4 0
weights 0 -
option perceptual_floor -
option noise_floor -
option winding -
outcome solved
complete 1
normalisation 2 2 0.25 4 0
vertex_to_node 0 3 0 - 2
edge_to_edge 0 3 0 1 2
reversed 0 0
diagnostics 1
diagnostic 0 causality_violation offset edge 3 0.5
exterior_nodes 3
exterior_weights 3 1 1 1
loop_table 1
loop_span 0 0 3
snapshots 2 1
snapshot 0 3 6
node 0 0 0
node 1 2 4
node 2 4 0
in 0 1 2
in 1 1 0
in 2 1 1
out 0 2 0 3
out 1 2 1 4
out 2 2 2 5
edge 0 0 1 0
edge 1 1 0 1
edge 2 2 -1 0
edge 3 0 1 1
edge 4 1 0 -1
edge 5 2 -1 1
target 0 1
target 1 2
target 2 0
target 3 -
target 4 -
target 5 -
interior 3 0 2 inf
interior 4 1 0 inf
interior 5 2 1 inf
max_offset 3 1.5
max_offset 4 1.25
max_offset 5 -
culled 3 0
culled 4 0
culled 5 1
snapshot 1 4 6
node 3 2 1.25
in 3 3 3 4 5
out 3 0
target 3 3
target 4 3
target 5 3
end
)";

inline constexpr std::string_view sample_refused_case = R"(skeleton_case 1
loops 1
loop 0 3
vertex 0 0 0 0
vertex 0 1 2 4
vertex 0 2 4 0
weights 0 3 1 0 1
option perceptual_floor 0.5
option noise_floor -
option winding as_given
outcome refused weight_not_finite_positive 0 edge 1
end
)";

inline constexpr std::string_view sample_index = R"(skeleton_index 1
upstream 206b78d9c5604c3f42eea67ad9ea30da7d26be00
runtime node 24.6.0 v8 13.6 win32 x64
compiler typescript 5.9.3 3ae902c9
cases 2
case single triangle upstream clean Triangle
case holed two_words d12 known_defect Two  Words (holed)
end
)";

inline constexpr std::string_view sample_trace = R"(skeleton_trace 1
boundaries 2
exterior 3
boundary 0 3 6 6
inputs 1
input 0 3 3 4 5
position 0 -0.5 -0.5
position 1 0 0.5
position 2 0.5 -0.5
max_offset 3 0.5
max_offset 4 0.25
max_offset 5 -
accepted 0 0
accepted 1 0
accepted 2 0
accepted 3 0
accepted 4 0
accepted 5 0
link 3 4 5
link 4 5 3
link 5 3 -
boundary 1 4 6 6
inputs 0
position 3 0 -0.25
accepted 0 1
accepted 1 1
accepted 2 1
accepted 3 1
accepted 4 1
accepted 5 1
link 3 - -
link 4 - -
link 5 - -
end
)";

inline constexpr std::string_view sample_numbers = R"(skeleton_numbers 1
number 1 3ff0000000000000
end
)";
}
