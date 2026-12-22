#pragma once

#include "frame_image.h"

#include <skeleton_solver/strong_value.h>

#include <optional>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/source_failure.h>

namespace skeleton_solver_demo
{
struct viewer_state;
}

namespace skeleton_solver_tests::detail
{
// The frame's pixels to a canvas point, across as x and down as y.
using pixel_density = skeleton_solver::strong_value<struct pixel_density_tag, skeleton_solver_demo::canvas_point>;

// Of the host whose Dear ImGui context is current.
[[nodiscard]] pixel_density get_pixel_density();
// A pixel of a fill span, clear of every stroke and dot, that does not have the region's colour. The state is of the
// frame that was read, whose labels are hidden.
[[nodiscard]] std::optional<skeleton_solver_demo::source_failure>
find_faded_fill(frame_image const& image, skeleton_solver_demo::viewer_state const& state);
// A skeleton edge painted with less ink than a line of its class's width holds.
[[nodiscard]] std::optional<skeleton_solver_demo::source_failure>
find_thin_edge(frame_image const& image, skeleton_solver_demo::viewer_state const& state);
}
