#pragma once

#include <skeleton_solver/strong_value.h>

#include <optional>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/pointer.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/solve_worker.h>
#include <skeleton_solver_demo/source_failure.h>
#include <skeleton_solver_oracle/index_entry.h>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_demo
{
struct opened_input;

using screen_origin = skeleton_solver::strong_value<struct screen_origin_tag, canvas_point>;
using case_filter_text = skeleton_solver::strong_value<struct case_filter_text_tag, std::string>;
using open_path_text = skeleton_solver::strong_value<struct open_path_text_tag, std::string>;
using save_path_text = skeleton_solver::strong_value<struct save_path_text_tag, std::string>;
using viewer_message = skeleton_solver::strong_value<struct viewer_message_tag, std::string>;
using case_list = std::variant<std::vector<skeleton_solver_oracle::index_entry>, source_failure>;

enum class hole_placement { idle, armed }; // armed: the next primary click on the canvas places a hole

struct field_texts
{
    case_filter_text filter;
    open_path_text open;
    save_path_text save;
};

struct viewer_state
{
    session current;
    solve_worker worker;                                             // one for every session
    std::variant<opening_kind, skeleton_solver_demo::camera> camera; // the kind until a frame knows the canvas's size
    canvas_size canvas;                                              // of the last frame
    screen_origin origin;                                            // the canvas's top left, of the last frame
    std::optional<vertex_drag> drag;
    hole_placement placement{};
    id_labels labels{};
    case_list cases;
    field_texts fields;
    viewer_message message;
    skeleton_solver_oracle::case_roster listed{}; // of the list entry the case was opened from
};

[[nodiscard]] viewer_state make_viewer_state(session const& opened, opening_kind opened_as,
                                             case_list cases); // starts the worker
void replace_session(viewer_state& state, opened_input const& opened);
}
