#pragma once

// The rows of the suite skeleton.solve_stages, one function for each feature's rows file.
namespace skeleton_solver_tests::detail
{
void add_state_rows();
void add_graph_edit_rows();
void add_wall_time_rows();
void add_causality_rows();
void add_denormalisation_rows();
void add_link_ring_rows();
void add_link_query_rows();
void add_arrival_comparison_rows();
void add_arrival_construction_rows();
void add_split_validation_rows();
void add_split_event_rows();
void add_split_offset_rows();
void add_bisector_birth_rows();
void add_bisector_bound_rows();
void add_bisector_first_rows();
void add_ladder_rows();
void add_ladder_apply_rows();
void add_event_order_rows();
void add_coincidence_rows();
void add_births_rows();
void add_births_partition_rows();
void add_births_refusal_rows();
void add_children_rows();
void add_pricing_kind_rows();
void add_pricing_head_on_rows();
void add_pricing_event_rows();
void add_pricing_bound_rows();
void add_memo_rows();
void add_best_event_rows();
void add_layer_gather_rows();
void add_layer_window_rows();
void add_layer_handling_rows();
void add_layer_link_birth_rows();
void add_layer_link_split_rows();
void add_layer_link_strike_rows();
void add_layer_link_partition_rows();
void add_merge_run_rows();
void add_merge_bear_rows();
void add_whole_event_rows();
}
