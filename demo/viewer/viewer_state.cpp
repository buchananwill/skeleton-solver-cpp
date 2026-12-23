#include "viewer_state.h"

#include <optional>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/opened_input.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/solve_worker.h>
#include <skeleton_solver_oracle/index_entry.h>
#include <utility>

namespace skeleton_solver_demo
{
viewer_state make_viewer_state(session const& opened, opening_kind opened_as, case_list cases)
{
    return viewer_state{
        .current = opened,
        .worker = start_solve_worker(),
        .camera = opened_as,
        .canvas = canvas_size{},
        .origin = screen_origin{},
        .drag = std::nullopt,
        .placement = hole_placement::idle,
        .labels = id_labels::hidden,
        .cases = std::move(cases),
        .fields = field_texts{},
        .message = viewer_message{},
        .listed = skeleton_solver_oracle::case_roster::none,
    };
}

void replace_session(viewer_state& state, opened_input const& opened)
{
    state.current = opened.shown;
    state.camera = opened.kind;
    state.listed = opened.listed;
    state.drag.reset();
    state.placement = hole_placement::idle;
    state.message = viewer_message{};
}
}
