#pragma once

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/loop_map.h>
#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/strong_value.h>
#include <skeleton_solver/vector2.h>

#include <cstddef>
#include <functional>
#include <optional>
#include <skeleton_solver_demo/selection.h>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_demo
{
struct session;
}

namespace skeleton_solver_demo::detail
{
using inspection_lines = std::vector<std::string>;
using loop_place = skeleton_solver::strong_value<struct loop_place_tag, std::size_t>;
using element_place = skeleton_solver::strong_value<struct element_place_tag, std::size_t>;

// A loop and one of its vertices or edges, which a loop holds as many of.
struct input_place
{
    loop_place loop;
    element_place element;
};

// The result of the shown outcome, or nothing for a refusal and where there is no outcome.
[[nodiscard]] std::optional<std::reference_wrapper<skeleton_solver::solve_result const>>
find_shown_result(session const& shown);
// The map of the loop in that place, or nothing where there is no result or it holds no such loop.
[[nodiscard]] std::optional<std::reference_wrapper<skeleton_solver::loop_map const>>
find_shown_loop_map(session const& shown, loop_place place);
// `(x, y)` in the shortest round trip.
[[nodiscard]] std::string make_point_text(skeleton_solver::vector2 point);

[[nodiscard]] inspection_lines inspect(session const& shown, std::monostate);
[[nodiscard]] inspection_lines inspect(session const& shown, skeleton_solver::loop_index selected);
[[nodiscard]] inspection_lines inspect(session const& shown, loop_vertex selected);
[[nodiscard]] inspection_lines inspect(session const& shown, loop_edge selected);
[[nodiscard]] inspection_lines inspect(session const& shown, skeleton_solver::node_id selected);
[[nodiscard]] inspection_lines inspect(session const& shown, skeleton_solver::edge_id selected);
}
