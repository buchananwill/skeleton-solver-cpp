#include "boundary.h"
#include "default_floor.h"
#include "exterior_graph.h"
#include "flat_rings.h"
#include "geometry_roles.h"
#include "graph_edits.h"
#include "hypotenuse.h"
#include "planar_geometry.h"
#include "ring_components.h"
#include "solve_stages_checks.h"
#include "solve_stages_layer_link_states.h"
#include "solve_stages_link_states.h"
#include "solve_stages_merge_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "step_failure.h"
#include "test_registry.h"
#include "tolerances.h"
#include "wavefront_link_types.h"
#include "wavefront_links.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

// flat-rings.ts on upstream's hand-built rings (holed-flat-and-third-front.test.ts): walls whose fronts stand at time 1
// where the rows say, and members sourced where they stand.
namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::node_id;
using skeleton_solver::perceptual_floor_length;
using skeleton_solver::vector2;
using skeleton_solver::detail::close_flat_rings;
using skeleton_solver::detail::find_flat_ring_plan;
using skeleton_solver::detail::flat_ring_plan;
using skeleton_solver::detail::layer_reading;
using skeleton_solver::detail::layer_time;
using skeleton_solver::detail::newborn_ids;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::solver_tolerances;
using skeleton_solver::detail::step_failure_kind;
using skeleton_solver::detail::step_result;
using skeleton_solver::detail::wall_basis;
using skeleton_solver::detail::wavefront_ring;

// A wall of a hand-built state: its source and its basis, normalised when the state is made; every weight is 1.
struct flat_wall
{
    vector2 from;
    wall_basis basis;
};

// A state, the ring under test and the layer it is read at.
struct flat_scene
{
    solver_state state;
    wavefront_ring ring;
    layer_reading at;
};

// A state and the rings a layer left, in the order the closing reads them.
struct flat_layer
{
    solver_state state;
    std::vector<wavefront_ring> rings;
    layer_reading at;
};

struct plan_row
{
    std::string name;
    std::function<flat_scene()> make_scene;
    std::optional<step_failure_kind> expected; // none: the ring is flat
};

// The expected plan's stretches as {from, to, clockwise wall, widdershins wall} and level ends as {member, end}.
using stretch_numbers = std::array<int, 4>;
using level_end_numbers = std::array<int, 2>;

struct expected_plan
{
    std::vector<vector2> nodes;
    std::vector<int> node_of;
    std::vector<stretch_numbers> stretches;
    std::vector<level_end_numbers> level_ends;
    std::vector<stretch_numbers> ridges;
};

// The base line ring's walls: T1 and T2 run east with fronts on y = 2, B runs west with its front there too, and T3
// and B2 are a second antiparallel pair, on y = 7, that no stretch runs on.
inline constexpr int base_t1 = 0;
inline constexpr int base_t2 = 1;
inline constexpr int base_b = 2;
inline constexpr int base_t3 = 3;
inline constexpr int base_b2 = 4;

void add_flat_plan_rows();
void add_flat_clause_rows();
void add_flat_order_rows();
void add_flat_bar_rows();
void add_flat_closing_rows();

[[nodiscard]] vector2 make_east();
[[nodiscard]] vector2 make_west();
[[nodiscard]] vector2 make_north();
[[nodiscard]] vector2 make_south();
[[nodiscard]] flat_wall make_front_wall(vector2 through, wall_basis basis);
[[nodiscard]] solver_tolerances make_flat_tolerances(perceptual_floor_length floor);
[[nodiscard]] solver_state make_flat_state(std::vector<flat_wall> const& walls, solver_tolerances tolerances);
edge_id add_flat_member(solver_state& state, vector2 at, clockwise_parent_number clockwise,
                        widdershins_parent_number widdershins);
[[nodiscard]] layer_reading make_newborn_reading(double time, wavefront_ring const& newborn);
[[nodiscard]] std::vector<flat_wall> make_base_walls();
[[nodiscard]] wavefront_ring add_base_members(solver_state& state, std::array<vector2, 3> positions);
[[nodiscard]] flat_scene make_base_scene(std::array<vector2, 3> positions, double time);
[[nodiscard]] flat_scene make_base_line();
[[nodiscard]] flat_scene make_base_line_with_floor(perceptual_floor_length floor, double time);
[[nodiscard]] flat_scene make_one_node_scene();
[[nodiscard]] flat_scene make_rotated_base_line();
[[nodiscard]] solver_state make_ridge_state(solver_tolerances tolerances);
[[nodiscard]] wavefront_ring add_ridge_members(solver_state& state);
[[nodiscard]] flat_scene make_ridge_scene(solver_tolerances tolerances);
[[nodiscard]] flat_scene make_cover_count_scene();
[[nodiscard]] flat_scene make_same_way_scene();
[[nodiscard]] flat_scene make_not_antiparallel_scene();
[[nodiscard]] flat_scene make_meeting_scene();
[[nodiscard]] flat_scene make_cycle_scene();
[[nodiscard]] flat_scene make_l_scene(vector2 r);
[[nodiscard]] flat_scene
make_level_scene(std::vector<std::pair<clockwise_parent_number, widdershins_parent_number>> const& extra_walls);
[[nodiscard]] flat_scene make_old_level_scene();
[[nodiscard]] flat_scene make_old_level_on_one_node_scene();
[[nodiscard]] flat_scene make_doubled_pair_count_scene();
[[nodiscard]] flat_scene make_off_stretch_before_old_scene();
[[nodiscard]] flat_scene make_doubled_after_off_stretch_scene();
[[nodiscard]] flat_scene make_bar_scene(double length);
[[nodiscard]] std::optional<flat_ring_plan> find_plan(flat_scene const& scene);
void check_plan_row(plan_row const& row);
void check_plan(flat_scene const& scene, expected_plan const& expected);
void expect_plan(flat_ring_plan const& plan, wavefront_ring const& ring, expected_plan const& expected);
[[nodiscard]] std::vector<stretch_numbers>
number_stretches(std::vector<skeleton_solver::detail::flat_stretch> const& stretches);
void expect_unchanged_by_closing(flat_layer const& layer, step_failure_kind expected);
[[nodiscard]] flat_layer make_lifted_layer(double lift);
void check_lifted_closing(double lift, double sign);
void check_ridge_closing();
void check_refused_candidate();
void check_two_member_ring();
void check_ring_with_area();
void check_accepted_ridge_parent();
void check_non_finite_node();

void add_flat_ring_rows()
{
    add_flat_plan_rows();
    add_flat_clause_rows();
    add_flat_order_rows();
    add_flat_bar_rows();
    add_flat_closing_rows();
}

// The base ring: a, level {T1 | B}, at P (2, 2); m, the straight vertex {T2 | T1}, at M (5, 2); b, level {B | T2}, at
// Q (8, 2). Two stretches, P–M on T1 and B and M–Q on T2 and B; a runs forward on P–M and b backward on M–Q.
void add_flat_plan_rows()
{
    add_test("skeleton.solve_stages.flat_rings.plan.base_line_ring", [] {
        check_plan(make_base_line(), expected_plan{.nodes = {point(2, 2), point(5, 2), point(8, 2)},
                                                   .node_of = {0, 1, 2},
                                                   .stretches = {{0, 1, base_t1, base_b}, {1, 2, base_t2, base_b}},
                                                   .level_ends = {{5, 1}, {7, 1}},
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
                                 .stretches = {{0, 1, base_t2, base_b}, {0, 2, base_b, base_t1}},
                                 .level_ends = {{7, 0}, {5, 0}},
                                 .ridges = {}});
    });
    // No member of the ring is level, so its one stretch is its ridge.
    add_test("skeleton.solve_stages.flat_rings.plan.stretch_no_level_member_runs_is_a_ridge", [] {
        check_plan(make_ridge_scene(make_flat_tolerances(default_floor)),
                   expected_plan{.nodes = {point(2, 2), point(8, 2)},
                                 .node_of = {0, 1, 1, 0},
                                 .stretches = {{0, 1, 0, 1}},
                                 .level_ends = {},
                                 .ridges = {{0, 1, 0, 1}}});
    });
}

// One row for each clause, on upstream's ring that fails it.
void add_flat_clause_rows()
{
    std::vector<plan_row> const rows{
        {.name = "segment_against_wall",
         .make_scene = [] { return make_base_scene({point(8, 2), point(5, 2), point(2, 2)}, 1); },
         .expected = step_failure_kind::flat_segment_against_wall},
        {.name = "segment_off_front",
         .make_scene = [] { return make_base_scene({point(2, 2), point(5, 2), point(8, 2)}, 1.5); },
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
        {.name = "stretches_meet",
         .make_scene = make_meeting_scene,
         .expected = step_failure_kind::flat_stretches_meet},
        {.name = "not_a_tree", .make_scene = make_cycle_scene, .expected = step_failure_kind::flat_not_a_tree},
        {.name = "not_one_line",
         .make_scene = [] { return make_l_scene(point(0, 4)); },
         .expected = step_failure_kind::flat_not_one_line},
        {.name = "stretch_under_bar",
         .make_scene = [] { return make_bar_scene(3 * default_floor.value); },
         .expected = step_failure_kind::flat_stretch_under_bar},
        {.name = "level_not_newborn",
         .make_scene = make_old_level_scene,
         .expected = step_failure_kind::flat_level_not_newborn},
        {.name = "level_not_newborn_on_a_ring_of_one_node",
         .make_scene = make_old_level_on_one_node_scene,
         .expected = step_failure_kind::flat_level_not_newborn},
        {.name = "level_off_stretch",
         .make_scene =
             [] { return make_level_scene({{clockwise_parent_number{base_t3}, widdershins_parent_number{base_b2}}}); },
         .expected = step_failure_kind::flat_level_off_stretch},
        {.name = "level_doubled",
         .make_scene =
             [] { return make_level_scene({{clockwise_parent_number{base_t1}, widdershins_parent_number{base_b}}}); },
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
         .make_scene = [] { return make_base_scene({point(2, 2), point(5, 2), point(1, 2)}, 1.5); },
         .expected = step_failure_kind::flat_segment_against_wall},
        {.name = "cover_count_over_every_pair_before_same_way",
         .make_scene = make_doubled_pair_count_scene,
         .expected = step_failure_kind::flat_stretch_cover_count},
        // The L's short arm, of 3 floors, is also under the bar.
        {.name = "not_one_line_before_under_bar",
         .make_scene = [] { return make_l_scene(point(0, 3 * default_floor.value)); },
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

// Decision 28's written comparisons. The floor 2^-20 and the time 1 + 2^-20 put the fronts exactly one floor off the
// nodes; a NaN time leaves every offset NaN; a NaN floor, at the resolution of the default one, makes the bar NaN.
void add_flat_bar_rows()
{
    perceptual_floor_length const binary_floor{0x1p-20};
    std::vector<plan_row> const rows{
        {.name = "front_offset_at_the_floor_passes",
         .make_scene = [binary_floor] { return make_base_line_with_floor(binary_floor, 1 + 0x1p-20); },
         .expected = std::nullopt},
        {.name = "front_offset_over_the_floor",
         .make_scene = [binary_floor] { return make_base_line_with_floor(binary_floor, 1 + 0x1p-19); },
         .expected = step_failure_kind::flat_segment_off_front},
        {.name = "front_offset_nan",
         .make_scene = [] { return make_base_line_with_floor(default_floor, not_a_number); },
         .expected = std::nullopt},
        {.name = "stretch_at_the_bar",
         .make_scene = [] { return make_bar_scene(4 * default_floor.value); },
         .expected = step_failure_kind::flat_stretch_under_bar},
        {.name = "stretch_just_over_the_bar",
         .make_scene = [] { return make_bar_scene(4.5 * default_floor.value); },
         .expected = std::nullopt},
        {.name = "stretch_bar_nan",
         .make_scene =
             [] {
                 return make_ridge_scene(solver_tolerances{
                     .floor = perceptual_floor_length{not_a_number},
                     .lane = skeleton_solver::detail::coaxiality_floor_length{not_a_number},
                     .resolution = skeleton_solver::detail::compute_angular_resolution(default_floor)});
             },
         .expected = step_failure_kind::flat_stretch_under_bar}};
    for (plan_row const& row : rows)
    {
        add_test("skeleton.solve_stages.flat_rings.bar." + row.name, [row] { check_plan_row(row); });
    }
}

void add_flat_closing_rows()
{
    // m lifted or dropped a quarter floor off y = 2: still flat, of area -0.75 or 0.75 floors, under the bar.
    add_test("skeleton.solve_stages.flat_rings.close.flat_ring_of_negative_area",
             [] { check_lifted_closing(default_floor.value / 4, -1); });
    add_test("skeleton.solve_stages.flat_rings.close.flat_ring_of_positive_area",
             [] { check_lifted_closing(-default_floor.value / 4, 1); });
    add_test("skeleton.solve_stages.flat_rings.close.ridge_is_born_and_members_accepted_then_retired",
             [] { check_ridge_closing(); });
    add_test("skeleton.solve_stages.flat_rings.close.no_ring_closed_where_a_later_candidate_fails",
             [] { check_refused_candidate(); });
    add_test("skeleton.solve_stages.flat_rings.close.ring_of_two_members_is_no_candidate",
             [] { check_two_member_ring(); });
    add_test("skeleton.solve_stages.flat_rings.close.ring_with_area_is_no_candidate", [] { check_ring_with_area(); });
    add_test("skeleton.solve_stages.flat_rings.close.accepted_parent_from_a_ridge",
             [] { check_accepted_ridge_parent(); });
    add_test("skeleton.solve_stages.flat_rings.close.non_finite_node_from_a_node", [] { check_non_finite_node(); });
}

vector2 make_east()
{
    return point(1, 0);
}

vector2 make_west()
{
    return point(-1, 0);
}

vector2 make_north()
{
    return point(0, 1);
}

vector2 make_south()
{
    return point(0, -1);
}

// wallWithFrontThrough: a wall whose front at time 1 runs through `through`, its source one weight behind.
flat_wall make_front_wall(vector2 through, wall_basis basis)
{
    double const size = skeleton_solver::detail::compute_hypotenuse_slow(basis.value.x, basis.value.y);
    vector2 const normal = point(basis.value.y / size, -basis.value.x / size);
    return flat_wall{.from = point(through.x - normal.x, through.y - normal.y), .basis = basis};
}

solver_tolerances make_flat_tolerances(perceptual_floor_length floor)
{
    return solver_tolerances{.floor = floor,
                             .lane = skeleton_solver::detail::compute_coaxiality_floor(floor),
                             .resolution = skeleton_solver::detail::compute_angular_resolution(floor)};
}

// One loop of one exterior edge for each wall, its source at the wall's and its basis the wall's, normalised.
solver_state make_flat_state(std::vector<flat_wall> const& walls, solver_tolerances tolerances)
{
    std::vector<vector2> sources;
    std::ranges::transform(walls, std::back_inserter(sources), [](flat_wall const& wall) { return wall.from; });
    auto const count = static_cast<int>(walls.size());
    skeleton_solver::graph solved =
        skeleton_solver::detail::make_exterior_graph(skeleton_solver::detail::prepared_boundary{
            .normalisation = {},
            .loops = {{.start = skeleton_solver::exterior_id{0}, .count = count}},
            .loop_maps = {},
            .vertices = sources,
            .weights = std::vector<double>(walls.size(), 1.0),
            .diagnostics = {},
            .perceptual_floor = tolerances.floor});
    for (std::size_t index = 0; index < walls.size(); ++index)
    {
        vector2 const basis = walls[index].basis.value;
        double const size = skeleton_solver::detail::compute_hypotenuse_slow(basis.x, basis.y);
        solved.edges[index].basis = point(basis.x / size, basis.y / size);
    }
    return solver_state{.graph = std::move(solved),
                        .accepted = std::vector<bool>(walls.size(), false),
                        .wavefront = std::vector<skeleton_solver::detail::wavefront_links>(walls.size()),
                        .memo = {},
                        .tolerances = tolerances,
                        .step_members = {},
                        .diagnostics = {}};
}

// member: a bisector between two walls, sourced at a node found or added where it stands, along its clockwise wall.
edge_id add_flat_member(solver_state& state, vector2 at, clockwise_parent_number clockwise,
                        widdershins_parent_number widdershins)
{
    node_id const source = expect_value(skeleton_solver::detail::find_or_add_node(state.graph, at));
    return add_hand_bisector(
        state, hand_bisector{.source = source,
                             .clockwise_parent = skeleton_solver::clockwise_parent_id{edge_id{clockwise.value}},
                             .widdershins_parent = skeleton_solver::widdershins_parent_id{edge_id{widdershins.value}},
                             .basis = state.graph.edges[static_cast<std::size_t>(clockwise.value)].basis});
}

layer_reading make_newborn_reading(double time, wavefront_ring const& newborn)
{
    return layer_reading{.time = layer_time{time}, .newborn = newborn_ids{newborn.value}};
}

std::vector<flat_wall> make_base_walls()
{
    return {
        make_front_wall(point(0, 2), wall_basis{make_east()}), make_front_wall(point(5, 2), wall_basis{make_east()}),
        make_front_wall(point(10, 2), wall_basis{make_west()}), make_front_wall(point(0, 7), wall_basis{make_east()}),
        make_front_wall(point(0, 7), wall_basis{make_west()})};
}

// a, m and b, of ids 5, 6 and 7, at the three positions.
wavefront_ring add_base_members(solver_state& state, std::array<vector2, 3> positions)
{
    edge_id const a =
        add_flat_member(state, positions[0], clockwise_parent_number{base_t1}, widdershins_parent_number{base_b});
    edge_id const m =
        add_flat_member(state, positions[1], clockwise_parent_number{base_t2}, widdershins_parent_number{base_t1});
    edge_id const b_member =
        add_flat_member(state, positions[2], clockwise_parent_number{base_b}, widdershins_parent_number{base_t2});
    return wavefront_ring{{a, m, b_member}};
}

flat_scene make_base_scene(std::array<vector2, 3> positions, double time)
{
    solver_state state = make_flat_state(make_base_walls(), make_flat_tolerances(default_floor));
    wavefront_ring ring = add_base_members(state, positions);
    layer_reading at = make_newborn_reading(time, ring);
    return flat_scene{.state = std::move(state), .ring = std::move(ring), .at = std::move(at)};
}

flat_scene make_base_line()
{
    return make_base_scene({point(2, 2), point(5, 2), point(8, 2)}, 1);
}

flat_scene make_base_line_with_floor(perceptual_floor_length floor, double time)
{
    solver_state state = make_flat_state(make_base_walls(), make_flat_tolerances(floor));
    wavefront_ring ring = add_base_members(state, {point(2, 2), point(5, 2), point(8, 2)});
    layer_reading at = make_newborn_reading(time, ring);
    return flat_scene{.state = std::move(state), .ring = std::move(ring), .at = std::move(at)};
}

// The base ring's state with a ring of three members, {T1 | B}, {B | T2} and {T2 | T1}, all at (3, 2).
flat_scene make_one_node_scene()
{
    flat_scene scene = make_base_line();
    vector2 const at = point(3, 2);
    wavefront_ring ring{
        {add_flat_member(scene.state, at, clockwise_parent_number{base_t1}, widdershins_parent_number{base_b}),
         add_flat_member(scene.state, at, clockwise_parent_number{base_b}, widdershins_parent_number{base_t2}),
         add_flat_member(scene.state, at, clockwise_parent_number{base_t2}, widdershins_parent_number{base_t1})}};
    layer_reading at_one = make_newborn_reading(1, ring);
    return flat_scene{.state = std::move(scene.state), .ring = std::move(ring), .at = std::move(at_one)};
}

flat_scene make_rotated_base_line()
{
    flat_scene scene = make_base_line();
    wavefront_ring rotated{{scene.ring.value[1], scene.ring.value[2], scene.ring.value[0]}};
    return flat_scene{.state = std::move(scene.state), .ring = std::move(rotated), .at = std::move(scene.at)};
}

// T (0) runs east and B (1) west, both with fronts on y = 2; W1 (2) runs north and W2 (3) south.
solver_state make_ridge_state(solver_tolerances tolerances)
{
    return make_flat_state({make_front_wall(point(0, 2), wall_basis{make_east()}),
                            make_front_wall(point(10, 2), wall_basis{make_west()}),
                            make_front_wall(point(0, 0), wall_basis{make_north()}),
                            make_front_wall(point(10, 0), wall_basis{make_south()})},
                           tolerances);
}

// p1 {T | W1} at P (2, 2), q1 {W2 | T} and q2 {B | W2} at Q (8, 2), p2 {W1 | B} at P: one stretch, and no level member.
wavefront_ring add_ridge_members(solver_state& state)
{
    vector2 const p = point(2, 2);
    vector2 const q = point(8, 2);
    return wavefront_ring{{add_flat_member(state, p, clockwise_parent_number{0}, widdershins_parent_number{2}),
                           add_flat_member(state, q, clockwise_parent_number{3}, widdershins_parent_number{0}),
                           add_flat_member(state, q, clockwise_parent_number{1}, widdershins_parent_number{3}),
                           add_flat_member(state, p, clockwise_parent_number{2}, widdershins_parent_number{1})}};
}

flat_scene make_ridge_scene(solver_tolerances tolerances)
{
    solver_state state = make_ridge_state(tolerances);
    wavefront_ring ring = add_ridge_members(state);
    layer_reading at = make_newborn_reading(1, ring);
    return flat_scene{.state = std::move(state), .ring = std::move(ring), .at = std::move(at)};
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
    wavefront_ring ring{{add_flat_member(state, p, clockwise_parent_number{0}, widdershins_parent_number{3}),
                         add_flat_member(state, q, clockwise_parent_number{2}, widdershins_parent_number{0}),
                         add_flat_member(state, p, clockwise_parent_number{1}, widdershins_parent_number{2}),
                         add_flat_member(state, q, clockwise_parent_number{3}, widdershins_parent_number{1})}};
    layer_reading at = make_newborn_reading(1, ring);
    return flat_scene{.state = std::move(state), .ring = std::move(ring), .at = std::move(at)};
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
    wavefront_ring ring{{add_flat_member(state, p, clockwise_parent_number{0}, widdershins_parent_number{5}),
                         add_flat_member(state, q, clockwise_parent_number{1}, widdershins_parent_number{0}),
                         add_flat_member(state, r, clockwise_parent_number{2}, widdershins_parent_number{1}),
                         add_flat_member(state, p, clockwise_parent_number{3}, widdershins_parent_number{2}),
                         add_flat_member(state, q, clockwise_parent_number{4}, widdershins_parent_number{3}),
                         add_flat_member(state, r, clockwise_parent_number{5}, widdershins_parent_number{4})}};
    layer_reading at = make_newborn_reading(1, ring);
    return flat_scene{.state = std::move(state), .ring = std::move(ring), .at = std::move(at)};
}

// Two walls tilted 0.01 either way of the stretch's line, 0.02 from antiparallel, at the floor 1e-2, whose resolution
// is the square root of two times 1e-2; the two components are the cosine and sine of 0.01.
flat_scene make_not_antiparallel_scene()
{
    double const cosine = 0.9999500004166653;
    double const sine = 0.009999833334166664;
    vector2 const p = point(0, 0);
    vector2 const q = point(1, 0);
    vector2 const middle = point(0.5, 0);
    solver_state state = make_flat_state({make_front_wall(middle, wall_basis{point(cosine, sine)}),
                                          make_front_wall(middle, wall_basis{point(-cosine, sine)}),
                                          make_front_wall(point(1, 5), wall_basis{make_north()})},
                                         make_flat_tolerances(perceptual_floor_length{1e-2}));
    wavefront_ring ring{{add_flat_member(state, p, clockwise_parent_number{0}, widdershins_parent_number{1}),
                         add_flat_member(state, q, clockwise_parent_number{2}, widdershins_parent_number{0}),
                         add_flat_member(state, q, clockwise_parent_number{1}, widdershins_parent_number{2})}};
    layer_reading at = make_newborn_reading(1, ring);
    return flat_scene{.state = std::move(state), .ring = std::move(ring), .at = std::move(at)};
}

// Stretches A (0, 0)–B (4, 0) and C (2, -2)–D (2, 2) cross at (2, 0), which is no node; A–C joins them into one tour.
flat_scene make_meeting_scene()
{
    vector2 const a = point(0, 0);
    vector2 const b_point = point(4, 0);
    vector2 const c = point(2, -2);
    vector2 const d = point(2, 2);
    solver_state state =
        make_flat_state({make_front_wall(a, wall_basis{make_east()}), make_front_wall(a, wall_basis{make_west()}),
                         make_front_wall(a, wall_basis{point(1, -1)}), make_front_wall(c, wall_basis{make_north()}),
                         make_front_wall(c, wall_basis{make_south()}), make_front_wall(a, wall_basis{point(-1, 1)})},
                        make_flat_tolerances(default_floor));
    wavefront_ring ring{{add_flat_member(state, a, clockwise_parent_number{0}, widdershins_parent_number{5}),
                         add_flat_member(state, b_point, clockwise_parent_number{1}, widdershins_parent_number{0}),
                         add_flat_member(state, a, clockwise_parent_number{2}, widdershins_parent_number{1}),
                         add_flat_member(state, c, clockwise_parent_number{3}, widdershins_parent_number{2}),
                         add_flat_member(state, d, clockwise_parent_number{4}, widdershins_parent_number{3}),
                         add_flat_member(state, c, clockwise_parent_number{5}, widdershins_parent_number{4})}};
    layer_reading at = make_newborn_reading(1, ring);
    return flat_scene{.state = std::move(state), .ring = std::move(ring), .at = std::move(at)};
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
    wavefront_ring ring{{add_flat_member(state, p, clockwise_parent_number{0}, widdershins_parent_number{5}),
                         add_flat_member(state, q, clockwise_parent_number{1}, widdershins_parent_number{0}),
                         add_flat_member(state, r, clockwise_parent_number{2}, widdershins_parent_number{1}),
                         add_flat_member(state, p, clockwise_parent_number{3}, widdershins_parent_number{2}),
                         add_flat_member(state, r, clockwise_parent_number{4}, widdershins_parent_number{3}),
                         add_flat_member(state, q, clockwise_parent_number{5}, widdershins_parent_number{4})}};
    layer_reading at = make_newborn_reading(1, ring);
    return flat_scene{.state = std::move(state), .ring = std::move(ring), .at = std::move(at)};
}

// An L of two stretches, P (0, 0)–Q (4, 0) and P–R: a tree, not on one line.
flat_scene make_l_scene(vector2 r)
{
    vector2 const p = point(0, 0);
    vector2 const q = point(4, 0);
    solver_state state =
        make_flat_state({make_front_wall(p, wall_basis{make_east()}), make_front_wall(p, wall_basis{make_west()}),
                         make_front_wall(p, wall_basis{make_north()}), make_front_wall(p, wall_basis{make_south()})},
                        make_flat_tolerances(default_floor));
    wavefront_ring ring{{add_flat_member(state, p, clockwise_parent_number{0}, widdershins_parent_number{3}),
                         add_flat_member(state, q, clockwise_parent_number{1}, widdershins_parent_number{0}),
                         add_flat_member(state, p, clockwise_parent_number{2}, widdershins_parent_number{1}),
                         add_flat_member(state, r, clockwise_parent_number{3}, widdershins_parent_number{2})}};
    layer_reading at = make_newborn_reading(1, ring);
    return flat_scene{.state = std::move(state), .ring = std::move(ring), .at = std::move(at)};
}

// The base ring with a level member at P for each pair of walls, after b, all newborn.
flat_scene
make_level_scene(std::vector<std::pair<clockwise_parent_number, widdershins_parent_number>> const& extra_walls)
{
    flat_scene scene = make_base_line();
    wavefront_ring ring = scene.ring;
    for (auto const& [clockwise, widdershins] : extra_walls)
    {
        ring.value.push_back(add_flat_member(scene.state, point(2, 2), clockwise, widdershins));
    }
    layer_reading at = make_newborn_reading(1, ring);
    return flat_scene{.state = std::move(scene.state), .ring = std::move(ring), .at = std::move(at)};
}

// The base ring with its level member a older than the layer.
flat_scene make_old_level_scene()
{
    flat_scene scene = make_base_line();
    layer_reading at{.time = layer_time{1}, .newborn = newborn_ids{{scene.ring.value[1], scene.ring.value[2]}}};
    return flat_scene{.state = std::move(scene.state), .ring = std::move(scene.ring), .at = std::move(at)};
}

flat_scene make_old_level_on_one_node_scene()
{
    flat_scene scene = make_one_node_scene();
    layer_reading at{.time = layer_time{1}, .newborn = newborn_ids{{scene.ring.value[1], scene.ring.value[2]}}};
    return flat_scene{.state = std::move(scene.state), .ring = std::move(scene.ring), .at = std::move(at)};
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
    std::vector<std::pair<vector2, int>> const walk{{p, 0}, {q, 1}, {r, 2}, {p, 0}, {q, 0},
                                                    {s, 3}, {q, 0}, {s, 3}, {q, 1}, {r, 2}};
    wavefront_ring ring;
    int widdershins = walk.back().second;
    for (auto const& [at, clockwise] : walk)
    {
        ring.value.push_back(
            add_flat_member(state, at, clockwise_parent_number{clockwise}, widdershins_parent_number{widdershins}));
        widdershins = clockwise;
    }
    layer_reading at = make_newborn_reading(1, ring);
    return flat_scene{.state = std::move(state), .ring = std::move(ring), .at = std::move(at)};
}

// x, a level member at P off every stretch, comes first, and the old b last.
flat_scene make_off_stretch_before_old_scene()
{
    flat_scene scene = make_base_line();
    edge_id const x =
        add_flat_member(scene.state, point(2, 2), clockwise_parent_number{base_t3}, widdershins_parent_number{base_b2});
    std::vector<edge_id> const& base = scene.ring.value;
    wavefront_ring ring{{x, base[0], base[1], base[2]}};
    layer_reading at{.time = layer_time{1}, .newborn = newborn_ids{{x, base[0], base[1]}}};
    return flat_scene{.state = std::move(scene.state), .ring = std::move(ring), .at = std::move(at)};
}

// x1 runs a's way along P–M, doubling it, and x2, after it, runs along no stretch.
flat_scene make_doubled_after_off_stretch_scene()
{
    return make_level_scene({{clockwise_parent_number{base_t1}, widdershins_parent_number{base_b}},
                             {clockwise_parent_number{base_t3}, widdershins_parent_number{base_b2}}});
}

// The base ring with stretches of `length`.
flat_scene make_bar_scene(double length)
{
    return make_base_scene({point(2, 2), point(2 + length, 2), point(2 + 2 * length, 2)}, 1);
}

// ringPolygonAt is the polygon flatRingVerdict reads when none is passed in.
std::optional<flat_ring_plan> find_plan(flat_scene const& scene)
{
    std::vector<vector2> const polygon = skeleton_solver::detail::find_ring_polygon(scene.state, scene.ring, scene.at);
    return expect_some(find_flat_ring_plan(scene.state, scene.ring, scene.at, polygon));
}

void check_plan_row(plan_row const& row)
{
    flat_scene const scene = row.make_scene();
    std::vector<vector2> const polygon = skeleton_solver::detail::find_ring_polygon(scene.state, scene.ring, scene.at);
    step_result<flat_ring_plan> const verdict = find_flat_ring_plan(scene.state, scene.ring, scene.at, polygon);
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
            return stretch_numbers{stretch.from.value, stretch.to.value, stretch.clockwise_wall.value.value,
                                   stretch.widdershins_wall.value.value};
        });
    return numbered;
}

// find_plan's expect_some fails the row where no plan is found.
void check_plan(flat_scene const& scene, expected_plan const& expected)
{
    std::optional<flat_ring_plan> const plan = find_plan(scene);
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
    std::vector<level_end_numbers> level_ends;
    std::ranges::transform(plan.level_ends, std::back_inserter(level_ends),
                           [](skeleton_solver::detail::level_end const& entry) {
                               return level_end_numbers{entry.member.value, entry.end.value};
                           });
    EXPECT_EQ(level_ends, expected.level_ends);
    EXPECT_EQ(number_stretches(plan.ridges.value), expected.ridges);
}

// A refusal closes no ring: the graph, the acceptance and every ring's links are as they were.
void expect_unchanged_by_closing(flat_layer const& layer, step_failure_kind expected)
{
    solver_state state = layer.state;
    expect_failure(close_flat_rings(state, layer.rings, layer.at), expected);
    expect_same_graph_and_acceptance(state, layer.state);
    for (wavefront_ring const& ring : layer.rings)
    {
        expect_live(state, list_ids(ring.value));
    }
}

// The base ring linked as one ring with m moved by `lift` off y = 2, read as the rings among its members.
flat_layer make_lifted_layer(double lift)
{
    solver_state state = make_flat_state(make_base_walls(), make_flat_tolerances(default_floor));
    wavefront_ring const ring = add_base_members(state, {point(2, 2), point(5, 2 + lift), point(8, 2)});
    link_ring(state, list_ids(ring.value));
    std::vector<wavefront_ring> rings = skeleton_solver::detail::find_rings_among(state, ring.value);
    layer_reading at = make_newborn_reading(1, ring);
    return flat_layer{.state = std::move(state), .rings = std::move(rings), .at = std::move(at)};
}

// The area's sign is read for no candidate: a and b end at m's node, and m ends where it stands and is culled.
void check_lifted_closing(double lift, double sign)
{
    flat_layer layer = make_lifted_layer(lift);
    std::vector<vector2> const positions{point(2, 2), point(5, 2 + lift), point(8, 2)};
    double const area = skeleton_solver::detail::compute_signed_area(positions);
    EXPECT_TRUE(area * sign > 0) << "the ring's area has the row's sign";
    std::vector<edge_id> const closed = expect_values(close_flat_rings(layer.state, layer.rings, layer.at));
    std::vector<int> closed_numbers = list_ids(closed);
    std::ranges::sort(closed_numbers);
    EXPECT_EQ(closed_numbers, (std::vector<int>{5, 6, 7}));
    skeleton_solver::graph const& solved = layer.state.graph;
    node_id const m_source = solved.edges[6].source;
    EXPECT_EQ(target_of(solved, 5), m_source.value) << "a";
    EXPECT_EQ(target_of(solved, 6), m_source.value) << "m";
    EXPECT_EQ(target_of(solved, 7), m_source.value) << "b";
    EXPECT_FALSE(solved.interior_edges[0].culled) << "a";
    EXPECT_TRUE(solved.interior_edges[1].culled) << "m";
    EXPECT_FALSE(solved.interior_edges[2].culled) << "b";
    EXPECT_EQ(solved.edges.size(), 8U) << "no ridge is born";
}

// p1, q1, q2 and p2 end at their own nodes and are culled; the ridge {T | B} runs from P's node to Q's.
void check_ridge_closing()
{
    flat_scene scene = make_ridge_scene(make_flat_tolerances(default_floor));
    link_ring(scene.state, list_ids(scene.ring.value));
    std::vector<wavefront_ring> const rings{scene.ring};
    std::vector<edge_id> const closed = expect_values(close_flat_rings(scene.state, rings, scene.at));
    EXPECT_EQ(list_ids(closed), (std::vector<int>{4, 5, 6, 7}));
    skeleton_solver::graph const& solved = scene.state.graph;
    ASSERT_EQ(solved.edges.size(), 9U);
    node_id const p_node = solved.edges[4].source;
    node_id const q_node = solved.edges[5].source;
    for (std::size_t member = 0; member < 4; ++member)
    {
        EXPECT_EQ(target_of(solved, member + 4), solved.edges[member + 4].source.value) << "member " << member + 4;
        EXPECT_TRUE(solved.interior_edges[member].culled) << "member " << member + 4;
    }
    skeleton_solver::interior_edge const& ridge = solved.interior_edges[4];
    EXPECT_EQ(ridge.edge_id.value, 8);
    EXPECT_EQ(ridge.clockwise_parent.value.value, 0);
    EXPECT_EQ(ridge.widdershins_parent.value.value, 1);
    EXPECT_FALSE(ridge.culled);
    EXPECT_EQ(solved.edges[8].source, p_node);
    EXPECT_EQ(target_of(solved, 8), q_node.value);
    for (int const id : {4, 5, 6, 7, 8})
    {
        EXPECT_TRUE(scene.state.accepted[static_cast<std::size_t>(id)]) << "edge " << id << " accepted";
    }
    expect_retired(scene.state, {4, 5, 6, 7});
}

// The base ring passes, then a ring with a and b swapped fails against its wall and one of 3-floor stretches under
// the bar; the first failure is named and the base ring is not closed.
void check_refused_candidate()
{
    solver_state state = make_flat_state(make_base_walls(), make_flat_tolerances(default_floor));
    double const short_step = 3 * default_floor.value;
    std::vector<wavefront_ring> rings{
        add_base_members(state, {point(2, 2), point(5, 2), point(8, 2)}),
        add_base_members(state, {point(8, 2), point(5, 2), point(2, 2)}),
        add_base_members(state, {point(20, 2), point(20 + short_step, 2), point(20 + 2 * short_step, 2)})};
    std::vector<edge_id> newborn;
    for (wavefront_ring const& ring : rings)
    {
        link_ring(state, list_ids(ring.value));
        newborn.insert(newborn.end(), ring.value.begin(), ring.value.end());
    }
    flat_layer const layer{.state = std::move(state),
                           .rings = std::move(rings),
                           .at = layer_reading{.time = layer_time{1}, .newborn = newborn_ids{std::move(newborn)}}};
    expect_unchanged_by_closing(layer, step_failure_kind::flat_segment_against_wall);
}

// a and b alone would fail, b running along no stretch of its parents, but a ring of two is never tested.
void check_two_member_ring()
{
    flat_scene scene = make_base_line();
    wavefront_ring const pair{{scene.ring.value[0], scene.ring.value[2]}};
    link_ring(scene.state, list_ids(pair.value));
    solver_state const before = scene.state;
    std::vector<wavefront_ring> const rings{pair};
    EXPECT_TRUE(expect_values(close_flat_rings(scene.state, rings, scene.at)).empty());
    expect_same_graph_and_acceptance(scene.state, before);
    expect_live(scene.state, list_ids(pair.value));
}

// The triangle P (0, 0), Q (0, 4), R (4, 0), of area 8, is no candidate.
void check_ring_with_area()
{
    solver_state state = make_flat_state({make_front_wall(point(0, 0), wall_basis{make_north()}),
                                          make_front_wall(point(0, 4), wall_basis{point(1, -1)}),
                                          make_front_wall(point(4, 0), wall_basis{make_west()})},
                                         make_flat_tolerances(default_floor));
    wavefront_ring const ring{
        {add_flat_member(state, point(0, 0), clockwise_parent_number{0}, widdershins_parent_number{2}),
         add_flat_member(state, point(0, 4), clockwise_parent_number{1}, widdershins_parent_number{0}),
         add_flat_member(state, point(4, 0), clockwise_parent_number{2}, widdershins_parent_number{1})}};
    link_ring(state, list_ids(ring.value));
    solver_state const before = state;
    std::vector<wavefront_ring> const rings{ring};
    EXPECT_TRUE(expect_values(close_flat_rings(state, rings, make_newborn_reading(1, ring))).empty());
    expect_same_graph_and_acceptance(state, before);
    expect_live(state, list_ids(ring.value));
}

// The ridge's wall T is accepted, so its birth fails before anything is born.
void check_accepted_ridge_parent()
{
    flat_scene scene = make_ridge_scene(make_flat_tolerances(default_floor));
    link_ring(scene.state, list_ids(scene.ring.value));
    accept_hand_edge(scene.state, edge_id{0});
    std::vector<wavefront_ring> const rings{scene.ring};
    expect_failure(close_flat_rings(scene.state, rings, scene.at), step_failure_kind::accepted_parent);
    EXPECT_EQ(scene.state.graph.edges.size(), 8U) << "no ridge is born";
}

// At an infinite floor the member x at (inf, 2) and the two finite ones fall in one node, which is x's source; ending
// x there finds no finite node. At any finite floor every node of a flat ring is finite.
void check_non_finite_node()
{
    solver_state state =
        make_flat_state(make_base_walls(), make_flat_tolerances(perceptual_floor_length{positive_infinity}));
    node_id const distant = add_hand_node(state.graph, point(positive_infinity, 2));
    edge_id const x = add_hand_bisector(
        state, hand_bisector{.source = distant,
                             .clockwise_parent = skeleton_solver::clockwise_parent_id{edge_id{base_t1}},
                             .widdershins_parent = skeleton_solver::widdershins_parent_id{edge_id{base_b}},
                             .basis = state.graph.edges[static_cast<std::size_t>(base_t1)].basis});
    wavefront_ring const ring{
        {x, add_flat_member(state, point(5, 2), clockwise_parent_number{base_b}, widdershins_parent_number{base_t2}),
         add_flat_member(state, point(8, 2), clockwise_parent_number{base_t2}, widdershins_parent_number{base_t1})}};
    link_ring(state, list_ids(ring.value));
    std::vector<wavefront_ring> const rings{ring};
    expect_failure(close_flat_rings(state, rings, make_newborn_reading(1, ring)), step_failure_kind::non_finite_node);
}
}
