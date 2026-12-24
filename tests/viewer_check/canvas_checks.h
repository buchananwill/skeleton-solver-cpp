#pragma once

#include "frame_image.h"

#include <optional>
#include <skeleton_solver_demo/source_failure.h>
#include <string>

namespace skeleton_solver_demo
{
struct viewer_state;
}

namespace skeleton_solver_tests::detail
{
// The first of the canvas's stated colours that no pixel of the canvas holds at full opacity (exit 6). The state is of
// the frame that was read, and its host's Dear ImGui context is current.
[[nodiscard]] std::optional<skeleton_solver_demo::source_failure>
find_missing_canvas_colour(frame_image const& image, skeleton_solver_demo::viewer_state const& state);
// Opens the case, types its outline's first vertex far off the canvas and holds every vertex handed to the renderer to
// the window's neighbourhood (demo 44).
[[nodiscard]] std::optional<skeleton_solver_demo::source_failure> find_unbounded_paint(std::string const& case_file);
// Opens the case, selects its outline's first edge and holds the halo handed to the renderer to reaching
// selection_margin past each end of the stroke, as well as to either side (canvas 10).
[[nodiscard]] std::optional<skeleton_solver_demo::source_failure> find_short_stroke_halo(std::string const& case_file);
}
