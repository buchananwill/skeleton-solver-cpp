#pragma once

#include "collision_event.h"
#include "cross_ring_runs.h"
#include "solve_stages_hand_events.h"
#include "solve_stages_merge_states.h"
#include "step_failure.h"
#include "third_fronts.h"
#include "wavefront_member.h"
#include "whole_events.h"

#include <skeleton_solver/element_ids.h>

#include <array>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver::detail
{
struct layer_links;
struct solver_state;
}

// The hand-written whole merges and cuts of the whole-merge and third-front rows of skeleton.solve_stages.
namespace skeleton_solver_tests::detail
{
using run_pair_numbers = std::array<run_numbers, 2>; // the run on the ring first in order, then the other
using placement_numbers = std::variant<ring_numbers, run_pair_numbers>;
using whole_verdict = std::optional<std::vector<skeleton_solver::detail::whole_merge>>;
using whole_result = skeleton_solver::detail::step_result<whole_verdict>;

struct placed_numbers
{
    merge_edge_numbers edges;
    placement_numbers placement;
};

using expected_wholes = std::vector<placed_numbers>;

struct whole_row
{
    std::string name;
    std::vector<ring_numbers> rings;
    std::vector<hand_event> given;
    std::optional<expected_wholes> expected; // absent where the events are not whole
};

struct expected_third_front
{
    std::vector<int> instigators; // of the splits, in their order
    std::optional<skeleton_solver::detail::third_front_cut> cut;
};

void check_find_whole(whole_row const& row);
void expect_third_front(std::optional<skeleton_solver::detail::third_front> const& actual,
                        std::optional<expected_third_front> const& expected);
// The births, links and divisions of `make_cut_across` borne at node 1 by `make_whole_across`'s arrivals.
void expect_cut_across(skeleton_solver::detail::solver_state const& state,
                       skeleton_solver::detail::layer_links const& layer,
                       std::vector<skeleton_solver::detail::birth_token> const& born);
[[nodiscard]] skeleton_solver::detail::whole_merge
make_ring_merge(merge_edge_numbers const& edges, ring_numbers const& ring,
                std::optional<skeleton_solver::detail::third_front> meeting);
[[nodiscard]] skeleton_solver::detail::merge_termination make_termination(arrival_numbers const& arrivals,
                                                                          skeleton_solver::node_id node);
[[nodiscard]] skeleton_solver::detail::cross_ring_runs make_cross_runs(run_pair_numbers const& runs);
// The merge of 9, 10 and 13 of the holed state, as one run on each ring.
[[nodiscard]] skeleton_solver::detail::whole_merge
make_whole_across(std::optional<skeleton_solver::detail::third_front> meeting);
// The merge of 9 and 10 of the holed state, on its outer ring.
[[nodiscard]] skeleton_solver::detail::whole_merge
make_whole_on_outer_ring(std::optional<skeleton_solver::detail::third_front> meeting);
[[nodiscard]] skeleton_solver::detail::wavefront_segment make_segment_on_wall_two();
[[nodiscard]] skeleton_solver::detail::wavefront_segment make_segment_on_wall_six();
// The cut `make_whole_across`'s merge takes from a split by 13 on wall 2: the second gap faces.
[[nodiscard]] skeleton_solver::detail::third_front_cut make_cut_across();
// The cut `make_whole_on_outer_ring`'s merge takes from a split by 9 on wall 6: its one gap faces.
[[nodiscard]] skeleton_solver::detail::third_front_cut make_cut_on_outer_ring();
// Bears at node 1 for the arrivals given.
[[nodiscard]] std::vector<skeleton_solver::detail::birth_token>
bear_arrivals(skeleton_solver::detail::solver_state& state, skeleton_solver::detail::layer_links& layer,
              skeleton_solver::detail::whole_merge const& whole, arrival_numbers const& arrivals);
}
