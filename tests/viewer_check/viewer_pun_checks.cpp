#include "canvas_commands.h"
#include "canvas_mapping.h"
#include "canvas_paint.h"
#include "case_files.h"
#include "disableable_button.h"
#include "frame_driver.h"
#include "panel_widgets.h"
#include "panels.h"
#include "pun_check.h"
#include "sdl_host.h"
#include "step_positions.h"
#include "viewer_layout.h"
#include "viewer_state.h"

// A window_position is a point, whose (x, y) is scope 68's exemption, so it holds no pair to check.
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::field_texts, filter, open, save);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::viewer_state, current, worker, camera, canvas, origin, drag,
                             placement, labels, cases, fields, message, listed);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::sdl_host, window, renderer, imgui, presented_frames);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::detail::column_widths, side, canvas);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_tests::detail::case_window, state, host);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_tests::detail::key_press, key, held);

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::make_viewer_state));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::open_host));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::poll_events));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::render_frame));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::present_frame));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::run_frame));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::should_show_window));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::detail::get_window_extent));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::detail::split_columns));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::detail::draw_bound_field));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::replace_session));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::detail::open_file));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::detail::draw_entered_field));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::detail::get_step_position));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::detail::get_step_at));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::detail::move_step));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::detail::find_failed_step));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::detail::make_position_text));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::detail::get_canvas_point));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::detail::get_window_position));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::detail::get_screen_origin));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::detail::get_points));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::detail::get_window_length));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::detail::place_hole));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::detail::draw_canvas_panel));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::detail::draw_disableable_button));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::detail::paint_canvas));
