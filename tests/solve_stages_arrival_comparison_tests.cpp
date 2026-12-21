#include "arrival.h"
#include "arrivals.h"
#include "geometry_roles.h"
#include "solve_stages_arrival_values.h"
#include "solve_stages_checks.h"
#include "solve_stages_rows.h"
#include "test_registry.h"

#include <gtest/gtest.h>

#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::detail::arrival;
using skeleton_solver::detail::arrival_order;
using skeleton_solver::detail::simultaneity_window_length;

struct compare_row
{
    std::string name;
    arrival first;
    arrival second;
    double window;
    arrival_order expected;
};

struct later_row
{
    std::string name;
    arrival first;
    arrival second;
    bool is_expected_first;
};

struct moment_row
{
    std::string name;
    arrival first;
    arrival second;
    bool is_expected_shared;
};

void add_compare_rows();
void add_later_rows();
void add_share_moment_rows();
void check_compare(compare_row const& row);
void check_worked_comparison();
void check_later(later_row const& row);
void check_share_moment(moment_row const& row);

void add_arrival_comparison_rows()
{
    add_compare_rows();
    add_later_rows();
    add_share_moment_rows();
}

void add_compare_rows()
{
    constexpr double ulp_gap = 0x1p-52;
    add_test("skeleton.solve_stages.arrivals.compare.worked_earlier", check_worked_comparison);
    std::vector<compare_row> const compare_rows{{.name = "unit_weights_inside_window_same",
                                                 .first = make_arrival(1, 1),
                                                 .second = make_arrival(1.25, 1),
                                                 .window = 0.5,
                                                 .expected = arrival_order::same},
                                                {.name = "unit_weights_at_window_earlier",
                                                 .first = make_arrival(1, 1),
                                                 .second = make_arrival(1.5, 1),
                                                 .window = 0.5,
                                                 .expected = arrival_order::earlier},
                                                {.name = "unit_weights_beyond_window_earlier",
                                                 .first = make_arrival(1, 1),
                                                 .second = make_arrival(1.75, 1),
                                                 .window = 0.5,
                                                 .expected = arrival_order::earlier},
                                                {.name = "weighted_at_bar_of_slower_weight_later",
                                                 .first = make_arrival(2, 2),
                                                 .second = make_arrival(1.5, 4),
                                                 .window = 2.5,
                                                 .expected = arrival_order::later},
                                                {.name = "weighted_inside_bar_same",
                                                 .first = make_arrival(2, 2),
                                                 .second = make_arrival(1.5, 4),
                                                 .window = 2.75,
                                                 .expected = arrival_order::same},
                                                {.name = "weighted_outside_bar_later",
                                                 .first = make_arrival(2, 2),
                                                 .second = make_arrival(1.5, 4),
                                                 .window = 2.25,
                                                 .expected = arrival_order::later},
                                                {.name = "weighted_at_bar_exchanged_earlier",
                                                 .first = make_arrival(1.5, 4),
                                                 .second = make_arrival(2, 2),
                                                 .window = 2.5,
                                                 .expected = arrival_order::earlier},
                                                {.name = "exact_zero_difference_same",
                                                 .first = make_arrival(2, 1),
                                                 .second = make_arrival(2, 1),
                                                 .window = 0,
                                                 .expected = arrival_order::same},
                                                {.name = "one_ulp_at_window_zero_earlier",
                                                 .first = make_arrival(1, 1),
                                                 .second = make_arrival(1 + ulp_gap, 1),
                                                 .window = 0,
                                                 .expected = arrival_order::earlier},
                                                {.name = "zero_and_negative_zero_are_same_signed_zero",
                                                 .first = make_arrival(0.0, 1),
                                                 .second = make_arrival(-0.0, 1),
                                                 .window = 0,
                                                 .expected = arrival_order::same},
                                                {.name = "negative_zero_and_zero_are_same_signed_zero",
                                                 .first = make_arrival(-0.0, 1),
                                                 .second = make_arrival(0.0, 1),
                                                 .window = 0,
                                                 .expected = arrival_order::same},
                                                {.name = "first_distance_is_later_nan",
                                                 .first = make_arrival(not_a_number, 1),
                                                 .second = make_arrival(1, 1),
                                                 .window = 0.5,
                                                 .expected = arrival_order::later},
                                                {.name = "second_distance_is_later_nan",
                                                 .first = make_arrival(1, 1),
                                                 .second = make_arrival(not_a_number, 1),
                                                 .window = 0.5,
                                                 .expected = arrival_order::later},
                                                {.name = "weight_is_later_nan",
                                                 .first = make_arrival(1, not_a_number),
                                                 .second = make_arrival(1, 1),
                                                 .window = 0,
                                                 .expected = arrival_order::later},
                                                {.name = "infinite_second_is_earlier",
                                                 .first = make_arrival(1, 1),
                                                 .second = make_arrival(positive_infinity, 1),
                                                 .window = 0.5,
                                                 .expected = arrival_order::earlier},
                                                {.name = "infinite_first_is_later",
                                                 .first = make_arrival(positive_infinity, 1),
                                                 .second = make_arrival(1, 1),
                                                 .window = 0.5,
                                                 .expected = arrival_order::later},
                                                {.name = "both_infinite_is_later",
                                                 .first = make_arrival(positive_infinity, 1),
                                                 .second = make_arrival(positive_infinity, 1),
                                                 .window = 0.5,
                                                 .expected = arrival_order::later}};
    for (compare_row const& row : compare_rows)
    {
        add_test("skeleton.solve_stages.arrivals.compare." + row.name, [row] { check_compare(row); });
    }
}

void add_later_rows()
{
    std::vector<later_row> const later_rows{
        {.name = "equal_keeps_first",
         .first = make_arrival(2, 2),
         .second = make_arrival(1, 1),
         .is_expected_first = true},
        {.name = "greater_first", .first = make_arrival(3, 1), .second = make_arrival(1, 1), .is_expected_first = true},
        {.name = "greater_second",
         .first = make_arrival(1, 1),
         .second = make_arrival(3, 2),
         .is_expected_first = false},
        {.name = "first_distance_is_second_nan",
         .first = make_arrival(not_a_number, 1),
         .second = make_arrival(1, 1),
         .is_expected_first = false},
        {.name = "second_distance_is_second_nan",
         .first = make_arrival(1, 1),
         .second = make_arrival(not_a_number, 1),
         .is_expected_first = false},
        {.name = "zero_and_negative_zero_keep_first_signed_zero",
         .first = make_arrival(0.0, 1),
         .second = make_arrival(-0.0, 1),
         .is_expected_first = true},
        {.name = "negative_zero_and_zero_keep_first_signed_zero",
         .first = make_arrival(-0.0, 1),
         .second = make_arrival(0.0, 1),
         .is_expected_first = true},
        {.name = "infinite_first",
         .first = make_arrival(positive_infinity, 1),
         .second = make_arrival(1, 1),
         .is_expected_first = true},
        {.name = "infinite_second",
         .first = make_arrival(1, 1),
         .second = make_arrival(positive_infinity, 1),
         .is_expected_first = false},
        {.name = "both_infinite_keeps_first",
         .first = make_arrival(positive_infinity, 1),
         .second = make_arrival(positive_infinity, 2),
         .is_expected_first = true}};
    for (later_row const& row : later_rows)
    {
        add_test("skeleton.solve_stages.arrivals.later." + row.name, [row] { check_later(row); });
    }
}

void add_share_moment_rows()
{
    std::vector<moment_row> const moment_rows{{.name = "equal_is_shared",
                                               .first = make_arrival(1, 1),
                                               .second = make_arrival(1, 1),
                                               .is_expected_shared = true},
                                              {.name = "at_sixty_four_ulps_is_shared",
                                               .first = make_arrival(1, 1),
                                               .second = make_arrival(1 - 0x1p-46, 1),
                                               .is_expected_shared = true},
                                              {.name = "past_sixty_four_ulps_is_apart",
                                               .first = make_arrival(1, 1),
                                               .second = make_arrival(1 - 0x1p-46 - 0x1p-53, 1),
                                               .is_expected_shared = false},
                                              {.name = "weighted_equal_times_are_shared",
                                               .first = make_arrival(2, 2),
                                               .second = make_arrival(1, 1),
                                               .is_expected_shared = true},
                                              {.name = "nan_distance_is_apart_nan",
                                               .first = make_arrival(not_a_number, 1),
                                               .second = make_arrival(1, 1),
                                               .is_expected_shared = false},
                                              {.name = "zero_and_negative_zero_are_shared_signed_zero",
                                               .first = make_arrival(0.0, 1),
                                               .second = make_arrival(-0.0, 1),
                                               .is_expected_shared = true},
                                              {.name = "negative_at_sixty_four_ulps_is_shared",
                                               .first = make_arrival(-1, 1),
                                               .second = make_arrival(-(1 - 0x1p-46), 1),
                                               .is_expected_shared = true},
                                              {.name = "negative_past_sixty_four_ulps_is_apart",
                                               .first = make_arrival(-1, 1),
                                               .second = make_arrival(-(1 - 0x1p-46 - 0x1p-53), 1),
                                               .is_expected_shared = false},
                                              {.name = "both_infinite_is_apart",
                                               .first = make_arrival(positive_infinity, 1),
                                               .second = make_arrival(positive_infinity, 1),
                                               .is_expected_shared = false}};
    for (moment_row const& row : moment_rows)
    {
        add_test("skeleton.solve_stages.arrivals.share_moment." + row.name, [row] { check_share_moment(row); });
    }
}

void check_compare(compare_row const& row)
{
    EXPECT_EQ(skeleton_solver::detail::compare_arrivals(row.first, row.second, simultaneity_window_length{row.window}),
              row.expected);
}

// Events 19: (1, 1) against (3, 2) gives d1 * w2 - d2 * w1 = -1, so earlier, as times 1 and 1.5 are.
void check_worked_comparison()
{
    arrival const first = make_arrival(1, 1);
    arrival const second = make_arrival(3, 2);
    simultaneity_window_length const window{0.0};
    EXPECT_EQ(skeleton_solver::detail::compare_arrivals(first, second, window), arrival_order::earlier);
    EXPECT_EQ(skeleton_solver::detail::compare_arrivals(second, first, window), arrival_order::later);
    expect_bits(skeleton_solver::detail::get_time(first), 1.0, "time of first");
    expect_bits(skeleton_solver::detail::get_time(second), 1.5, "time of second");
}

void check_later(later_row const& row)
{
    expect_same_arrival(skeleton_solver::detail::get_later_arrival(row.first, row.second),
                        row.is_expected_first ? row.first : row.second);
}

void check_share_moment(moment_row const& row)
{
    EXPECT_EQ(skeleton_solver::detail::do_arrivals_share_moment(row.first, row.second), row.is_expected_shared);
    EXPECT_EQ(skeleton_solver::detail::do_arrivals_share_moment(row.second, row.first), row.is_expected_shared);
}
}
