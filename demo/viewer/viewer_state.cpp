#include "viewer_state.h"

#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/source_failure.h>
#include <skeleton_solver_oracle/index_entry.h>
#include <vector>

namespace skeleton_solver_demo
{
viewer_state make_viewer_state(session const& opened, opening_kind opened_as)
{
    return viewer_state{
        .current = opened,
        .camera = opened_as,
        .canvas = canvas_size{},
        .origin = screen_origin{},
        .cases = std::vector<skeleton_solver_oracle::index_entry>{},
        .fields = field_texts{},
        .message = viewer_message{},
    };
}
}
