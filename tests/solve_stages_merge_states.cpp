#include "solve_stages_merge_states.h"

#include "coincident_events.h"
#include "edge_queries.h"
#include "merge_types.h"
#include "solve_stages_checks.h"
#include "solve_stages_link_states.h"
#include "solver_state.h"
#include "wavefront_link_types.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::detail::coincident_merge;
using skeleton_solver::detail::merge_arrivals;
using skeleton_solver::detail::merge_run;
using skeleton_solver::detail::ring_arrivals;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::wavefront_ring;

wavefront_ring make_ring(ring_numbers const& ring)
{
    return wavefront_ring{make_edge_ids(ring.value)};
}

std::vector<wavefront_ring> make_rings(std::vector<ring_numbers> const& rings)
{
    std::vector<wavefront_ring> made;
    made.reserve(rings.size());
    std::ranges::transform(rings, std::back_inserter(made), make_ring);
    return made;
}

std::vector<merge_run> make_runs(std::vector<run_numbers> const& runs)
{
    std::vector<merge_run> made;
    made.reserve(runs.size());
    std::ranges::transform(runs, std::back_inserter(made),
                           [](run_numbers const& run) { return merge_run{make_edge_ids(run.value)}; });
    return made;
}

ring_arrivals make_ring_arrivals(ring_numbers const& ring, arrival_numbers const& arrivals)
{
    return ring_arrivals{.ring = make_ring(ring), .arrivals = merge_arrivals{make_edge_ids(arrivals.value)}};
}

coincident_merge make_origin_merge(std::vector<int> const& edges)
{
    return coincident_merge{.position = skeleton_solver::detail::merge_position{point(0, 0)},
                            .edges = make_edge_ids(edges),
                            .anchor = skeleton_solver::detail::merge_anchor{point(0, 0)}};
}

std::vector<int> number_links(solver_state const& state, edge_id id)
{
    skeleton_solver::detail::wavefront_links const& links = state.wavefront[skeleton_solver::detail::to_slot(id)];
    return {number_link(links.clockwise.value), number_link(links.widdershins.value)};
}

void expect_retired(solver_state const& state, std::vector<int> const& ids)
{
    for (int const id : ids)
    {
        expect_links(state, edge_id{id}, clockwise_number{-1}, widdershins_number{-1});
    }
}

void expect_accepted(solver_state const& state, std::vector<int> const& ids)
{
    for (int const id : ids)
    {
        EXPECT_TRUE(state.accepted[static_cast<std::size_t>(id)]) << "edge " << id << " accepted";
    }
}

void expect_live(solver_state const& state, std::vector<int> const& ids)
{
    for (int const id : ids)
    {
        std::vector<int> const links = number_links(state, edge_id{id});
        EXPECT_NE(links[0], -1) << "clockwise link of " << id;
        EXPECT_NE(links[1], -1) << "widdershins link of " << id;
    }
}
}
