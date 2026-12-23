#include "interactive_demo_rows.h"
#include "suites.h"

namespace skeleton_solver_tests
{
void add_interactive_demo_tests()
{
    detail::add_input_file_rows();
    detail::add_input_fault_rows();
    detail::add_input_accepted_rows();
    detail::add_starting_input_rows();
    detail::add_case_file_rows();
    detail::add_input_saving_rows();
    detail::add_number_field_rows();
    detail::add_replay_rows();
    detail::add_edit_rows();
    detail::add_session_rows();
    detail::add_solved_rows();
    detail::add_comparison_rows();
    detail::add_panel_query_rows();
    detail::add_inspection_rows();
    detail::add_mapping_rows();
    detail::add_camera_rows();
    detail::add_fill_rows();
    detail::add_look_rows();
    detail::add_picking_rows();
    detail::add_drag_rows();
    detail::add_click_rows();
    detail::add_placement_rows();
    detail::add_canvas_case_rows();
    detail::add_canvas_rows();
    detail::add_canvas_selection_rows();
    detail::add_numbering_label_rows();
    detail::add_solve_stepped_rows();
    detail::add_worker_rows();
    detail::add_dimmed_rows();
}
}
