#include "collision_event.h"
#include "event_order.h"
#include "solve_stages_checks.h"
#include "solve_stages_event_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "test_registry.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <limits>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::clockwise_parent_id;
using skeleton_solver::edge_id;
using skeleton_solver::node_id;
using skeleton_solver::vector2;
using skeleton_solver::widdershins_parent_id;
using skeleton_solver::detail::collision_event;
using skeleton_solver::detail::collision_type;
using skeleton_solver::detail::solver_state;

constexpr double not_a_number = std::numeric_limits<double>::quiet_NaN();
using edge_pair = std::array<int, 2>;

struct edge_ids_row
{
    std::string name;
    edge_pair first;
    edge_pair second;
    int expected;
};

struct earliest_row
{
    std::string name;
    std::vector<hand_event> given;
    std::vector<edge_pair> expected;
};

// The rays of bisectors 4 on are the bases, each from node 0 at (0, 0); the perceptual floor is `floor`.
struct order_row
{
    std::string name;
    std::vector<vector2> bases;
    double floor;
    std::vector<hand_event> given;
    std::vector<edge_pair> expected;
};

void add_edge_ids_rows();
void add_earliest_rows();
void add_order_rows();
void add_place_order_rows();
void add_precedence_rows();
void check_edge_ids(edge_ids_row const& row);
void check_earliest(earliest_row const& row);
void check_order(order_row const& row);
void check_stable_merge_path_keeps_given_order();
[[nodiscard]] solver_state make_ray_state(std::vector<vector2> const& bases, double floor);

void add_event_order_rows()
{
    add_edge_ids_rows();
    add_earliest_rows();
    add_order_rows();
    add_place_order_rows();
    add_precedence_rows();
    add_test("skeleton.solve_stages.event_order.order.stable_merge_path_keeps_given_order",
             check_stable_merge_path_keeps_given_order);
}

void add_edge_ids_rows()
{
    std::vector<edge_ids_row> const rows{
        {.name = "equal", .first = {3, 5}, .second = {3, 5}, .expected = 0},
        {.name = "instigator_less", .first = {3, 9}, .second = {5, 0}, .expected = -2},
        {.name = "instigator_greater", .first = {5, 0}, .second = {3, 9}, .expected = 2},
        {.name = "target_greater", .first = {4, 7}, .second = {4, 4}, .expected = 3},
        {.name = "target_less", .first = {4, 4}, .second = {4, 7}, .expected = -3}};
    for (edge_ids_row const& row : rows)
    {
        add_test("skeleton.solve_stages.event_order.compare_edge_ids." + row.name, [row] { check_edge_ids(row); });
    }
}

// The distances are given beside 2^-46, which is 64 ulps of 1, the moment bar at unit weights.
void add_earliest_rows()
{
    constexpr double bar = 0x1p-46;
    std::vector<earliest_row> const rows{
        {.name = "empty", .given = {}, .expected = {}},
        {.name = "exact_ties_keep_given_order",
         .given = {{.distance = 2, .position = point(0, 0), .instigator = 5, .target = 9},
                   {.distance = 2, .position = point(0, 0), .instigator = 3, .target = 9},
                   {.distance = 2, .position = point(0, 0), .instigator = 4, .target = 9}},
         .expected = {{5, 9}, {3, 9}, {4, 9}}},
        {.name = "single_linkage_chain",
         .given = {{.distance = 1 + bar * 2, .position = point(0, 0), .instigator = 0, .target = 9},
                   {.distance = 1 + bar * 4, .position = point(0, 0), .instigator = 1, .target = 9},
                   {.distance = 1, .position = point(0, 0), .instigator = 2, .target = 9},
                   {.distance = 1 + bar, .position = point(0, 0), .instigator = 3, .target = 9}},
         .expected = {{2, 9}, {3, 9}, {0, 9}}},
        {.name = "bar_is_inclusive",
         .given = {{.distance = 1, .position = point(0, 0), .instigator = 0, .target = 9},
                   {.distance = 1 - bar, .position = point(0, 0), .instigator = 1, .target = 9}},
         .expected = {{1, 9}, {0, 9}}},
        {.name = "past_bar_is_two_moments",
         .given = {{.distance = 1 + bar + 0x1p-52, .position = point(0, 0), .instigator = 1, .target = 9},
                   {.distance = 1, .position = point(0, 0), .instigator = 0, .target = 9}},
         .expected = {{0, 9}}},
        {.name = "weighted_cross_products",
         .given = {{.distance = 1.5, .position = point(0, 0), .instigator = 2, .target = 9},
                   {.distance = 2, .position = point(0, 0), .instigator = 0, .target = 9, .weight = 2},
                   {.distance = 1, .position = point(0, 0), .instigator = 1, .target = 9}},
         .expected = {{0, 9}, {1, 9}}},
        {.name = "nan_arrival_own_moment_nan",
         .given = {{.distance = not_a_number, .position = point(0, 0), .instigator = 0, .target = 9},
                   {.distance = 1, .position = point(0, 0), .instigator = 1, .target = 9}},
         .expected = {{0, 9}}}};
    for (earliest_row const& row : rows)
    {
        add_test("skeleton.solve_stages.event_order.earliest_moment." + row.name, [row] { check_earliest(row); });
    }
}

// Events of one arrival, one type and distinct bisectors are told apart by the first key that differs.
void add_order_rows()
{
    std::vector<vector2> const plain_rays(6, point(0.5, 0.5));
    constexpr double tiny_floor = 1e-6;
    std::vector<order_row> const rows{
        {.name = "empty", .bases = plain_rays, .floor = tiny_floor, .given = {}, .expected = {}},
        {.name = "moment_before_priority",
         .bases = plain_rays,
         .floor = tiny_floor,
         .given = {{.distance = 2, .position = point(1, 0), .instigator = 5, .target = 0},
                   {.distance = 1,
                    .position = point(0, 0),
                    .instigator = 4,
                    .target = 0,
                    .type = collision_type::interior_against_exterior}},
         .expected = {{4, 0}, {5, 0}}},
        {.name = "priority_within_moment",
         .bases = plain_rays,
         .floor = tiny_floor,
         .given = {{.distance = 1,
                    .position = point(0, 0),
                    .instigator = 4,
                    .target = 0,
                    .type = collision_type::out_of_bounds},
                   {.distance = 1,
                    .position = point(1, 0),
                    .instigator = 5,
                    .target = 0,
                    .type = collision_type::phantom_divergent_offset},
                   {.distance = 1,
                    .position = point(2, 0),
                    .instigator = 6,
                    .target = 0,
                    .type = collision_type::interior_against_exterior},
                   {.distance = 1,
                    .position = point(3, 0),
                    .instigator = 7,
                    .target = 0,
                    .type = collision_type::interior_non_adjacent},
                   {.distance = 1, .position = point(4, 0), .instigator = 8, .target = 0}},
         .expected = {{8, 0}, {7, 0}, {6, 0}, {5, 0}, {4, 0}}},
        {.name = "same_cell_falls_to_edge_ids_instigator_first",
         .bases = plain_rays,
         .floor = tiny_floor,
         .given = {{.distance = 1, .position = point(1, 1), .instigator = 6, .target = 8},
                   {.distance = 1, .position = point(1, 1), .instigator = 5, .target = 9},
                   {.distance = 1, .position = point(1, 1), .instigator = 5, .target = 7}},
         .expected = {{5, 7}, {5, 9}, {6, 8}}}};
    for (order_row const& row : rows)
    {
        add_test("skeleton.solve_stages.event_order.order." + row.name, [row] { check_order(row); });
    }
}

// Events 49: the columns are cut on x and the cells of each column on y, each at the floor, left then low.
void add_place_order_rows()
{
    std::vector<vector2> const plain_rays(8, point(0.5, 0.5));
    std::vector<order_row> const rows{
        {.name = "place_within_priority",
         .bases = plain_rays,
         .floor = 1e-6,
         .given = {{.distance = 1, .position = point(0, 5), .instigator = 5, .target = 0},
                   {.distance = 1, .position = point(2, 0), .instigator = 4, .target = 0},
                   {.distance = 1, .position = point(0, 1), .instigator = 6, .target = 0}},
         .expected = {{6, 0}, {5, 0}, {4, 0}}},
        {.name = "places_link_columns_and_cells_by_floor",
         .bases = plain_rays,
         .floor = 0.5,
         .given = {{.distance = 1, .position = point(2, 0), .instigator = 7, .target = 0},
                   {.distance = 1, .position = point(0.8, 2), .instigator = 6, .target = 0},
                   {.distance = 1, .position = point(0.4, 1), .instigator = 5, .target = 0},
                   {.distance = 1, .position = point(0, 3), .instigator = 4, .target = 0}},
         .expected = {{5, 0}, {6, 0}, {4, 0}, {7, 0}}},
        {.name = "nan_x_links_columns_nan",
         .bases = plain_rays,
         .floor = 1e-6,
         .given = {{.distance = 1, .position = point(0, 0), .instigator = 6, .target = 0},
                   {.distance = 1, .position = point(not_a_number, 0), .instigator = 5, .target = 0},
                   {.distance = 1, .position = point(5, 0), .instigator = 4, .target = 0}},
         .expected = {{4, 0}, {5, 0}, {6, 0}}},
        {.name = "nan_y_links_cells_nan",
         .bases = plain_rays,
         .floor = 1e-6,
         .given = {{.distance = 1, .position = point(0, 0), .instigator = 6, .target = 0},
                   {.distance = 1, .position = point(0, not_a_number), .instigator = 5, .target = 0},
                   {.distance = 1, .position = point(0, 5), .instigator = 4, .target = 0}},
         .expected = {{4, 0}, {5, 0}, {6, 0}}}};
    for (order_row const& row : rows)
    {
        add_test("skeleton.solve_stages.event_order.order." + row.name, [row] { check_order(row); });
    }
}

// Events 47 and 48: of two events on one bisector the one nearer along its ray goes first where they are over the floor
// apart. The unit ray (-1, 0) puts distance at the negated x, and the ray (-3, 4) is five times a unit one.
void add_precedence_rows()
{
    std::vector<vector2> const leftward(4, point(-1, 0));
    std::vector<vector2> const steep{point(-3, 4), point(-3, 4)};
    std::vector<order_row> const rows{
        {.name = "nearer_along_shared_bisector_first",
         .bases = leftward,
         .floor = 1e-6,
         .given = {{.distance = 1, .position = point(-3, 0), .instigator = 4, .target = 5},
                   {.distance = 1, .position = point(-1, 0), .instigator = 4, .target = 6}},
         .expected = {{4, 6}, {4, 5}}},
        {.name = "exactly_floor_apart_is_unordered",
         .bases = leftward,
         .floor = 2,
         .given = {{.distance = 1, .position = point(-1, 0), .instigator = 4, .target = 6},
                   {.distance = 1, .position = point(-3, 0), .instigator = 4, .target = 5}},
         .expected = {{4, 5}, {4, 6}}},
        {.name = "just_over_floor_apart_is_ordered",
         .bases = leftward,
         .floor = 1.5,
         .given = {{.distance = 1, .position = point(-3, 0), .instigator = 4, .target = 5},
                   {.distance = 1, .position = point(-1, 0), .instigator = 4, .target = 6}},
         .expected = {{4, 6}, {4, 5}}},
        {.name = "precedence_never_crosses_moments",
         .bases = leftward,
         .floor = 1e-6,
         .given = {{.distance = 2, .position = point(-1, 0), .instigator = 4, .target = 6},
                   {.distance = 1, .position = point(-3, 0), .instigator = 4, .target = 5}},
         .expected = {{4, 5}, {4, 6}}},
        {.name = "target_bisector_is_shared",
         .bases = {point(1, 0), point(-1, 0), point(1, 0), point(1, 0)},
         .floor = 1e-6,
         .given = {{.distance = 1, .position = point(-3, 0), .instigator = 4, .target = 5},
                   {.distance = 1, .position = point(-1, 0), .instigator = 5, .target = 6}},
         .expected = {{5, 6}, {4, 5}}},
        {.name = "exterior_wall_is_not_shared",
         .bases = leftward,
         .floor = 1e-6,
         .given = {{.distance = 1, .position = point(1.2, 1.5), .instigator = 5, .target = 2},
                   {.distance = 1, .position = point(1, 0.5), .instigator = 4, .target = 2}},
         .expected = {{4, 2}, {5, 2}}},
        {.name = "cycle_places_first_unblocked_then_first_unplaced",
         .bases = {point(1, 0), point(0, 1), point(1, 0)},
         .floor = 1e-6,
         .given = {{.distance = 1, .position = point(9, 9), .instigator = 6, .target = 0},
                   {.distance = 1, .position = point(3, 1), .instigator = 5, .target = 4},
                   {.distance = 1, .position = point(1, 3), .instigator = 4, .target = 5}},
         .expected = {{6, 0}, {4, 5}, {5, 4}}},
        {.name = "chain_unblocks_in_turn",
         .bases = {point(-1, 0), point(-1, 0)},
         .floor = 1e-6,
         .given = {{.distance = 1, .position = point(-1, 0), .instigator = 5, .target = 0},
                   {.distance = 1, .position = point(3, 0), .instigator = 4, .target = 0},
                   {.distance = 1, .position = point(1, 0), .instigator = 4, .target = 5}},
         .expected = {{4, 0}, {4, 5}, {5, 0}}},
        {.name = "along_ray_divides_by_basis_length_unordered",
         .bases = steep,
         .floor = 1,
         .given = {{.distance = 1, .position = point(-0.12, 0.16), .instigator = 4, .target = 1},
                   {.distance = 1, .position = point(-0.48, 0.64), .instigator = 4, .target = 0}},
         .expected = {{4, 0}, {4, 1}}},
        {.name = "along_ray_beyond_floor_ordered",
         .bases = steep,
         .floor = 1,
         .given = {{.distance = 1, .position = point(-0.84, 1.12), .instigator = 4, .target = 0},
                   {.distance = 1, .position = point(-0.12, 0.16), .instigator = 4, .target = 1}},
         .expected = {{4, 1}, {4, 0}}}};
    for (order_row const& row : rows)
    {
        add_test("skeleton.solve_stages.event_order.order." + row.name, [row] { check_order(row); });
    }
}

solver_state make_ray_state(std::vector<vector2> const& bases, double floor)
{
    solver_state state = make_square_state_with_bisectors(0);
    for (vector2 const basis : bases)
    {
        add_hand_bisector(state, hand_bisector{.source = node_id{0},
                                               .clockwise_parent = clockwise_parent_id{edge_id{0}},
                                               .widdershins_parent = widdershins_parent_id{edge_id{3}},
                                               .basis = basis});
    }
    state.tolerances.floor = skeleton_solver::perceptual_floor_length{floor};
    return state;
}

void check_edge_ids(edge_ids_row const& row)
{
    auto const made = [](edge_pair const& pair) {
        return skeleton_solver::detail::colliding_edges{
            .instigator = skeleton_solver::detail::instigator_id{edge_id{pair[0]}},
            .target = skeleton_solver::detail::collision_target_id{edge_id{pair[1]}}};
    };
    EXPECT_EQ(skeleton_solver::detail::compare_edge_ids(made(row.first), made(row.second)), row.expected);
}

void check_earliest(earliest_row const& row)
{
    std::vector<collision_event> const events = make_hand_events(row.given);
    EXPECT_EQ(list_edge_pairs(skeleton_solver::detail::find_earliest_moment(events)), row.expected);
}

void check_order(order_row const& row)
{
    solver_state const state = make_ray_state(row.bases, row.floor);
    std::vector<collision_event> const events = make_hand_events(row.given);
    EXPECT_EQ(list_edge_pairs(skeleton_solver::detail::order_pairwise_events(state, events)), row.expected);
}

// Seventy events of one key, which takes the merge sort, differ only by an x far under the floor: they come out as
// given.
void check_stable_merge_path_keeps_given_order()
{
    constexpr int count = 70;
    std::vector<hand_event> described;
    for (int index = 0; index < count; ++index)
    {
        auto const tag = static_cast<double>((index * 37) % count);
        described.push_back(hand_event{.distance = 1, .position = point(tag * 1e-9, 0), .instigator = 4, .target = 5});
    }
    std::vector<collision_event> const events = make_hand_events(described);
    solver_state const state = make_ray_state(std::vector<vector2>(2, point(0.5, 0.5)), 1e-6);
    std::vector<collision_event> const ordered = skeleton_solver::detail::order_pairwise_events(state, events);
    ASSERT_EQ(ordered.size(), events.size());
    for (std::size_t index = 0; index < events.size(); ++index)
    {
        expect_same_vector(ordered[index].position, events[index].position, "event " + std::to_string(index));
    }
}
}
