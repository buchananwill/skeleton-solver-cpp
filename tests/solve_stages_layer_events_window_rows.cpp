#include "collision_event.h"
#include "layer_events.h"
#include "solve_stages_checks.h"
#include "solve_stages_hand_events.h"
#include "solve_stages_rows.h"
#include "test_registry.h"

#include <gtest/gtest.h>

#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::detail::collision_event;
using skeleton_solver::detail::select_layer_window;

struct window_row
{
    std::string name;
    std::vector<hand_event> given;
    std::vector<edge_pair> expected; // each event's instigator and target, in the layer's order
};

void check_window(window_row const& row);

// Events 44: the layer is a prefix of the events sorted by arrival, cut at the first later than the best by the held
// window 1e-8. Every row gives its events out of arrival order, or tied with the ids descending.
void add_layer_window_rows()
{
    std::vector<window_row> const rows{
        {.name = "no_events_make_no_layer", .given = {}, .expected = {}},
        {.name = "the_earliest_stands_alone",
         .given = {{.distance{3}, .instigator{10}, .target{11}},
                   {.distance{1}, .instigator{4}, .target{5}},
                   {.distance{2}, .instigator{6}, .target{7}}},
         .expected = {{4, 5}}},
        {.name = "an_event_within_the_window_joins_in_arrival_order",
         .given = {{.distance{1.000000005}, .instigator{6}, .target{7}},
                   {.distance{2}, .instigator{8}, .target{9}},
                   {.distance{1}, .instigator{4}, .target{5}}},
         .expected = {{4, 5}, {6, 7}}},
        {.name = "an_event_outside_the_window_is_left_out",
         .given = {{.distance{1.00000002}, .instigator{6}, .target{7}}, {.distance{1}, .instigator{4}, .target{5}}},
         .expected = {{4, 5}}},
        {.name = "exact_ties_keep_the_given_order",
         .given = {{.distance{2}, .instigator{10}, .target{11}}, {.distance{2}, .instigator{4}, .target{5}}},
         .expected = {{10, 11}, {4, 5}}},
        {.name = "the_time_decides_not_the_distance",
         .given = {{.distance{1.5}, .instigator{6}, .target{7}},
                   {.distance{1}, .instigator{8}, .target{9}},
                   {.distance{2}, .instigator{4}, .target{5}, .weight{2}}},
         .expected = {{8, 9}, {4, 5}}},
        // The wide-budget event 6, 7 is out of the window of the earliest, which cuts the layer; the event 8, 9 after
        // it is within the window, and a filter would keep it.
        {.name = "a_prefix_is_never_a_filter",
         .given = {{.distance{1.000000005}, .instigator{8}, .target{9}},
                   {.distance{1000.00000002}, .instigator{6}, .target{7}, .weight{1000}},
                   {.distance{1}, .instigator{4}, .target{5}}},
         .expected = {{4, 5}}},
        {.name = "a_not_a_number_first_closes_the_window",
         .given = {{.distance{not_a_number}, .instigator{6}, .target{7}}, {.distance{1}, .instigator{4}, .target{5}}},
         .expected = {}},
        {.name = "a_not_a_number_after_the_earliest_is_left_out",
         .given = {{.distance{1}, .instigator{4}, .target{5}}, {.distance{not_a_number}, .instigator{6}, .target{7}}},
         .expected = {{4, 5}}},
        {.name = "an_infinite_arrival_is_left_out",
         .given = {{.distance{positive_infinity}, .instigator{6}, .target{7}},
                   {.distance{1}, .instigator{4}, .target{5}}},
         .expected = {{4, 5}}}};
    for (window_row const& row : rows)
    {
        add_test("skeleton.solve_stages.layer_events.window." + row.name, [row] { check_window(row); });
    }
}

void check_window(window_row const& row)
{
    std::vector<collision_event> const events = make_hand_events(row.given);
    EXPECT_EQ(list_edge_pairs(select_layer_window(events)), row.expected);
}
}
