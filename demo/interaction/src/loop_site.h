#pragma once

#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/strong_value.h>

#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/solve_input.h>
#include <vector>

namespace skeleton_solver_demo::detail
{
using loop_slot = skeleton_solver::strong_value<struct loop_slot_tag, std::size_t>;
using element_slot = skeleton_solver::strong_value<struct element_slot_tag, std::size_t>;

struct loop_site
{
    loop_slot loop;
    element_slot element;
};

// A loop has as many edges as vertices, so one count ranges the id of either.
[[nodiscard]] std::optional<loop_site> find_site(solve_input const& input, skeleton_solver::loop_index loop,
                                                 int element);
// Every vertex's place, by loop and then by vertex, which is also the place of the edge leaving it.
[[nodiscard]] std::vector<loop_site> list_sites(solve_input const& input);
// Whether the loop gives each of its edges a weight; an unweighted loop and one of the wrong length do not.
[[nodiscard]] bool is_weighted(input_loop const& loop);
// A vertex inserted on an edge goes directly after the edge's first vertex.
[[nodiscard]] element_slot get_insertion_slot(loop_site const& site);
}
