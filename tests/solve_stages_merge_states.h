#pragma once

#include "coincident_events.h"
#include "merge_types.h"
#include "solver_state.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/strong_value.h>

#include <vector>

// The hand-written rings, runs and merges of the merge rows of skeleton.solve_stages.
namespace skeleton_solver_tests::detail
{
// An edge list as the rows write it, by the role it plays: the edges of a ring, of a run, and so on.
using ring_numbers = skeleton_solver::strong_value<struct ring_numbers_tag, std::vector<int>>;
using member_numbers = skeleton_solver::strong_value<struct member_numbers_tag, std::vector<int>>;
using run_numbers = skeleton_solver::strong_value<struct run_numbers_tag, std::vector<int>>;
using arrival_numbers = skeleton_solver::strong_value<struct arrival_numbers_tag, std::vector<int>>;
using merge_edge_numbers = skeleton_solver::strong_value<struct merge_edge_numbers_tag, std::vector<int>>;

[[nodiscard]] skeleton_solver::detail::wavefront_ring make_ring(ring_numbers const& ring);
[[nodiscard]] std::vector<skeleton_solver::detail::wavefront_ring> make_rings(std::vector<ring_numbers> const& rings);
[[nodiscard]] std::vector<skeleton_solver::detail::merge_run> make_runs(std::vector<run_numbers> const& runs);
[[nodiscard]] skeleton_solver::detail::ring_arrivals make_ring_arrivals(ring_numbers const& ring,
                                                                        arrival_numbers const& arrivals);
// A merge at the origin, anchored there, of the edges as numbered.
[[nodiscard]] skeleton_solver::detail::coincident_merge make_origin_merge(std::vector<int> const& edges);
// An edge's clockwise and widdershins links as upstream numbers them.
[[nodiscard]] std::vector<int> number_links(skeleton_solver::detail::solver_state const& state,
                                            skeleton_solver::edge_id id);
// A retired bisector keeps no link.
void expect_retired(skeleton_solver::detail::solver_state const& state, std::vector<int> const& ids);
void expect_accepted(skeleton_solver::detail::solver_state const& state, std::vector<int> const& ids);
void expect_live(skeleton_solver::detail::solver_state const& state, std::vector<int> const& ids);
}
