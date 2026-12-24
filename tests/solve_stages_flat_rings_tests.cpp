#include "default_floor.h"
#include "flat_rings.h"
#include "geometry_roles.h"
#include "ring_components.h"
#include "solve_stages_checks.h"
#include "solve_stages_flat_ring_states.h"
#include "solve_stages_layer_link_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "step_failure.h"
#include "test_registry.h"
#include "tolerances.h"
#include "vector_math.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <functional>
#include <iterator>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

// flatRingVerdict on upstream's hand-built rings.
namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::perceptual_floor_length;
using skeleton_solver::vector2;
using skeleton_solver::detail::find_flat_ring_plan;
using skeleton_solver::detail::flat_ring_plan;
using skeleton_solver::detail::layer_reading;
using skeleton_solver::detail::layer_time;
using skeleton_solver::detail::negate;
using skeleton_solver::detail::newborn_ids;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::solver_tolerances;
using skeleton_solver::detail::step_failure_kind;
using skeleton_solver::detail::step_result;
using skeleton_solver::detail::subtract;
using skeleton_solver::detail::wall_basis;
using skeleton_solver::detail::wavefront_ring;

struct plan_row
{
    std::string name;
    std::function<flat_scene()> make_scene;
    std::optional<step_failure_kind> expected; // none: the ring is flat
};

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

void add_flat_plan_rows();
void add_flat_clause_rows();
void add_flat_order_rows();
void add_flat_bar_rows();
void add_flat_meet_rows();

[[nodiscard]] flat_scene make_rotated_base_line();
[[nodiscard]] flat_scene make_two_cuts_scene();
[[nodiscard]] flat_scene make_tilted_segment_scene(vector2 front_through);
[[nodiscard]] flat_scene make_cover_count_scene();
[[nodiscard]] flat_scene make_same_way_scene();
[[nodiscard]] std::vector<flat_wall> make_tilted_walls();
[[nodiscard]] flat_scene make_not_antiparallel_scene();
[[nodiscard]] flat_scene make_not_antiparallel_then_same_way_scene();
[[nodiscard]] flat_scene make_tour_scene(std::array<vector2, 4> nodes);
[[nodiscard]] flat_scene make_cycle_scene();
[[nodiscard]] flat_scene make_l_scene(vector2 q, vector2 r);
[[nodiscard]] flat_scene make_bent_line_scene(std::array<vector2, 3> nodes, vector2 first_basis, vector2 second_basis);
[[nodiscard]] flat_scene
make_level_scene(vector2 at,
                 std::vector<std::pair<clockwise_parent_number, widdershins_parent_number>> const& extra_walls);
[[nodiscard]] flat_scene make_old_level_scene();
[[nodiscard]] flat_scene make_old_level_on_one_node_scene();
[[nodiscard]] flat_scene make_doubled_pair_count_scene();
[[nodiscard]] flat_scene make_off_stretch_before_old_scene();
[[nodiscard]] flat_scene make_doubled_after_off_stretch_scene();
[[nodiscard]] flat_scene make_bar_scene(double length, perceptual_floor_length floor);
[[nodiscard]] flat_scene make_pair_scene(solver_tolerances tolerances);
[[nodiscard]] flat_scene make_pair_at_nan_floor_scene();
[[nodiscard]] step_result<flat_ring_plan> read_verdict(flat_scene const& scene);
void check_plan_row(plan_row const& row);
void check_plan(flat_scene const& scene, expected_plan const& expected);
void expect_plan(flat_ring_plan const& plan, wavefront_ring const& ring, expected_plan const& expected);
[[nodiscard]] std::vector<stretch_numbers>
number_stretches(std::vector<skeleton_solver::detail::flat_stretch> const& stretches);
[[nodiscard]] std::vector<level_end_numbers>
number_level_ends(std::vector<skeleton_solver::detail::level_end> const& level_ends);

void add_flat_ring_rows()
{
    add_flat_plan_rows();
    add_flat_clause_rows();
    add_flat_order_rows();
    add_flat_bar_rows();
    add_flat_meet_rows();
}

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
    // The segment Q–P meets its cuts in node order, M at 4 along it before N at 2, and runs through N first. Left in
    // node order its pieces would cover M–N twice the same way and leave Q–M and N–P covered once.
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

// One row for each clause, on upstream's ring that fails it.
void add_flat_clause_rows()
{
    std::vector<plan_row> const rows{
        {.name = "segment_against_wall",
         .make_scene = [] { return make_base_scene({point(8, 2), point(5, 2), point(2, 2)}, 1, default_floor); },
         .expected = step_failure_kind::flat_segment_against_wall},
        {.name = "segment_off_front",
         .make_scene = [] { return make_base_scene({point(2, 2), point(5, 2), point(8, 2)}, 1.5, default_floor); },
         .expected = step_failure_kind::flat_segment_off_front},
        {.name = "segment_off_front_at_its_to_end_alone",
         .make_scene = [] { return make_tilted_segment_scene(point(0, 0)); },
         .expected = step_failure_kind::flat_segment_off_front},
        {.name = "segment_off_front_at_its_from_end_alone",
         .make_scene = [] { return make_tilted_segment_scene(point(1, 0.0125)); },
         .expected = step_failure_kind::flat_segment_off_front},
        {.name = "stretch_cover_count",
         .make_scene = make_cover_count_scene,
         .expected = step_failure_kind::flat_stretch_cover_count},
        {.name = "stretch_same_way",
         .make_scene = make_same_way_scene,
         .expected = step_failure_kind::flat_stretch_same_way},
        {.name = "stretch_walls_not_antiparallel",
         .make_scene = make_not_antiparallel_scene,
         .expected = step_failure_kind::flat_stretch_walls_not_antiparallel},
        // A–B and C–D cross at (2, 0), which is no node.
        {.name = "stretches_meet",
         .make_scene = [] { return make_tour_scene({point(0, 0), point(4, 0), point(2, -2), point(2, 2)}); },
         .expected = step_failure_kind::flat_stretches_meet},
        {.name = "not_a_tree", .make_scene = make_cycle_scene, .expected = step_failure_kind::flat_not_a_tree},
        {.name = "not_one_line",
         .make_scene = [] { return make_l_scene(point(4, 0), point(0, 4)); },
         .expected = step_failure_kind::flat_not_one_line},
        // Every node lies on the x axis. The walls each tilt 1 in 100 from it, under the resolution of about 0.01414 at
        // this floor, so each runs along its segment; the two pairs lie about 0.02 from each other, over it.
        {.name = "not_one_line_by_walls_alone",
         .make_scene =
             [] {
                 return make_bent_line_scene({point(0, 0), point(1, 0), point(2, 0)}, point(100, 1), point(100, -1));
             },
         .expected = step_failure_kind::flat_not_one_line},
        // The second pair of walls tilts 1 in 100 from the first, under the resolution, and R stands 0.02 off the first
        // stretch's line, over the floor.
        {.name = "not_one_line_by_a_node_alone",
         .make_scene =
             [] {
                 return make_bent_line_scene({point(0, 0), point(1, 0), point(3, 0.02)}, point(1, 0), point(100, 1));
             },
         .expected = step_failure_kind::flat_not_one_line},
        {.name = "stretch_under_bar",
         .make_scene = [] { return make_bar_scene(3 * default_floor.value, default_floor); },
         .expected = step_failure_kind::flat_stretch_under_bar},
        {.name = "level_not_newborn",
         .make_scene = make_old_level_scene,
         .expected = step_failure_kind::flat_level_not_newborn},
        {.name = "level_not_newborn_on_a_ring_of_one_node",
         .make_scene = make_old_level_on_one_node_scene,
         .expected = step_failure_kind::flat_level_not_newborn},
        {.name = "level_off_stretch",
         .make_scene =
             [] {
                 return make_level_scene(point(2, 2),
                                         {{clockwise_parent_number{base_t3}, widdershins_parent_number{base_b2}}});
             },
         .expected = step_failure_kind::flat_level_off_stretch},
        {.name = "level_doubled",
         .make_scene =
             [] {
                 return make_level_scene(point(2, 2),
                                         {{clockwise_parent_number{base_t1}, widdershins_parent_number{base_b}}});
             },
         .expected = step_failure_kind::flat_level_doubled},
        // x runs b's way along M–Q, from its far end.
        {.name = "level_doubled_backward",
         .make_scene =
             [] {
                 return make_level_scene(point(8, 2),
                                         {{clockwise_parent_number{base_b}, widdershins_parent_number{base_t2}}});
             },
         .expected = step_failure_kind::flat_level_doubled}};
    for (plan_row const& row : rows)
    {
        add_test("skeleton.solve_stages.flat_rings.clause." + row.name, [row] { check_plan_row(row); });
    }
}

// Each clause runs over every item before the next: an earlier item failing a later clause never hides a later item
// failing an earlier one.
void add_flat_order_rows()
{
    std::vector<plan_row> const rows{
        // At time 1.5 the first segment, P–M, is off its front; the second, M–(1, 2), runs against T2.
        {.name = "against_wall_over_every_segment_before_off_front",
         .make_scene = [] { return make_base_scene({point(2, 2), point(5, 2), point(1, 2)}, 1.5, default_floor); },
         .expected = step_failure_kind::flat_segment_against_wall},
        {.name = "cover_count_over_every_pair_before_same_way",
         .make_scene = make_doubled_pair_count_scene,
         .expected = step_failure_kind::flat_stretch_cover_count},
        {.name = "same_way_over_every_pair_before_walls_not_antiparallel",
         .make_scene = make_not_antiparallel_then_same_way_scene,
         .expected = step_failure_kind::flat_stretch_same_way},
        // The L's first stretch, P–Q of 3 floors, lies on the line and under the bar; the later one, P–R, is off it.
        {.name = "not_one_line_over_every_stretch_before_under_bar",
         .make_scene = [] { return make_l_scene(point(3 * default_floor.value, 0), point(0, 4)); },
         .expected = step_failure_kind::flat_not_one_line},
        {.name = "not_newborn_over_every_level_before_off_stretch",
         .make_scene = make_off_stretch_before_old_scene,
         .expected = step_failure_kind::flat_level_not_newborn},
        {.name = "off_stretch_over_every_level_before_doubled",
         .make_scene = make_doubled_after_off_stretch_scene,
         .expected = step_failure_kind::flat_level_off_stretch}};
    for (plan_row const& row : rows)
    {
        add_test("skeleton.solve_stages.flat_rings.order." + row.name, [row] { check_plan_row(row); });
    }
}

// Decision 28's written comparisons. At the floor 2^-20, the time 1 + 2^-20 puts the fronts exactly one floor off the
// nodes, and stretches of 2^-18 are exactly at the bar of four floors; a NaN time leaves every offset NaN, and a NaN
// floor, at the resolution of the default one, makes the bar NaN.
void add_flat_bar_rows()
{
    perceptual_floor_length const binary_floor{0x1p-20};
    std::vector<plan_row> const rows{
        {.name = "front_offset_at_the_floor_passes",
         .make_scene =
             [binary_floor] {
                 return make_base_scene({point(2, 2), point(5, 2), point(8, 2)}, 1 + 0x1p-20, binary_floor);
             },
         .expected = std::nullopt},
        {.name = "front_offset_over_the_floor",
         .make_scene =
             [binary_floor] {
                 return make_base_scene({point(2, 2), point(5, 2), point(8, 2)}, 1 + 0x1p-19, binary_floor);
             },
         .expected = step_failure_kind::flat_segment_off_front},
        {.name = "front_offset_nan",
         .make_scene =
             [] { return make_base_scene({point(2, 2), point(5, 2), point(8, 2)}, not_a_number, default_floor); },
         .expected = std::nullopt},
        {.name = "stretch_at_the_bar",
         .make_scene = [binary_floor] { return make_bar_scene(0x1p-18, binary_floor); },
         .expected = step_failure_kind::flat_stretch_under_bar},
        {.name = "stretch_just_over_the_bar",
         .make_scene = [] { return make_bar_scene(4.5 * default_floor.value, default_floor); },
         .expected = std::nullopt},
        {.name = "stretch_bar_nan",
         .make_scene = make_pair_at_nan_floor_scene,
         .expected = step_failure_kind::flat_stretch_under_bar}};
    for (plan_row const& row : rows)
    {
        add_test("skeleton.solve_stages.flat_rings.bar." + row.name, [row] { check_plan_row(row); });
    }
}

// Decision 16 on two stretches of A, B, C and D joined by A–C. Overlapping stretches must stand under the floor from
// each other's ends both along and across, or a node would cut the segment, and over it diagonally, or the nodes would
// be one: 0.9 floors each way is both.
void add_flat_meet_rows()
{
    double const off = 0.9 * default_floor.value;
    std::vector<plan_row> const rows{
        {.name = "parallel_stretches_overlapping_meet",
         .make_scene =
             [off] { return make_tour_scene({point(0, 0), point(10, 0), point(off, off), point(10 + off, off)}); },
         .expected = step_failure_kind::flat_stretches_meet},
        {.name = "parallel_stretches_off_each_others_line_do_not_meet",
         .make_scene = [] { return make_tour_scene({point(0, 0), point(4, 0), point(0, 2), point(4, 2)}); },
         .expected = step_failure_kind::flat_not_one_line},
        // A–B's line passes C–D beyond D, at (2, 0).
        {.name = "stretches_that_do_not_cross_do_not_meet",
         .make_scene = [] { return make_tour_scene({point(0, 0), point(4, 0), point(2, -2), point(2, -1)}); },
         .expected = step_failure_kind::flat_not_one_line}};
    for (plan_row const& row : rows)
    {
        add_test("skeleton.solve_stages.flat_rings.meet." + row.name, [row] { check_plan_row(row); });
    }
}

flat_scene make_rotated_base_line()
{
    flat_scene scene = make_base_line();
    return flat_scene{.state = std::move(scene.state),
                      .ring = wavefront_ring{{scene.ring.value[1], scene.ring.value[2], scene.ring.value[0]}},
                      .at = std::move(scene.at)};
}

// a at P (2, 2), m1 at M (4, 2), m2 at N (6, 2) and b at Q (8, 2): the top walls run P–M, M–N and N–Q, and one bottom
// wall runs Q–P.
flat_scene make_two_cuts_scene()
{
    solver_state state = make_flat_state(
        {make_front_wall(point(0, 2), wall_basis{make_east()}), make_front_wall(point(5, 2), wall_basis{make_east()}),
         make_front_wall(point(7, 2), wall_basis{make_east()}), make_front_wall(point(10, 2), wall_basis{make_west()})},
        make_flat_tolerances(default_floor));
    wavefront_ring const ring = add_walk(state, {{.at = point(2, 2), .clockwise = clockwise_parent_number{0}},
                                                 {.at = point(4, 2), .clockwise = clockwise_parent_number{1}},
                                                 {.at = point(6, 2), .clockwise = clockwise_parent_number{2}},
                                                 {.at = point(8, 2), .clockwise = clockwise_parent_number{3}}});
    return make_flat_scene(std::move(state), ring, 1);
}

// P (0, 0) to Q (1, 0.0125) at the floor 1e-2, whose resolution is about 0.01414: the first wall runs east through
// `front_through`, along the segment at the resolution and off one of its ends by 0.0125, and the second back along it.
flat_scene make_tilted_segment_scene(vector2 front_through)
{
    vector2 const p = point(0, 0);
    solver_state state = make_flat_state(
        {make_front_wall(front_through, wall_basis{make_east()}), make_front_wall(p, wall_basis{point(-1, -0.0125)})},
        make_flat_tolerances(perceptual_floor_length{1e-2}));
    wavefront_ring const ring = add_walk(state, {{.at = p, .clockwise = clockwise_parent_number{0}},
                                                 {.at = point(1, 0.0125), .clockwise = clockwise_parent_number{1}}});
    return make_flat_scene(std::move(state), ring, 1);
}

// P to Q and back twice, on four walls.
flat_scene make_cover_count_scene()
{
    solver_state state = make_flat_state(
        {make_front_wall(point(0, 2), wall_basis{make_east()}), make_front_wall(point(5, 2), wall_basis{make_east()}),
         make_front_wall(point(10, 2), wall_basis{make_west()}), make_front_wall(point(5, 2), wall_basis{make_west()})},
        make_flat_tolerances(default_floor));
    vector2 const p = point(2, 2);
    vector2 const q = point(8, 2);
    wavefront_ring const ring = add_walk(state, {{.at = p, .clockwise = clockwise_parent_number{0}},
                                                 {.at = q, .clockwise = clockwise_parent_number{2}},
                                                 {.at = p, .clockwise = clockwise_parent_number{1}},
                                                 {.at = q, .clockwise = clockwise_parent_number{3}}});
    return make_flat_scene(std::move(state), ring, 1);
}

// A triangle P (0, 0), Q (0, 4), R (4, 0) traced twice the same way, on two walls a side.
flat_scene make_same_way_scene()
{
    vector2 const p = point(0, 0);
    vector2 const q = point(0, 4);
    vector2 const r = point(4, 0);
    vector2 const down = point(1, -1);
    solver_state state =
        make_flat_state({make_front_wall(p, wall_basis{make_north()}), make_front_wall(q, wall_basis{down}),
                         make_front_wall(r, wall_basis{make_west()}), make_front_wall(p, wall_basis{make_north()}),
                         make_front_wall(q, wall_basis{down}), make_front_wall(r, wall_basis{make_west()})},
                        make_flat_tolerances(default_floor));
    wavefront_ring const ring = add_walk(state, {{.at = p, .clockwise = clockwise_parent_number{0}},
                                                 {.at = q, .clockwise = clockwise_parent_number{1}},
                                                 {.at = r, .clockwise = clockwise_parent_number{2}},
                                                 {.at = p, .clockwise = clockwise_parent_number{3}},
                                                 {.at = q, .clockwise = clockwise_parent_number{4}},
                                                 {.at = r, .clockwise = clockwise_parent_number{5}}});
    return make_flat_scene(std::move(state), ring, 1);
}

// Two walls tilted 0.01 either way of the line from P (0, 0) to Q (1, 0), 0.02 from antiparallel, at the floor 1e-2,
// whose resolution is the square root of two times 1e-2; the two components are the cosine and sine of 0.01. A third
// wall, north, is the clockwise parent of a member at Q that begins no segment.
std::vector<flat_wall> make_tilted_walls()
{
    double const cosine = 0.9999500004166653;
    double const sine = 0.009999833334166664;
    vector2 const middle = point(0.5, 0);
    return {make_front_wall(middle, wall_basis{point(cosine, sine)}),
            make_front_wall(middle, wall_basis{point(-cosine, sine)}),
            make_front_wall(point(1, 5), wall_basis{make_north()})};
}

flat_scene make_not_antiparallel_scene()
{
    solver_state state = make_flat_state(make_tilted_walls(), make_flat_tolerances(perceptual_floor_length{1e-2}));
    vector2 const p = point(0, 0);
    vector2 const q = point(1, 0);
    wavefront_ring const ring = add_walk(state, {{.at = p, .clockwise = clockwise_parent_number{0}},
                                                 {.at = q, .clockwise = clockwise_parent_number{2}},
                                                 {.at = q, .clockwise = clockwise_parent_number{1}}});
    return make_flat_scene(std::move(state), ring, 1);
}

// The tilted pair's P–Q, its first pair, then the triangle P, D (0, -1), E (-1, 0) traced twice the same way, on walls
// 3 south, 4 along D–E and 5 east: P–Q's walls are not antiparallel, and P–D, seen later, is covered twice one way.
flat_scene make_not_antiparallel_then_same_way_scene()
{
    vector2 const p = point(0, 0);
    vector2 const q = point(1, 0);
    vector2 const d = point(0, -1);
    vector2 const e = point(-1, 0);
    std::vector<flat_wall> walls = make_tilted_walls();
    walls.push_back(make_front_wall(p, wall_basis{make_south()}));
    walls.push_back(make_front_wall(d, wall_basis{point(-1, 1)}));
    walls.push_back(make_front_wall(e, wall_basis{make_east()}));
    solver_state state = make_flat_state(walls, make_flat_tolerances(perceptual_floor_length{1e-2}));
    wavefront_ring const ring = add_walk(state, {{.at = p, .clockwise = clockwise_parent_number{0}},
                                                 {.at = q, .clockwise = clockwise_parent_number{2}},
                                                 {.at = q, .clockwise = clockwise_parent_number{1}},
                                                 {.at = p, .clockwise = clockwise_parent_number{3}},
                                                 {.at = d, .clockwise = clockwise_parent_number{4}},
                                                 {.at = e, .clockwise = clockwise_parent_number{5}},
                                                 {.at = p, .clockwise = clockwise_parent_number{3}},
                                                 {.at = d, .clockwise = clockwise_parent_number{4}},
                                                 {.at = e, .clockwise = clockwise_parent_number{5}}});
    return make_flat_scene(std::move(state), ring, 1);
}

// Stretches A–B and C–D, which A–C joins into one tour, each on a pair of walls running along it.
flat_scene make_tour_scene(std::array<vector2, 4> nodes)
{
    vector2 const a = nodes[0];
    vector2 const b_point = nodes[1];
    vector2 const c = nodes[2];
    vector2 const d = nodes[3];
    solver_state state = make_flat_state(
        {make_front_wall(a, wall_basis{subtract(b_point, a)}), make_front_wall(a, wall_basis{subtract(a, b_point)}),
         make_front_wall(a, wall_basis{subtract(c, a)}), make_front_wall(c, wall_basis{subtract(d, c)}),
         make_front_wall(c, wall_basis{subtract(c, d)}), make_front_wall(a, wall_basis{subtract(a, c)})},
        make_flat_tolerances(default_floor));
    wavefront_ring const ring = add_walk(state, {{.at = a, .clockwise = clockwise_parent_number{0}},
                                                 {.at = b_point, .clockwise = clockwise_parent_number{1}},
                                                 {.at = a, .clockwise = clockwise_parent_number{2}},
                                                 {.at = c, .clockwise = clockwise_parent_number{3}},
                                                 {.at = d, .clockwise = clockwise_parent_number{4}},
                                                 {.at = c, .clockwise = clockwise_parent_number{5}}});
    return make_flat_scene(std::move(state), ring, 1);
}

// The triangle P, Q, R traced round and back: three stretches on three nodes, a cycle.
flat_scene make_cycle_scene()
{
    vector2 const p = point(0, 0);
    vector2 const q = point(0, 4);
    vector2 const r = point(4, 0);
    solver_state state =
        make_flat_state({make_front_wall(p, wall_basis{make_north()}), make_front_wall(q, wall_basis{point(1, -1)}),
                         make_front_wall(r, wall_basis{make_west()}), make_front_wall(p, wall_basis{make_east()}),
                         make_front_wall(r, wall_basis{point(-1, 1)}), make_front_wall(q, wall_basis{make_south()})},
                        make_flat_tolerances(default_floor));
    wavefront_ring const ring = add_walk(state, {{.at = p, .clockwise = clockwise_parent_number{0}},
                                                 {.at = q, .clockwise = clockwise_parent_number{1}},
                                                 {.at = r, .clockwise = clockwise_parent_number{2}},
                                                 {.at = p, .clockwise = clockwise_parent_number{3}},
                                                 {.at = r, .clockwise = clockwise_parent_number{4}},
                                                 {.at = q, .clockwise = clockwise_parent_number{5}}});
    return make_flat_scene(std::move(state), ring, 1);
}

// An L of two stretches, P (0, 0)–Q on the x axis, first, and P–R on the y axis: a tree, not on one line.
flat_scene make_l_scene(vector2 q, vector2 r)
{
    vector2 const p = point(0, 0);
    solver_state state =
        make_flat_state({make_front_wall(p, wall_basis{make_east()}), make_front_wall(p, wall_basis{make_west()}),
                         make_front_wall(p, wall_basis{make_north()}), make_front_wall(p, wall_basis{make_south()})},
                        make_flat_tolerances(default_floor));
    wavefront_ring const ring = add_walk(state, {{.at = p, .clockwise = clockwise_parent_number{0}},
                                                 {.at = q, .clockwise = clockwise_parent_number{1}},
                                                 {.at = p, .clockwise = clockwise_parent_number{2}},
                                                 {.at = r, .clockwise = clockwise_parent_number{3}}});
    return make_flat_scene(std::move(state), ring, 1);
}

// Two stretches end to end at the floor 1e-2, each on a pair of walls through its middle: the walk P, M, Q, M on the
// first basis, the second, the second reversed and the first reversed.
flat_scene make_bent_line_scene(std::array<vector2, 3> nodes, vector2 first_basis, vector2 second_basis)
{
    vector2 const first_middle = point((nodes[0].x + nodes[1].x) / 2, (nodes[0].y + nodes[1].y) / 2);
    vector2 const second_middle = point((nodes[1].x + nodes[2].x) / 2, (nodes[1].y + nodes[2].y) / 2);
    solver_state state = make_flat_state({make_front_wall(first_middle, wall_basis{first_basis}),
                                          make_front_wall(second_middle, wall_basis{second_basis}),
                                          make_front_wall(second_middle, wall_basis{negate(second_basis)}),
                                          make_front_wall(first_middle, wall_basis{negate(first_basis)})},
                                         make_flat_tolerances(perceptual_floor_length{1e-2}));
    wavefront_ring const ring = add_walk(state, {{.at = nodes[0], .clockwise = clockwise_parent_number{0}},
                                                 {.at = nodes[1], .clockwise = clockwise_parent_number{1}},
                                                 {.at = nodes[2], .clockwise = clockwise_parent_number{2}},
                                                 {.at = nodes[1], .clockwise = clockwise_parent_number{3}}});
    return make_flat_scene(std::move(state), ring, 1);
}

// The base ring with a level member at `at` for each pair of walls, after b, all newborn.
flat_scene
make_level_scene(vector2 at,
                 std::vector<std::pair<clockwise_parent_number, widdershins_parent_number>> const& extra_walls)
{
    flat_scene scene = make_base_line();
    wavefront_ring ring = scene.ring;
    for (auto const& [clockwise, widdershins] : extra_walls)
    {
        ring.value.push_back(add_flat_member(scene.state, at, clockwise, widdershins));
    }
    return make_flat_scene(std::move(scene.state), ring, 1);
}

// The base ring with its level member a older than the layer.
flat_scene make_old_level_scene()
{
    flat_scene scene = make_base_line();
    return flat_scene{
        .state = std::move(scene.state),
        .ring = scene.ring,
        .at = layer_reading{.time = layer_time{1}, .newborn = newborn_ids{{scene.ring.value[1], scene.ring.value[2]}}}};
}

flat_scene make_old_level_on_one_node_scene()
{
    flat_scene scene = make_one_node_scene();
    return flat_scene{
        .state = std::move(scene.state),
        .ring = scene.ring,
        .at = layer_reading{.time = layer_time{1}, .newborn = newborn_ids{{scene.ring.value[1], scene.ring.value[2]}}}};
}

// The walk P, Q, R, P, Q, S, Q, S, Q, R with S (0, 6): P–Q is covered twice the same way, and Q–S, seen later, four
// times.
flat_scene make_doubled_pair_count_scene()
{
    vector2 const p = point(0, 0);
    vector2 const q = point(0, 4);
    vector2 const r = point(4, 0);
    vector2 const s = point(0, 6);
    solver_state state =
        make_flat_state({make_front_wall(p, wall_basis{make_north()}), make_front_wall(q, wall_basis{point(1, -1)}),
                         make_front_wall(r, wall_basis{make_west()}), make_front_wall(s, wall_basis{make_south()})},
                        make_flat_tolerances(default_floor));
    wavefront_ring const ring = add_walk(state, {{.at = p, .clockwise = clockwise_parent_number{0}},
                                                 {.at = q, .clockwise = clockwise_parent_number{1}},
                                                 {.at = r, .clockwise = clockwise_parent_number{2}},
                                                 {.at = p, .clockwise = clockwise_parent_number{0}},
                                                 {.at = q, .clockwise = clockwise_parent_number{0}},
                                                 {.at = s, .clockwise = clockwise_parent_number{3}},
                                                 {.at = q, .clockwise = clockwise_parent_number{0}},
                                                 {.at = s, .clockwise = clockwise_parent_number{3}},
                                                 {.at = q, .clockwise = clockwise_parent_number{1}},
                                                 {.at = r, .clockwise = clockwise_parent_number{2}}});
    return make_flat_scene(std::move(state), ring, 1);
}

// x, a level member at P off every stretch, comes first, and the old b last.
flat_scene make_off_stretch_before_old_scene()
{
    flat_scene scene = make_base_line();
    edge_id const x =
        add_flat_member(scene.state, point(2, 2), clockwise_parent_number{base_t3}, widdershins_parent_number{base_b2});
    std::vector<edge_id> const& base = scene.ring.value;
    return flat_scene{.state = std::move(scene.state),
                      .ring = wavefront_ring{{x, base[0], base[1], base[2]}},
                      .at = layer_reading{.time = layer_time{1}, .newborn = newborn_ids{{x, base[0], base[1]}}}};
}

// x1 runs a's way along P–M, doubling it, and x2, after it, runs along no stretch.
flat_scene make_doubled_after_off_stretch_scene()
{
    return make_level_scene(point(2, 2), {{clockwise_parent_number{base_t1}, widdershins_parent_number{base_b}},
                                          {clockwise_parent_number{base_t3}, widdershins_parent_number{base_b2}}});
}

// The base ring with stretches of `length`.
flat_scene make_bar_scene(double length, perceptual_floor_length floor)
{
    return make_base_scene({point(2, 2), point(2 + length, 2), point(2 + 2 * length, 2)}, 1, floor);
}

// p {T | B} at P (2, 2) and q {B | T} at Q (8, 2), of ids 4 and 5: two nodes and one stretch.
flat_scene make_pair_scene(solver_tolerances tolerances)
{
    solver_state state = make_ridge_state(tolerances);
    wavefront_ring const ring = add_walk(state, {{.at = point(2, 2), .clockwise = clockwise_parent_number{0}},
                                                 {.at = point(8, 2), .clockwise = clockwise_parent_number{1}}});
    return make_flat_scene(std::move(state), ring, 1);
}

// The pair at a NaN floor, which every earlier clause passes.
flat_scene make_pair_at_nan_floor_scene()
{
    return make_pair_scene(
        solver_tolerances{.floor = perceptual_floor_length{not_a_number},
                          .lane = skeleton_solver::detail::coaxiality_floor_length{not_a_number},
                          .resolution = skeleton_solver::detail::compute_angular_resolution(default_floor)});
}

// ringPolygonAt is the polygon flatRingVerdict reads when none is passed in.
step_result<flat_ring_plan> read_verdict(flat_scene const& scene)
{
    std::vector<vector2> const polygon = skeleton_solver::detail::find_ring_polygon(scene.state, scene.ring, scene.at);
    return find_flat_ring_plan(scene.state, scene.ring, scene.at, polygon);
}

void check_plan_row(plan_row const& row)
{
    step_result<flat_ring_plan> const verdict = read_verdict(row.make_scene());
    if (row.expected.has_value())
    {
        expect_failure(verdict, *row.expected);
    }
    else
    {
        EXPECT_TRUE(std::holds_alternative<flat_ring_plan>(verdict)) << "the ring is flat";
    }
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
