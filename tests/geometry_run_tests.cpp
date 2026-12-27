#include "exterior_graph.h"
#include "geometry_rows.h"
#include "geometry_scenes.h"
#include "same_bits.h"
#include "solve_stages_checks.h"
#include "test_registry.h"
#include "tolerance_constants.h"
#include "wall_runs.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/strip_options.h>
#include <skeleton_solver/strong_value.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// The runs, bends and angles below are worked by hand from decisions 32 to 34; every corner of the merge scenes is
// right or straight, so their bends tie exactly.
namespace skeleton_solver_tests::detail
{
using skeleton_solver::exterior_id;
using skeleton_solver::graph;
using skeleton_solver::loop;
using skeleton_solver::min_edge_length;
using skeleton_solver::same_run_predicate;
using skeleton_solver::detail::compute_interior_angle;
using skeleton_solver::detail::compute_wall_length;
using skeleton_solver::detail::group_runs;
using skeleton_solver::detail::incoming_wall;
using skeleton_solver::detail::interior_angle;
using skeleton_solver::detail::make_exterior_graph;
using skeleton_solver::detail::merge_short_runs;
using skeleton_solver::detail::outgoing_wall;
using skeleton_solver::detail::wall_length;
using skeleton_solver::detail::wall_run;
using predicate_call = std::pair<int, int>;
using listed_runs = std::vector<std::vector<int>>;
using expected_runs = skeleton_solver::strong_value<struct expected_runs_tag, listed_runs>;
using expected_call_order = skeleton_solver::strong_value<struct expected_call_order_tag, std::vector<predicate_call>>;

inline constexpr std::string_view runs_prefix = "skeleton.geometry.stages.runs.";
inline constexpr double run_half_pi = skeleton_solver::detail::pi / 2;
inline constexpr double run_three_half_pi = skeleton_solver::detail::pi * 3 / 2;
inline constexpr double run_two_pi = skeleton_solver::detail::pi * 2;

struct group_row
{
    std::string_view name;
    graph scene;
    std::vector<predicate_call> merging; // the pairs the predicate answers true
    expected_runs expected;
    expected_call_order expected_calls;
};

struct merge_row
{
    std::string_view name;
    graph scene;
    listed_runs runs;
    double floor;
    expected_runs expected;
};

struct angle_row
{
    std::string_view name;
    graph scene;
    incoming_wall incoming;
    outgoing_wall outgoing;
    interior_angle expected;
};

struct length_row
{
    std::string_view name;
    graph scene;
    exterior_id wall;
    wall_length expected;
};

[[nodiscard]] same_run_predicate make_recording_predicate(std::shared_ptr<std::vector<predicate_call>> calls,
                                                          std::vector<predicate_call> merging);
[[nodiscard]] listed_runs list_wall_runs(std::vector<wall_run> const& runs);
[[nodiscard]] std::vector<wall_run> make_wall_runs(listed_runs const& listed);
[[nodiscard]] std::vector<predicate_call> list_square_calls();
[[nodiscard]] std::vector<predicate_call> list_holed_calls();
[[nodiscard]] listed_runs list_single_runs(int count);
[[nodiscard]] std::vector<group_row> make_group_rows();
[[nodiscard]] std::vector<merge_row> make_merge_rows();
[[nodiscard]] std::vector<angle_row> make_angle_rows();
[[nodiscard]] std::vector<length_row> make_length_rows();
void add_group_row(group_row const& row);
void add_merge_row(merge_row const& row);
void add_angle_row(angle_row const& row);
void add_length_row(length_row const& row);
void check_empty_predicate_makes_no_call();

void add_run_rows()
{
    for (auto const& row : make_group_rows())
    {
        add_group_row(row);
    }
    add_test(std::string{runs_prefix} + "group.empty_predicate_makes_no_call", check_empty_predicate_makes_no_call);
    for (auto const& row : make_merge_rows())
    {
        add_merge_row(row);
    }
    for (auto const& row : make_angle_rows())
    {
        add_angle_row(row);
    }
    for (auto const& row : make_length_rows())
    {
        add_length_row(row);
    }
}

same_run_predicate make_recording_predicate(std::shared_ptr<std::vector<predicate_call>> calls,
                                            std::vector<predicate_call> merging)
{
    return [recorded = std::move(calls), answered_true = std::move(merging)](exterior_id wall, exterior_id next) {
        recorded->emplace_back(wall.value, next.value);
        return std::ranges::find(answered_true, predicate_call{wall.value, next.value}) != answered_true.end();
    };
}

listed_runs list_wall_runs(std::vector<wall_run> const& runs)
{
    listed_runs listed;
    for (auto const& run : runs)
    {
        std::vector<int>& walls = listed.emplace_back();
        for (exterior_id const wall : run)
        {
            walls.push_back(wall.value);
        }
    }
    return listed;
}

std::vector<wall_run> make_wall_runs(listed_runs const& listed)
{
    std::vector<wall_run> runs;
    for (auto const& walls : listed)
    {
        wall_run& run = runs.emplace_back();
        for (int const wall : walls)
        {
            run.emplace_back(wall);
        }
    }
    return runs;
}

std::vector<predicate_call> list_square_calls()
{
    return {{0, 1}, {1, 2}, {2, 3}, {3, 0}};
}

std::vector<predicate_call> list_holed_calls()
{
    return {{0, 1}, {1, 2}, {2, 3}, {3, 0}, {4, 5}, {5, 6}, {6, 7}, {7, 4}};
}

listed_runs list_single_runs(int count)
{
    listed_runs listed;
    for (int wall = 0; wall < count; ++wall)
    {
        listed.push_back({wall});
    }
    return listed;
}

std::vector<group_row> make_group_rows()
{
    return {
        {.name = "loop_of_no_edge_has_no_run",
         .scene = make_square_with_loop_table(
             {loop{.start = exterior_id{0}, .count = 4}, loop{.start = exterior_id{4}, .count = 0}}),
         .merging = {},
         .expected = expected_runs{list_single_runs(4)},
         .expected_calls = expected_call_order{list_square_calls()}},
        {.name = "loop_of_one_edge_is_one_run_with_no_call",
         .scene = make_square_with_loop_table(
             {loop{.start = exterior_id{0}, .count = 3}, loop{.start = exterior_id{3}, .count = 1}}),
         .merging = {{2, 0}},
         .expected = expected_runs{listed_runs{{1}, {2, 0}, {3}}},
         .expected_calls = expected_call_order{std::vector<predicate_call>{{0, 1}, {1, 2}, {2, 0}}}},
        {.name = "called_in_id_order_with_clockwise_neighbour",
         .scene = make_exterior_holed_graph(),
         .merging = {},
         .expected = expected_runs{list_single_runs(8)},
         .expected_calls = expected_call_order{list_holed_calls()}},
        {.name = "all_true_is_one_run",
         .scene = make_exterior_square_graph(),
         .merging = list_square_calls(),
         .expected = expected_runs{listed_runs{{0, 1, 2, 3}}},
         .expected_calls = expected_call_order{list_square_calls()}},
        {.name = "runs_start_after_unmerged_predecessor",
         .scene = make_exterior_square_graph(),
         .merging = {{3, 0}, {0, 1}},
         .expected = expected_runs{listed_runs{{2}, {3, 0, 1}}},
         .expected_calls = expected_call_order{list_square_calls()}},
        {.name = "two_loops_never_group_across",
         .scene = make_exterior_holed_graph(),
         .merging = list_holed_calls(),
         .expected = expected_runs{listed_runs{{0, 1, 2, 3}, {4, 5, 6, 7}}},
         .expected_calls = expected_call_order{list_holed_calls()}},
    };
}

void add_group_row(group_row const& row)
{
    add_test(std::string{runs_prefix} + "group." + std::string{row.name}, [row] {
        auto const calls = std::make_shared<std::vector<predicate_call>>();
        std::vector<wall_run> const runs = group_runs(row.scene, make_recording_predicate(calls, row.merging));
        EXPECT_EQ(list_wall_runs(runs), row.expected.value);
        EXPECT_EQ(*calls, row.expected_calls.value);
    });
}

// A call of the empty predicate throws std::bad_function_call, or aborts where exceptions are off, and fails the row.
void check_empty_predicate_makes_no_call()
{
    std::vector<wall_run> const runs = group_runs(make_exterior_square_graph(), same_run_predicate{});
    EXPECT_EQ(list_wall_runs(runs), list_single_runs(4));
}

std::vector<merge_row> make_merge_rows()
{
    return {
        {.name = "keeps_two_runs_per_loop",
         .scene = make_exterior_square_graph(),
         .runs = list_single_runs(4),
         .floor = 10,
         .expected = expected_runs{listed_runs{{2}, {3, 0, 1}}}},
        {.name = "two_runs_unmerged",
         .scene = make_exterior_square_graph(),
         .runs = {{0, 1}, {2, 3}},
         .floor = 100,
         .expected = expected_runs{listed_runs{{0, 1}, {2, 3}}}},
        {.name = "flatter_junction_wins_and_length_grows",
         .scene = make_one_loop_graph(
             {{.x = 0, .y = 0}, {.x = 0, .y = 4}, {.x = 2, .y = 4}, {.x = 4, .y = 4}, {.x = 4, .y = 0}}),
         .runs = list_single_runs(5),
         .floor = 3,
         .expected = expected_runs{listed_runs{{0}, {1, 2}, {3}, {4}}}},
        {.name = "tied_bends_take_the_first_junction",
         .scene = make_one_loop_graph({{.x = 0, .y = 0}, {.x = 0, .y = 2}, {.x = 4, .y = 2}, {.x = 4, .y = 0}}),
         .runs = list_single_runs(4),
         .floor = 3,
         .expected = expected_runs{listed_runs{{1, 2}, {3, 0}}}},
        {.name = "two_loops_never_merge_across",
         .scene = make_exterior_holed_graph(),
         .runs = list_single_runs(8),
         .floor = 100,
         .expected = expected_runs{listed_runs{{2}, {3, 0, 1}, {6}, {7, 4, 5}}}},
        {.name = "hole_runs_given_first_return_in_loop_order",
         .scene = make_exterior_holed_graph(),
         .runs = {{4}, {5}, {6}, {7}, {0}, {1}, {2}, {3}},
         .floor = 100,
         .expected = expected_runs{listed_runs{{2}, {3, 0, 1}, {6}, {7, 4, 5}}}},
        {.name = "unmerged_for_floor_nan",
         .scene = make_exterior_square_graph(),
         .runs = list_single_runs(4),
         .floor = not_a_number,
         .expected = expected_runs{list_single_runs(4)}},
    };
}

void add_merge_row(merge_row const& row)
{
    add_test(std::string{runs_prefix} + "merge." + std::string{row.name}, [row] {
        std::vector<wall_run> const runs =
            merge_short_runs(row.scene, make_wall_runs(row.runs), min_edge_length{row.floor});
        EXPECT_EQ(list_wall_runs(runs), row.expected.value);
    });
}

std::vector<angle_row> make_angle_rows()
{
    return {
        {.name = "square_corner_half_pi",
         .scene = make_one_loop_graph({{.x = 0, .y = 0}, {.x = 0, .y = 1}, {.x = 1, .y = 1}, {.x = 1, .y = 0}}),
         .incoming = incoming_wall{exterior_id{0}},
         .outgoing = outgoing_wall{exterior_id{1}},
         .expected = interior_angle{run_half_pi}},
        {.name = "reflex_corner_above_pi",
         .scene = make_exterior_graph(make_l_boundary()),
         .incoming = incoming_wall{exterior_id{2}},
         .outgoing = outgoing_wall{exterior_id{3}},
         .expected = interior_angle{run_three_half_pi}},
        {.name = "spike_raised_to_two_pi",
         .scene = make_one_loop_graph({{.x = 0, .y = 0}, {.x = 0, .y = 1}, {.x = 0, .y = 0}}),
         .incoming = incoming_wall{exterior_id{0}},
         .outgoing = outgoing_wall{exterior_id{1}},
         .expected = interior_angle{run_two_pi}},
        {.name = "opposite_zeros_raised_twice_to_two_pi_signed_zero",
         .scene = make_one_loop_graph({{.x = 0, .y = 0}, {.x = 1, .y = 0}, {.x = 0, .y = -0.0}}),
         .incoming = incoming_wall{exterior_id{0}},
         .outgoing = outgoing_wall{exterior_id{1}},
         .expected = interior_angle{run_two_pi}},
        {.name = "vertex_nan",
         .scene =
             make_one_loop_graph({{.x = 0, .y = 0}, {.x = 0, .y = not_a_number}, {.x = 2, .y = 2}, {.x = 2, .y = 0}}),
         .incoming = incoming_wall{exterior_id{0}},
         .outgoing = outgoing_wall{exterior_id{1}},
         .expected = interior_angle{not_a_number}},
    };
}

void add_angle_row(angle_row const& row)
{
    add_test(std::string{runs_prefix} + "interior_angle." + std::string{row.name}, [row] {
        interior_angle const angle = compute_interior_angle(row.scene, row.incoming, row.outgoing);
        EXPECT_TRUE(have_same_number("the angle", "the expectation", angle.value, row.expected.value));
    });
}

std::vector<length_row> make_length_rows()
{
    return {
        {.name = "slanted_wall_by_slow_hypotenuse",
         .scene = make_exterior_graph(make_weighted_boundary()),
         .wall = exterior_id{3},
         .expected = wall_length{5.0}},
        {.name = "slow_hypotenuse_an_ulp_above_plain_root",
         .scene = make_one_loop_graph(
             {{.x = 0, .y = 0}, {.x = 0x1.2b2e5bf4efd00p-6, .y = 0x1.9dca35f32e428p-3}, {.x = 1, .y = 0}}),
         .wall = exterior_id{0},
         .expected = wall_length{0x1.9f79f66f92841p-3}},
        {.name = "hole_wall_ends_at_its_loop_first_node",
         .scene = make_exterior_holed_graph(),
         .wall = exterior_id{7},
         .expected = wall_length{2.0}},
    };
}

void add_length_row(length_row const& row)
{
    add_test(std::string{runs_prefix} + "wall_length." + std::string{row.name}, [row] {
        wall_length const measured = compute_wall_length(row.scene, row.wall);
        EXPECT_TRUE(have_same_number("the length", "the expectation", measured.value, row.expected.value));
    });
}
}
