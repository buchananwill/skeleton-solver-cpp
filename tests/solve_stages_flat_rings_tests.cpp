#include "default_floor.h"
#include "flat_rings.h"
#include "solve_stages_checks.h"
#include "solve_stages_flat_ring_scenes.h"
#include "solve_stages_flat_ring_states.h"
#include "solve_stages_layer_link_states.h"
#include "solve_stages_rows.h"
#include "test_registry.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <optional>
#include <string>
#include <vector>

// flatRingVerdict's plans on upstream's hand-built rings.
namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::vector2;
using skeleton_solver::detail::flat_ring_plan;
using skeleton_solver::detail::wavefront_ring;

// An expected stretch: its two ends as plan node numbers, and its walls.
struct stretch_numbers
{
    int from{};
    int to{};
    clockwise_parent_number clockwise_wall;
    widdershins_parent_number widdershins_wall;

    bool operator==(stretch_numbers const&) const = default;
};

// An expected level end: the member, and the number of the plan node it runs to.
struct level_end_numbers
{
    edge_id member;
    int end{};

    bool operator==(level_end_numbers const&) const = default;
};

struct expected_plan
{
    std::vector<vector2> nodes;
    std::vector<int> node_of;
    std::vector<stretch_numbers> stretches;
    std::vector<level_end_numbers> level_ends;
    std::vector<stretch_numbers> ridges;
};

void check_plan(flat_scene const& scene, expected_plan const& expected);
void expect_plan(flat_ring_plan const& plan, wavefront_ring const& ring, expected_plan const& expected);
[[nodiscard]] std::vector<stretch_numbers>
number_stretches(std::vector<skeleton_solver::detail::flat_stretch> const& stretches);
[[nodiscard]] std::vector<level_end_numbers>
number_level_ends(std::vector<skeleton_solver::detail::level_end> const& level_ends);

// The base ring: a, level {T1 | B}, at P (2, 2); m, the straight vertex {T2 | T1}, at M (5, 2); b, level {B | T2}, at
// Q (8, 2). Two stretches, P–M on T1 and B and M–Q on T2 and B; a runs forward on P–M and b backward on M–Q.
void add_flat_plan_rows()
{
    add_test("skeleton.solve_stages.flat_rings.plan.base_line_ring", [] {
        check_plan(make_base_line(),
                   expected_plan{.nodes = {point(2, 2), point(5, 2), point(8, 2)},
                                 .node_of = {0, 1, 2},
                                 .stretches = {{.from = 0,
                                                .to = 1,
                                                .clockwise_wall = clockwise_parent_number{base_t1},
                                                .widdershins_wall = widdershins_parent_number{base_b}},
                                               {.from = 1,
                                                .to = 2,
                                                .clockwise_wall = clockwise_parent_number{base_t2},
                                                .widdershins_wall = widdershins_parent_number{base_b}}},
                                 .level_ends = {{.member = edge_id{5}, .end = 1}, {.member = edge_id{7}, .end = 1}},
                                 .ridges = {}});
    });
    add_test("skeleton.solve_stages.flat_rings.plan.ring_of_one_node", [] {
        check_plan(make_one_node_scene(),
                   expected_plan{
                       .nodes = {point(3, 2)}, .node_of = {0, 0, 0}, .stretches = {}, .level_ends = {}, .ridges = {}});
    });
    // m, b, a: the segment Q–P is cut at M, the stretches keep their pairs' first-seen order, and the level ends their
    // members' ring order, b before a.
    add_test("skeleton.solve_stages.flat_rings.plan.pieces_cut_and_level_ends_in_ring_order", [] {
        check_plan(make_rotated_base_line(),
                   expected_plan{.nodes = {point(5, 2), point(8, 2), point(2, 2)},
                                 .node_of = {0, 1, 2},
                                 .stretches = {{.from = 0,
                                                .to = 1,
                                                .clockwise_wall = clockwise_parent_number{base_t2},
                                                .widdershins_wall = widdershins_parent_number{base_b}},
                                               {.from = 0,
                                                .to = 2,
                                                .clockwise_wall = clockwise_parent_number{base_b},
                                                .widdershins_wall = widdershins_parent_number{base_t1}}},
                                 .level_ends = {{.member = edge_id{7}, .end = 0}, {.member = edge_id{5}, .end = 0}},
                                 .ridges = {}});
    });
    // No member of the ring is level, so its one stretch is its ridge.
    add_test("skeleton.solve_stages.flat_rings.plan.stretch_no_level_member_runs_is_a_ridge", [] {
        check_plan(make_ridge_scene(), expected_plan{.nodes = {point(2, 2), point(8, 2)},
                                                     .node_of = {0, 1, 1, 0},
                                                     .stretches = {{.from = 0,
                                                                    .to = 1,
                                                                    .clockwise_wall = clockwise_parent_number{0},
                                                                    .widdershins_wall = widdershins_parent_number{1}}},
                                                     .level_ends = {},
                                                     .ridges = {{.from = 0,
                                                                 .to = 1,
                                                                 .clockwise_wall = clockwise_parent_number{0},
                                                                 .widdershins_wall = widdershins_parent_number{1}}}});
    });
    // p runs forward along the one stretch and q backward, so each way holds one and the stretch is no ridge.
    add_test("skeleton.solve_stages.flat_rings.plan.one_level_member_each_way_along_a_stretch", [] {
        check_plan(make_pair_scene(make_flat_tolerances(default_floor)),
                   expected_plan{.nodes = {point(2, 2), point(8, 2)},
                                 .node_of = {0, 1},
                                 .stretches = {{.from = 0,
                                                .to = 1,
                                                .clockwise_wall = clockwise_parent_number{0},
                                                .widdershins_wall = widdershins_parent_number{1}}},
                                 .level_ends = {{.member = edge_id{4}, .end = 1}, {.member = edge_id{5}, .end = 0}},
                                 .ridges = {}});
    });
    // The segment Q–P meets its cuts in node order as M, then N, yet runs through N first, so pieces left in node order
    // would cover M–N twice the same way.
    add_test("skeleton.solve_stages.flat_rings.plan.two_cuts_on_one_segment_in_their_order_along_it", [] {
        check_plan(make_two_cuts_scene(),
                   expected_plan{.nodes = {point(2, 2), point(4, 2), point(6, 2), point(8, 2)},
                                 .node_of = {0, 1, 2, 3},
                                 .stretches = {{.from = 0,
                                                .to = 1,
                                                .clockwise_wall = clockwise_parent_number{0},
                                                .widdershins_wall = widdershins_parent_number{3}},
                                               {.from = 1,
                                                .to = 2,
                                                .clockwise_wall = clockwise_parent_number{1},
                                                .widdershins_wall = widdershins_parent_number{3}},
                                               {.from = 2,
                                                .to = 3,
                                                .clockwise_wall = clockwise_parent_number{2},
                                                .widdershins_wall = widdershins_parent_number{3}}},
                                 .level_ends = {{.member = edge_id{4}, .end = 1}, {.member = edge_id{7}, .end = 2}},
                                 .ridges = {{.from = 1,
                                             .to = 2,
                                             .clockwise_wall = clockwise_parent_number{1},
                                             .widdershins_wall = widdershins_parent_number{3}}}});
    });
}

std::vector<stretch_numbers> number_stretches(std::vector<skeleton_solver::detail::flat_stretch> const& stretches)
{
    std::vector<stretch_numbers> numbered;
    std::ranges::transform(
        stretches, std::back_inserter(numbered), [](skeleton_solver::detail::flat_stretch const& stretch) {
            return stretch_numbers{.from = stretch.from.value,
                                   .to = stretch.to.value,
                                   .clockwise_wall = clockwise_parent_number{stretch.clockwise_wall.value.value},
                                   .widdershins_wall = widdershins_parent_number{stretch.widdershins_wall.value.value}};
        });
    return numbered;
}

std::vector<level_end_numbers> number_level_ends(std::vector<skeleton_solver::detail::level_end> const& level_ends)
{
    std::vector<level_end_numbers> numbered;
    std::ranges::transform(level_ends, std::back_inserter(numbered),
                           [](skeleton_solver::detail::level_end const& entry) {
                               return level_end_numbers{.member = entry.member, .end = entry.end.value};
                           });
    return numbered;
}

// expect_some fails the row where no plan is found.
void check_plan(flat_scene const& scene, expected_plan const& expected)
{
    std::optional<flat_ring_plan> const plan = expect_some(read_verdict(scene));
    if (plan.has_value())
    {
        expect_plan(*plan, scene.ring, expected);
    }
}

void expect_plan(flat_ring_plan const& plan, wavefront_ring const& ring, expected_plan const& expected)
{
    EXPECT_EQ(list_ids(plan.ring.value), list_ids(ring.value));
    ASSERT_EQ(plan.nodes.size(), expected.nodes.size());
    for (std::size_t index = 0; index < expected.nodes.size(); ++index)
    {
        expect_same_vector(plan.nodes[index], expected.nodes[index], "node " + std::to_string(index));
    }
    std::vector<int> node_of;
    std::ranges::transform(plan.node_of, std::back_inserter(node_of),
                           [](skeleton_solver::detail::plan_node node) { return node.value; });
    EXPECT_EQ(node_of, expected.node_of);
    EXPECT_EQ(number_stretches(plan.stretches), expected.stretches);
    EXPECT_EQ(number_level_ends(plan.level_ends), expected.level_ends);
    EXPECT_EQ(number_stretches(plan.ridges.value), expected.ridges);
}
}
