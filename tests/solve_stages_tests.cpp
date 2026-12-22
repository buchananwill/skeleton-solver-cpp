#include "solve_stages_rows.h"
#include "suites.h"

namespace skeleton_solver_tests
{
void add_solve_stages_tests()
{
    detail::add_state_rows();
    detail::add_graph_edit_rows();
    detail::add_wall_time_rows();
    detail::add_causality_rows();
    detail::add_denormalisation_rows();
    detail::add_link_ring_rows();
    detail::add_link_query_rows();
    detail::add_arrival_comparison_rows();
    detail::add_arrival_construction_rows();
    detail::add_split_validation_rows();
    detail::add_split_event_rows();
    detail::add_split_offset_rows();
    detail::add_bisector_birth_rows();
    detail::add_bisector_bound_rows();
    detail::add_bisector_first_rows();
    detail::add_ladder_rows();
    detail::add_ladder_apply_rows();
    detail::add_pair_snap_rows();
    detail::add_pair_order_rows();
    detail::add_pair_ladder_rows();
    detail::add_triangle_solve_rows();
    detail::add_triangle_rows();
    detail::add_event_order_rows();
    detail::add_coincidence_rows();
    detail::add_births_rows();
    detail::add_births_partition_rows();
    detail::add_births_refusal_rows();
    detail::add_children_rows();
    detail::add_pricing_kind_rows();
    detail::add_pricing_head_on_rows();
    detail::add_pricing_event_rows();
    detail::add_pricing_bound_rows();
    detail::add_memo_rows();
    detail::add_best_event_rows();
    detail::add_layer_gather_rows();
    detail::add_layer_window_rows();
    detail::add_layer_handling_rows();
    detail::add_layer_link_birth_rows();
    detail::add_layer_link_split_rows();
    detail::add_layer_link_strike_rows();
    detail::add_layer_link_partition_rows();
    detail::add_merge_run_rows();
    detail::add_merge_bear_rows();
    detail::add_whole_event_rows();
    detail::add_pipeline_rows();
    detail::add_summary_rows();
    detail::add_public_doubles_rows();
}
}
