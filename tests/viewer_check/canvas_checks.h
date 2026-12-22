#pragma once

#include <cstdint>
#include <optional>
#include <skeleton_solver_demo/source_failure.h>
#include <string>
#include <vector>

namespace skeleton_solver_demo
{
struct viewer_state;
}

namespace skeleton_solver_tests::detail
{
struct frame_image
{
    int width{};
    std::vector<std::uint32_t> pixels; // 0xAARRGGBB of each, row by row

    bool operator==(frame_image const&) const = default;
};

// The first of the background's, the region's and the unresolved edges' colours that no pixel of the canvas holds
// (exit 6). The state is of the frame that was read, and its host's Dear ImGui context is current.
[[nodiscard]] std::optional<skeleton_solver_demo::source_failure>
find_missing_canvas_colour(frame_image const& image, skeleton_solver_demo::viewer_state const& state);
// Opens the case, presses its outline's first vertex, moves and releases, as SDL events, and holds the drag to
// `make_drag_edit`'s position and one committed state (exit 6).
[[nodiscard]] std::optional<skeleton_solver_demo::source_failure> find_failed_drag(std::string const& case_file);
}
