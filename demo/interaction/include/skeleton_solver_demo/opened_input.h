#pragma once

#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/source_failure.h>
#include <skeleton_solver_oracle/index_entry.h>
#include <string>
#include <variant>

namespace skeleton_solver_demo
{
// A session to put in the window, how the camera frames it, and the roster its case list entry gave it.
struct opened_input
{
    session shown;
    opening_kind kind{};
    skeleton_solver_oracle::case_roster listed{};
};

[[nodiscard]] opened_input make_starting_opened();
// `listed` is `none` for a path that no list entry named.
[[nodiscard]] std::variant<opened_input, source_failure> open_input(std::string const& path,
                                                                    skeleton_solver_oracle::case_roster listed);
}
