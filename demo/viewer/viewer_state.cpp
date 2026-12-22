#include "viewer_state.h"

#include <optional>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/session.h>
#include <utility>

namespace skeleton_solver_demo
{
viewer_state make_viewer_state(session const& opened, opening_kind opened_as, case_list cases)
{
    return viewer_state{
        .current = opened,
        .camera = opened_as,
        .canvas = canvas_size{},
        .origin = screen_origin{},
        .drag = std::nullopt,
        .placement = hole_placement::idle,
        .labels = id_labels::hidden,
        .cases = std::move(cases),
        .fields = field_texts{},
        .message = viewer_message{},
    };
}
}
