#include "cross_ring_runs.h"
#include "solve_stages_checks.h"
#include "solve_stages_merge_states.h"
#include "solve_stages_rows.h"
#include "test_registry.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>

#include <gtest/gtest.h>

#include <array>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::detail::cross_ring_runs;
using skeleton_solver::detail::wavefront_ring;

using expected_cross_runs = std::array<run_numbers, 2>; // the run on the first touched ring, then the other

struct cross_ring_row
{
    std::string name;
    std::vector<ring_numbers> rings;
    merge_edge_numbers edges;
    std::optional<expected_cross_runs> expected;
};

void check_cross_ring_runs(cross_ring_row const& row);
[[nodiscard]] std::optional<expected_cross_runs> number_cross_runs(std::optional<cross_ring_runs> const& runs);

// Each ring is clockwise, and the merge's edges are given in no ring order, so a run is read from its ring alone.
void add_cross_ring_run_rows()
{
    std::vector<ring_numbers> const two_rings{ring_numbers{{4, 5, 6, 7}}, ring_numbers{{8, 9, 10, 11}}};
    std::vector<cross_ring_row> const rows{
        {.name = "one_run_each_of_two_rings",
         .rings = two_rings,
         .edges = merge_edge_numbers{{10, 9, 5, 4}},
         .expected = expected_cross_runs{run_numbers{{4, 5}}, run_numbers{{9, 10}}}},
        {.name = "run_wrapping_past_its_ring_end",
         .rings = two_rings,
         .edges = merge_edge_numbers{{11, 6, 8}},
         .expected = expected_cross_runs{run_numbers{{6}}, run_numbers{{11, 8}}}},
        {.name = "run_on_the_first_touched_ring_first",
         .rings = {ring_numbers{{12, 13, 14, 15}}, ring_numbers{{8, 9, 10, 11}}, ring_numbers{{4, 5, 6, 7}}},
         .edges = merge_edge_numbers{{5, 4, 9}},
         .expected = expected_cross_runs{run_numbers{{9}}, run_numbers{{4, 5}}}},
        {.name = "repeated_edge_is_one_member",
         .rings = two_rings,
         .edges = merge_edge_numbers{{5, 9, 5}},
         .expected = expected_cross_runs{run_numbers{{5}}, run_numbers{{9}}}},
        {.name = "two_runs_on_one_ring_with_a_third",
         .rings = two_rings,
         .edges = merge_edge_numbers{{4, 6, 9}},
         .expected = std::nullopt},
        {.name = "three_rings",
         .rings = {ring_numbers{{4, 5, 6, 7}}, ring_numbers{{8, 9, 10, 11}}, ring_numbers{{12, 13, 14, 15}}},
         .edges = merge_edge_numbers{{5, 9, 13}},
         .expected = std::nullopt},
        {.name = "whole_first_ring_run",
         .rings = {ring_numbers{{4, 5, 6}}, ring_numbers{{8, 9, 10, 11}}},
         .edges = merge_edge_numbers{{4, 5, 6, 9}},
         .expected = std::nullopt},
        {.name = "whole_second_ring_run",
         .rings = {ring_numbers{{4, 5, 6, 7}}, ring_numbers{{8, 9, 10}}},
         .edges = merge_edge_numbers{{5, 8, 9, 10}},
         .expected = std::nullopt},
        {.name = "merge_on_one_ring",
         .rings = two_rings,
         .edges = merge_edge_numbers{{4, 5}},
         .expected = std::nullopt},
        {.name = "merge_on_no_ring",
         .rings = two_rings,
         .edges = merge_edge_numbers{{20, 21}},
         .expected = std::nullopt},
        {.name = "merge_with_no_edges", .rings = two_rings, .edges = merge_edge_numbers{}, .expected = std::nullopt},
        {.name = "arrival_on_no_ring",
         .rings = two_rings,
         .edges = merge_edge_numbers{{5, 9, 20}},
         .expected = std::nullopt}};
    for (cross_ring_row const& row : rows)
    {
        add_test("skeleton.solve_stages.cross_rings.runs." + row.name, [row] { check_cross_ring_runs(row); });
    }
}

void check_cross_ring_runs(cross_ring_row const& row)
{
    std::vector<wavefront_ring> const rings = make_rings(row.rings);
    std::vector<edge_id> const edges = make_edge_ids(row.edges.value);
    std::optional<cross_ring_runs> const runs = skeleton_solver::detail::find_cross_ring_runs(
        std::span<wavefront_ring const>{rings}, std::span<edge_id const>{edges});
    EXPECT_EQ(number_cross_runs(runs), row.expected);
}

std::optional<expected_cross_runs> number_cross_runs(std::optional<cross_ring_runs> const& runs)
{
    if (!runs.has_value())
    {
        return std::nullopt;
    }
    return expected_cross_runs{run_numbers{list_ids(runs->front().value)}, run_numbers{list_ids(runs->back().value)}};
}
}
