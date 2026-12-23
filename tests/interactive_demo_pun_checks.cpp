#include "../demo/interaction/src/solve_boxes.h"
#include "pun_check.h"
#include "replay_source.h"

#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/canvas_look.h>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/edit.h>
#include <skeleton_solver_demo/input_file.h>
#include <skeleton_solver_demo/live_solve.h>
#include <skeleton_solver_demo/located_failure.h>
#include <skeleton_solver_demo/number_field.h>
#include <skeleton_solver_demo/opened_input.h>
#include <skeleton_solver_demo/panel_queries.h>
#include <skeleton_solver_demo/pointer.h>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/solve_input.h>
#include <skeleton_solver_demo/solve_stepped.h>
#include <skeleton_solver_demo/solve_worker.h>
#include <skeleton_solver_demo/solved_outcome.h>
#include <skeleton_solver_demo/text_file.h>

SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::input_loop, vertices, weights);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::solve_input, loops, perceptual_floor, noise_floor, winding);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::parsed_case, input, ending);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::failure_position, path, line);

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::parse_case));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::format_solve_input));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::read_case_file));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::write_solve_input));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::make_located_failure));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::format_number));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::parse_number));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::did_write_text));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::read_replay_scene));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::read_replay_case));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::read_replay_list));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::make_solve_input));

SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::loop_vertex, loop, vertex);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::loop_edge, loop, edge);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::move_vertex, vertex, position);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::insert_vertex, edge, position);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::delete_vertex, vertex);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::add_hole, half_side, centre);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::delete_hole, loop);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::reverse_loop, loop);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::set_weight, edge, weight);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::clear_weights, loop);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::set_perceptual_floor, value);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::set_noise_floor, value);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::set_winding, value);

// A canvas_point is a point, whose (x, y) is scope 68's exemption, so it holds no pair to check.
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::canvas_size, width, height);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::camera, scale, centre);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::canvas_view, size, camera);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::fill_span, row, left, right);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::canvas_stroke, drawn_as, emphasis, ends);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::canvas_dot, drawn_as, emphasis, centre);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::canvas_label, at, kind, text);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::canvas_drawing, ground, fill, strokes, dots, labels, not_drawn);
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::fill_even_odd));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::get_dot_radius));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::make_dashes));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::find_heading));
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::segment_heading, step, length);
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::compose_canvas));

SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::vertex_drag, vertex, from, pressed);
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::pick_element));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::make_drag_edit));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::make_insert_edit));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::make_hole_edit));

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::apply_edit));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::make_opening_camera));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::make_unit_camera));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::fit_camera));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::pan_camera));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::zoom_camera));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::zoom_by_wheel));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::map_to_canvas));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::map_to_caller));

SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::session, history, preview, previewed, opened, first, requested,
                             solved, differences, origin, step, selected);

// A constructor's address cannot be taken, so its parameters are written out.
SKELETON_SOLVER_CHECK_PARAMETERS(void(skeleton_solver_demo::solve_input const&));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(&skeleton_solver_demo::edit_history::commit));

SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::make_session));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::make_replay_session));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::open_session));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::make_edit));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::preview_edit));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::show_step));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::show_origin));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::select_element));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::select_diagnostic));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::note_solve_request));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::take_solved_outcome));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::update_solve));

SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::opened_input, shown, kind, listed);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::entered_floor, value);
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::open_input));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::find_vertex_position));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::holds_edge));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::find_weight));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::make_replay_case_path));

SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::solved_outcome, generation, outcome);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::solve_worker, boxes, newest, thread);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::detail::solve_request, generation, input);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_demo::detail::solve_boxes, guard, requested, request, result);
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::solve_stepped));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::request_solve));
SKELETON_SOLVER_CHECK_PARAMETERS(decltype(skeleton_solver_demo::poll_solve));
