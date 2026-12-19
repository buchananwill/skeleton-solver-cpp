#pragma once

// The rows of the suite skeleton.solve_stages, one function for each feature's rows file.
namespace skeleton_solver_tests::detail
{
void add_state_rows();
void add_graph_edit_rows();
void add_links_rows();
void add_arrivals_rows();
void add_bisectors_rows();
}
