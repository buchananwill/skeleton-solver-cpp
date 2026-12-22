#include "layer_links.h"
#include "solve_stages_checks.h"
#include "solve_stages_link_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "test_registry.h"
#include "vertex_event.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <span>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::detail::merge_gap;
using skeleton_solver::detail::merge_run;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::wavefront_ring;

using run_numbers = std::vector<int>;

struct run_row
{
    std::string name;
    run_numbers ring;
    run_numbers members;
    std::vector<run_numbers> expected;
};

struct expected_gap
{
    int last_arrival;
    int first_departure;
    int clockwise_wall;
    int widdershins_wall;
};

struct gap_row
{
    std::string name;
    std::vector<run_numbers> runs;
    std::vector<expected_gap> expected;
};

void add_contiguous_run_rows();
void add_merge_gap_rows();
void check_contiguous_runs(run_row const& row);
void check_merge_gaps(gap_row const& row);
[[nodiscard]] std::vector<merge_run> make_runs(std::vector<run_numbers> const& numbers);

void add_merge_run_rows()
{
    add_contiguous_run_rows();
    add_merge_gap_rows();
}

// The members are given in no ring order, so a run is read from the ring and never from the members' own order.
void add_contiguous_run_rows()
{
    std::vector<run_row> const rows{
        {.name = "one_run", .ring = {4, 5, 6, 7}, .members = {5, 4}, .expected = {{4, 5}}},
        {.name = "run_wraps_past_the_ring_end", .ring = {4, 5, 6, 7}, .members = {4, 7}, .expected = {{7, 4}}},
        {.name = "run_wraps_past_the_ring_end_in_a_rotated_ring",
         .ring = {6, 7, 4, 5},
         .members = {6, 5},
         .expected = {{5, 6}}},
        {.name = "two_runs_in_ring_order", .ring = {4, 5, 6, 7}, .members = {6, 4}, .expected = {{4}, {6}}},
        {.name = "two_runs_the_second_wrapping",
         .ring = {4, 5, 6, 7, 8},
         .members = {8, 4, 6},
         .expected = {{6}, {8, 4}}},
        {.name = "whole_ring_is_one_run_from_its_first_edge",
         .ring = {6, 7, 4, 5},
         .members = {5, 4, 7, 6},
         .expected = {{6, 7, 4, 5}}},
        {.name = "no_member_is_no_run", .ring = {4, 5, 6, 7}, .members = {}, .expected = {}},
        {.name = "an_edge_outside_the_ring_is_no_member", .ring = {4, 5, 6, 7}, .members = {5, 9}, .expected = {{5}}}};
    for (run_row const& row : rows)
    {
        add_test("skeleton.solve_stages.merges.runs." + row.name, [row] { check_contiguous_runs(row); });
    }
}

// The square's bisectors 4 to 7 have the clockwise parents 0 to 3 and the widdershins parents 3, 0, 1, 2.
void add_merge_gap_rows()
{
    std::vector<gap_row> const rows{
        {.name = "worked_square_run",
         .runs = {{4, 5}},
         .expected = {{.last_arrival = 5, .first_departure = 4, .clockwise_wall = 1, .widdershins_wall = 3}}},
        {.name = "two_runs_each_gap_to_the_next",
         .runs = {{4}, {6}},
         .expected = {{.last_arrival = 4, .first_departure = 6, .clockwise_wall = 0, .widdershins_wall = 1},
                      {.last_arrival = 6, .first_departure = 4, .clockwise_wall = 2, .widdershins_wall = 3}}},
        {.name = "gap_runs_from_the_last_of_a_run_to_the_first_of_the_next",
         .runs = {{4, 5}, {7}},
         .expected = {{.last_arrival = 5, .first_departure = 7, .clockwise_wall = 1, .widdershins_wall = 2},
                      {.last_arrival = 7, .first_departure = 4, .clockwise_wall = 3, .widdershins_wall = 3}}},
        {.name = "no_run_is_no_gap", .runs = {}, .expected = {}}};
    for (gap_row const& row : rows)
    {
        add_test("skeleton.solve_stages.merges.gaps." + row.name, [row] { check_merge_gaps(row); });
    }
}

void check_contiguous_runs(run_row const& row)
{
    std::vector<edge_id> const members = make_edge_ids(row.members);
    std::vector<merge_run> const runs = skeleton_solver::detail::find_contiguous_runs(
        wavefront_ring{make_edge_ids(row.ring)}, std::span<edge_id const>{members});
    ASSERT_EQ(runs.size(), row.expected.size());
    for (std::size_t index = 0; index < runs.size(); ++index)
    {
        EXPECT_EQ(list_ids(runs[index].value), row.expected[index]) << "run " << index;
    }
}

void check_merge_gaps(gap_row const& row)
{
    solver_state const state = make_linked_square_state();
    std::vector<merge_run> const runs = make_runs(row.runs);
    std::vector<merge_gap> const gaps = skeleton_solver::detail::make_merge_gaps(state.graph, runs);
    ASSERT_EQ(gaps.size(), row.expected.size());
    for (std::size_t index = 0; index < gaps.size(); ++index)
    {
        std::string const name = "gap " + std::to_string(index);
        EXPECT_EQ(gaps[index].last_arrival.value.value, row.expected[index].last_arrival) << name << " last arrival";
        EXPECT_EQ(gaps[index].first_departure.value.value, row.expected[index].first_departure)
            << name << " first departure";
        EXPECT_EQ(gaps[index].clockwise_wall.value.value, row.expected[index].clockwise_wall)
            << name << " clockwise wall";
        EXPECT_EQ(gaps[index].widdershins_wall.value.value, row.expected[index].widdershins_wall)
            << name << " widdershins wall";
    }
}

std::vector<merge_run> make_runs(std::vector<run_numbers> const& numbers)
{
    std::vector<merge_run> runs;
    for (run_numbers const& run : numbers)
    {
        runs.push_back(merge_run{make_edge_ids(run)});
    }
    return runs;
}
}
