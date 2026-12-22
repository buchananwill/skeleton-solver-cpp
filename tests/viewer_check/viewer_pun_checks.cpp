#include "canvas_parts.h"
#include "pun_check.h"
#include "sdl_host.h"
#include "step_positions.h"
#include "viewer_layout.h"
#include "viewer_state.h"

SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::field_texts, filter, open, save);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::viewer_state, current, camera, canvas, origin, drag, placement,
                             labels, cases, fields, message);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::sdl_host, window, renderer, imgui, presented_frames);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::detail::column_widths, side, canvas);

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::make_viewer_state));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::open_host));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::poll_events));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::render_frame));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::present_frame));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::run_frame));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::should_show_window));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::detail::get_window_extent));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::detail::split_columns));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::detail::get_step_position));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::detail::get_step_at));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::detail::move_step));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::detail::find_failed_step));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::detail::make_position_text));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::detail::get_canvas_point));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::detail::paint_canvas));
