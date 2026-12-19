#include "coincident_events.h"
#include "collision_event.h"
#include "solve_stages_checks.h"
#include "solve_stages_event_states.h"
#include "solve_stages_rows.h"
#include "step_failure.h"
#include "test_registry.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <limits>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::perceptual_floor_length;
using skeleton_solver::vector2;
using skeleton_solver::detail::coincident_merge;
using skeleton_solver::detail::collision_event;
using skeleton_solver::detail::collision_type;
using skeleton_solver::detail::step_failure_kind;
using skeleton_solver::detail::step_result;

constexpr double not_a_number = std::numeric_limits<double>::quiet_NaN();

struct expected_merge
{
    vector2 position;
    std::vector<int> edges;
    vector2 anchor;
};

// The floor is 1, and the positions are binary fractions so that every distance is exact.
struct cluster_row
{
    std::string name;
    std::vector<hand_event> given;
    std::vector<expected_merge> expected;
};

struct failure_row
{
    std::string name;
    double floor;
    std::vector<hand_event> given;
};

struct sited_row
{
    std::string name;
    std::vector<hand_event> given;
    std::vector<vector2> expected;
};

struct share_row
{
    std::string name;
    std::vector<std::vector<int>> merges;
    bool is_expected_shared;
};

void add_cluster_rows();
void add_anchor_rows();
void add_unanchored_rows();
void add_sited_rows();
void add_share_rows();
void check_cluster(cluster_row const& row);
void check_unanchored(failure_row const& row);
void check_sited(sited_row const& row);
void check_share(share_row const& row);

void add_coincidence_rows()
{
    add_cluster_rows();
    add_anchor_rows();
    add_unanchored_rows();
    add_sited_rows();
    add_share_rows();
}

// Events 50 and 51: the visit order, who joins whom, the member each cluster sits at, its edges and the merges' order.
void add_cluster_rows()
{
    std::vector<cluster_row> const rows{
        {.name = "empty", .given = {}, .expected = {}},
        {.name = "anchor_is_earliest_arrival_not_list_first",
         .given = {{.distance = 2, .position = point(0.5, 0), .instigator = 6, .target = 7},
                   {.distance = 1, .position = point(0, 0), .instigator = 4, .target = 5}},
         .expected = {{.position = point(0, 0), .edges = {4, 5, 6, 7}, .anchor = point(0, 0)}}},
        {.name = "visit_ties_break_by_edge_ids",
         .given = {{.distance = 1, .position = point(1.5, 0), .instigator = 8, .target = 9},
                   {.distance = 1, .position = point(0, 0), .instigator = 6, .target = 7},
                   {.distance = 1, .position = point(0.75, 0), .instigator = 4, .target = 5}},
         .expected = {{.position = point(0.75, 0), .edges = {4, 5, 6, 7, 8, 9}, .anchor = point(0.75, 0)}}},
        {.name = "visit_ties_break_by_position_x",
         .given = {{.distance = 1, .position = point(1.5, 0), .instigator = 4, .target = 5},
                   {.distance = 1, .position = point(0, 0), .instigator = 4, .target = 5},
                   {.distance = 1, .position = point(0.75, 0), .instigator = 4, .target = 5}},
         .expected = {{.position = point(0, 0), .edges = {4, 5}, .anchor = point(0, 0)},
                      {.position = point(1.5, 0), .edges = {4, 5}, .anchor = point(1.5, 0)}}},
        {.name = "visit_ties_break_by_position_y",
         .given = {{.distance = 1, .position = point(0, 1.5), .instigator = 4, .target = 5},
                   {.distance = 1, .position = point(0, 0), .instigator = 4, .target = 5},
                   {.distance = 1, .position = point(0, 0.75), .instigator = 4, .target = 5}},
         .expected = {{.position = point(0, 0), .edges = {4, 5}, .anchor = point(0, 0)},
                      {.position = point(0, 1.5), .edges = {4, 5}, .anchor = point(0, 1.5)}}},
        {.name = "merges_ordered_by_least_edge",
         .given = {{.distance = 1, .position = point(0, 0), .instigator = 8, .target = 9},
                   {.distance = 2, .position = point(5, 0), .instigator = 4, .target = 5}},
         .expected = {{.position = point(5, 0), .edges = {4, 5}, .anchor = point(5, 0)},
                      {.position = point(0, 0), .edges = {8, 9}, .anchor = point(0, 0)}}},
        {.name = "position_nearest_centroid",
         .given = {{.distance = 1, .position = point(0, 0), .instigator = 4, .target = 5},
                   {.distance = 2, .position = point(0.5, 0), .instigator = 6, .target = 7},
                   {.distance = 3, .position = point(0.75, 0), .instigator = 8, .target = 9}},
         .expected = {{.position = point(0.5, 0), .edges = {4, 5, 6, 7, 8, 9}, .anchor = point(0, 0)}}},
        {.name = "centroid_tie_goes_to_lesser_x",
         .given = {{.distance = 1, .position = point(0.25, 0), .instigator = 4, .target = 5},
                   {.distance = 2, .position = point(-0.25, 0), .instigator = 6, .target = 7}},
         .expected = {{.position = point(-0.25, 0), .edges = {4, 5, 6, 7}, .anchor = point(0.25, 0)}}},
        {.name = "centroid_tie_goes_to_lesser_y",
         .given = {{.distance = 1, .position = point(0, 0.25), .instigator = 4, .target = 5},
                   {.distance = 2, .position = point(0, -0.25), .instigator = 6, .target = 7}},
         .expected = {{.position = point(0, -0.25), .edges = {4, 5, 6, 7}, .anchor = point(0, 0.25)}}},
        {.name = "edges_are_distinct_and_ascending",
         .given = {{.distance = 1, .position = point(0, 0), .instigator = 9, .target = 4},
                   {.distance = 1, .position = point(0.25, 0), .instigator = 7, .target = 4},
                   {.distance = 1, .position = point(0, 0.25), .instigator = 4, .target = 8}},
         .expected = {{.position = point(0, 0), .edges = {4, 7, 8, 9}, .anchor = point(0, 0.25)}}}};
    for (cluster_row const& row : rows)
    {
        add_test("skeleton.solve_stages.coincidence.cluster." + row.name, [row] { check_cluster(row); });
    }
}

// Event 50: an event joins the nearest anchor strictly within the floor, the earlier anchor on a tie, or founds one.
void add_anchor_rows()
{
    std::vector<cluster_row> const rows{
        {.name = "joins_nearest_anchor",
         .given = {{.distance = 1, .position = point(0, 0), .instigator = 4, .target = 5},
                   {.distance = 1, .position = point(1.5, 0), .instigator = 6, .target = 7},
                   {.distance = 2, .position = point(0.875, 0), .instigator = 8, .target = 9}},
         .expected = {{.position = point(0, 0), .edges = {4, 5}, .anchor = point(0, 0)},
                      {.position = point(0.875, 0), .edges = {6, 7, 8, 9}, .anchor = point(1.5, 0)}}},
        {.name = "equidistant_event_joins_earlier_anchor",
         .given = {{.distance = 3, .position = point(0.875, 0), .instigator = 8, .target = 9},
                   {.distance = 2, .position = point(1.75, 0), .instigator = 6, .target = 7},
                   {.distance = 1, .position = point(0, 0), .instigator = 4, .target = 5}},
         .expected = {{.position = point(0, 0), .edges = {4, 5, 8, 9}, .anchor = point(0, 0)},
                      {.position = point(1.75, 0), .edges = {6, 7}, .anchor = point(1.75, 0)}}},
        {.name = "inside_floor_joins",
         .given = {{.distance = 2, .position = point(0.9375, 0), .instigator = 6, .target = 7},
                   {.distance = 1, .position = point(0, 0), .instigator = 4, .target = 5}},
         .expected = {{.position = point(0, 0), .edges = {4, 5, 6, 7}, .anchor = point(0, 0)}}},
        {.name = "exactly_floor_away_founds_anchor",
         .given = {{.distance = 2, .position = point(1, 0), .instigator = 6, .target = 7},
                   {.distance = 1, .position = point(0, 0), .instigator = 4, .target = 5}},
         .expected = {{.position = point(0, 0), .edges = {4, 5}, .anchor = point(0, 0)},
                      {.position = point(1, 0), .edges = {6, 7}, .anchor = point(1, 0)}}}};
    for (cluster_row const& row : rows)
    {
        add_test("skeleton.solve_stages.coincidence.anchor." + row.name, [row] { check_cluster(row); });
    }
}

// Event 52, whose raise side the pair, triangle and layer rows read: a merge that is not within the floor of its own
// anchor fails, and so does a NaN position. The second guard, two anchors within the floor, no input of
// cluster_merges reaches, since an event within the floor of an anchor joins it (CT.R15; no issue note is filed here).
void add_unanchored_rows()
{
    std::vector<failure_row> const rows{
        {.name = "zero_floor",
         .floor = 0,
         .given = {{.distance = 1, .position = point(0, 0), .instigator = 4, .target = 5}}},
        {.name = "nan_position_nan",
         .floor = 1,
         .given = {{.distance = 1, .position = point(not_a_number, 0), .instigator = 4, .target = 5}}},
        {.name = "nan_position_beside_valid_events_nan",
         .floor = 1,
         .given = {{.distance = 1, .position = point(0, 0), .instigator = 4, .target = 5},
                   {.distance = 2, .position = point(0, not_a_number), .instigator = 6, .target = 7},
                   {.distance = 3, .position = point(0.5, 0), .instigator = 8, .target = 9}}}};
    for (failure_row const& row : rows)
    {
        add_test("skeleton.solve_stages.coincidence.unanchored." + row.name, [row] { check_unanchored(row); });
    }
}

// Event 53: every event handed is sited, whatever its kind; a cluster whose members all lie in the arithmetic box of
// its representative is left as it is.
void add_sited_rows()
{
    std::vector<sited_row> const rows{
        {.name = "empty", .given = {}, .expected = {}},
        {.name = "single_event_is_untouched",
         .given = {{.distance = 1, .position = point(0.3, 0.4), .instigator = 4, .target = 5}},
         .expected = {point(0.3, 0.4)}},
        {.name = "cluster_moves_to_medoid_by_event_index",
         .given = {{.distance = 1, .position = point(5, 5), .instigator = 8, .target = 9},
                   {.distance = 1, .position = point(0, 0), .instigator = 4, .target = 5},
                   {.distance = 2, .position = point(0.5, 0), .instigator = 6, .target = 7},
                   {.distance = 3, .position = point(0.75, 0), .instigator = 10, .target = 11}},
         .expected = {point(5, 5), point(0.5, 0), point(0.5, 0), point(0.5, 0)}},
        {.name = "two_clusters_each_to_own_medoid",
         .given = {{.distance = 1, .position = point(10, 0), .instigator = 12, .target = 13},
                   {.distance = 1, .position = point(0, 0), .instigator = 4, .target = 5},
                   {.distance = 2, .position = point(10.5, 0), .instigator = 14, .target = 15},
                   {.distance = 2, .position = point(0.5, 0), .instigator = 6, .target = 7},
                   {.distance = 3, .position = point(10.75, 0), .instigator = 16, .target = 17},
                   {.distance = 3, .position = point(0.75, 0), .instigator = 8, .target = 9}},
         .expected = {point(10.5, 0), point(0.5, 0), point(10.5, 0), point(0.5, 0), point(10.5, 0), point(0.5, 0)}},
        {.name = "members_inside_arithmetic_box_stay",
         .given = {{.distance = 1, .position = point(0, 0), .instigator = 4, .target = 5},
                   {.distance = 2, .position = point(5e-9, 0), .instigator = 6, .target = 7}},
         .expected = {point(0, 0), point(5e-9, 0)}},
        {.name = "one_member_outside_box_moves_all",
         .given = {{.distance = 1, .position = point(0, 0), .instigator = 4, .target = 5},
                   {.distance = 2, .position = point(5e-9, 0), .instigator = 6, .target = 7},
                   {.distance = 3, .position = point(3e-8, 0), .instigator = 8, .target = 9}},
         .expected = {point(5e-9, 0), point(5e-9, 0), point(5e-9, 0)}},
        {.name = "box_edge_is_outside",
         .given = {{.distance = 1, .position = point(0, 0), .instigator = 4, .target = 5},
                   {.distance = 2, .position = point(1e-8, 0), .instigator = 6, .target = 7}},
         .expected = {point(0, 0), point(0, 0)}},
        {.name = "every_event_kind_is_sited",
         .given = {{.distance = 1, .position = point(0, 0), .instigator = 4, .target = 5},
                   {.distance = 2,
                    .position = point(0.5, 0),
                    .instigator = 6,
                    .target = 0,
                    .type = collision_type::interior_against_exterior},
                   {.distance = 3,
                    .position = point(0.75, 0),
                    .instigator = 7,
                    .target = 0,
                    .type = collision_type::out_of_bounds}},
         .expected = {point(0.5, 0), point(0.5, 0), point(0.5, 0)}},
        {.name = "nan_position_stays_nan",
         .given = {{.distance = 1, .position = point(not_a_number, 0), .instigator = 4, .target = 5}},
         .expected = {point(not_a_number, 0)}}};
    for (sited_row const& row : rows)
    {
        add_test("skeleton.solve_stages.coincidence.sited." + row.name, [row] { check_sited(row); });
    }
}

void add_share_rows()
{
    std::vector<share_row> const rows{
        {.name = "empty_is_not_shared", .merges = {}, .is_expected_shared = false},
        {.name = "disjoint_is_not_shared", .merges = {{4, 5}, {6, 7}, {8, 9}}, .is_expected_shared = false},
        {.name = "shared_with_a_later_merge", .merges = {{4, 5}, {6, 7}, {5, 8}}, .is_expected_shared = true},
        {.name = "repeat_within_one_merge_is_shared", .merges = {{4, 5, 4}}, .is_expected_shared = true}};
    for (share_row const& row : rows)
    {
        add_test("skeleton.solve_stages.coincidence.share." + row.name, [row] { check_share(row); });
    }
}

void check_cluster(cluster_row const& row)
{
    std::vector<collision_event> const events = make_hand_events(row.given);
    step_result<std::vector<coincident_merge>> const result =
        skeleton_solver::detail::cluster_merges(events, perceptual_floor_length{1.0});
    ASSERT_TRUE(std::holds_alternative<std::vector<coincident_merge>>(result))
        << "a failure where merges were expected";
    std::vector<coincident_merge> const& merges = std::get<std::vector<coincident_merge>>(result);
    ASSERT_EQ(merges.size(), row.expected.size());
    for (std::size_t index = 0; index < merges.size(); ++index)
    {
        std::string const name = "merge " + std::to_string(index);
        expect_same_vector(merges[index].position.value, row.expected[index].position, name + " position");
        expect_same_vector(merges[index].anchor.value, row.expected[index].anchor, name + " anchor");
        EXPECT_EQ(list_ids(merges[index].edges), row.expected[index].edges) << name << " edges";
    }
}

void check_unanchored(failure_row const& row)
{
    std::vector<collision_event> const events = make_hand_events(row.given);
    step_result<std::vector<coincident_merge>> const result =
        skeleton_solver::detail::cluster_merges(events, perceptual_floor_length{row.floor});
    ASSERT_TRUE(std::holds_alternative<step_failure_kind>(result)) << "merges where a failure was expected";
    EXPECT_EQ(std::get<step_failure_kind>(result), step_failure_kind::unanchored_merge);
}

void check_sited(sited_row const& row)
{
    std::vector<collision_event> const events = make_hand_events(row.given);
    std::vector<vector2> const sited =
        skeleton_solver::detail::find_sited_positions(events, perceptual_floor_length{1.0});
    ASSERT_EQ(sited.size(), row.expected.size());
    for (std::size_t index = 0; index < sited.size(); ++index)
    {
        expect_same_vector(sited[index], row.expected[index], "event " + std::to_string(index));
    }
}

void check_share(share_row const& row)
{
    std::vector<coincident_merge> merges;
    for (std::vector<int> const& numbers : row.merges)
    {
        std::vector<edge_id> edges;
        for (int const number : numbers)
        {
            edges.push_back(edge_id{number});
        }
        merges.push_back(coincident_merge{.position = skeleton_solver::detail::merge_position{point(0, 0)},
                                          .edges = edges,
                                          .anchor = skeleton_solver::detail::merge_anchor{point(0, 0)}});
    }
    EXPECT_EQ(skeleton_solver::detail::do_merges_share_an_edge(merges), row.is_expected_shared);
}
}
