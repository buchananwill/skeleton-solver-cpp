#include "collision.h"
#include "collision_event.h"
#include "solve_stages_checks.h"
#include "solve_stages_hand_events.h"
#include "solve_stages_rows.h"
#include "test_registry.h"

#include <gtest/gtest.h>

#include <optional>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::detail::collision_event;
using skeleton_solver::detail::collision_type;
using skeleton_solver::detail::find_best_collision;

struct best_row
{
    std::string name;
    std::vector<hand_event> given;
    std::optional<edge_pair> expected; // the best event's instigator and target
};

void check_best(best_row const& row);

// Events 75: the best event is the first by arrival of those neither phantom nor out of bounds, else of all. Every row
// gives its events out of order or tied, and each pair of ids names one event.
void add_best_event_rows()
{
    std::vector<best_row> const rows{
        {.name = "earliest_of_those_priced",
         .given = {{.distance{1},
                    .position = point(0, 0),
                    .instigator{4},
                    .target{5},
                    .type = collision_type::phantom_divergent_offset},
                   {.distance{1},
                    .position = point(0, 0),
                    .instigator{6},
                    .target{7},
                    .type = collision_type::out_of_bounds},
                   {.distance{3},
                    .position = point(0, 0),
                    .instigator{8},
                    .target{9},
                    .type = collision_type::interior_pair},
                   {.distance{2},
                    .position = point(0, 0),
                    .instigator{10},
                    .target{11},
                    .type = collision_type::interior_non_adjacent}},
         .expected = edge_pair{10, 11}},
        {.name = "a_priced_event_beats_an_earlier_phantom_one",
         .given = {{.distance{1},
                    .position = point(0, 0),
                    .instigator{4},
                    .target{5},
                    .type = collision_type::phantom_divergent_offset},
                   {.distance{5},
                    .position = point(0, 0),
                    .instigator{6},
                    .target{7},
                    .type = collision_type::interior_pair}},
         .expected = edge_pair{6, 7}},
        {.name = "a_split_is_priced",
         .given = {{.distance{2},
                    .position = point(0, 0),
                    .instigator{5},
                    .target{6},
                    .type = collision_type::interior_pair},
                   {.distance{1},
                    .position = point(0, 0),
                    .instigator{4},
                    .target{1},
                    .type = collision_type::interior_against_exterior}},
         .expected = edge_pair{4, 1}},
        {.name = "exact_ties_keep_the_given_order",
         .given = {{.distance{2},
                    .position = point(0, 0),
                    .instigator{6},
                    .target{7},
                    .type = collision_type::interior_non_adjacent},
                   {.distance{2},
                    .position = point(0, 0),
                    .instigator{4},
                    .target{5},
                    .type = collision_type::interior_pair}},
         .expected = edge_pair{6, 7}},
        {.name = "no_window_separates_near_ties",
         .given = {{.distance{1.0000000000000002}, .position = point(0, 0), .instigator{4}, .target{5}},
                   {.distance{1}, .position = point(0, 0), .instigator{6}, .target{7}}},
         .expected = edge_pair{6, 7}},
        {.name = "the_time_orders_not_the_distance",
         .given = {{.distance{2}, .position = point(0, 0), .instigator{6}, .target{7}},
                   {.distance{3}, .position = point(0, 0), .instigator{4}, .target{5}, .weight{2}}},
         .expected = edge_pair{4, 5}},
        {.name = "with_none_priced_the_earliest_of_all",
         .given = {{.distance{3},
                    .position = point(0, 0),
                    .instigator{4},
                    .target{5},
                    .type = collision_type::out_of_bounds},
                   {.distance{2},
                    .position = point(0, 0),
                    .instigator{6},
                    .target{7},
                    .type = collision_type::phantom_divergent_offset}},
         .expected = edge_pair{6, 7}},
        {.name = "with_none_priced_exact_ties_keep_the_given_order",
         .given = {{.distance{2},
                    .position = point(0, 0),
                    .instigator{4},
                    .target{5},
                    .type = collision_type::phantom_divergent_offset},
                   {.distance{2},
                    .position = point(0, 0),
                    .instigator{6},
                    .target{7},
                    .type = collision_type::out_of_bounds}},
         .expected = edge_pair{4, 5}},
        {.name = "no_events_has_no_best", .given = {}, .expected = std::nullopt}};
    for (best_row const& row : rows)
    {
        add_test("skeleton.solve_stages.pricing.best." + row.name, [row] { check_best(row); });
    }
}

void check_best(best_row const& row)
{
    std::vector<collision_event> const events = make_hand_events(row.given);
    std::optional<collision_event> const best = find_best_collision(events);
    ASSERT_EQ(best.has_value(), row.expected.has_value());
    if (best.has_value())
    {
        EXPECT_EQ(best->edges.instigator.value.value, (*row.expected)[0]);
        EXPECT_EQ(best->edges.target.value.value, (*row.expected)[1]);
    }
}
}
