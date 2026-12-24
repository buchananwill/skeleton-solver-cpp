#include "default_floor.h"
#include "flat_rings.h"
#include "geometry_roles.h"
#include "solve_stages_checks.h"
#include "solve_stages_flat_ring_scenes.h"
#include "solve_stages_flat_ring_states.h"
#include "solve_stages_layer_link_states.h"
#include "solve_stages_rows.h"
#include "step_failure.h"
#include "test_registry.h"

#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

// flatRingVerdict's clauses, their order and their written comparisons, on upstream's hand-built rings.
namespace skeleton_solver_tests::detail
{
using skeleton_solver::perceptual_floor_length;
using skeleton_solver::vector2;
using skeleton_solver::detail::flat_ring_plan;
using skeleton_solver::detail::step_failure_kind;
using skeleton_solver::detail::step_result;
using skeleton_solver::detail::wall_basis;

struct plan_row
{
    std::string name;
    std::function<flat_scene()> make_scene;
    std::optional<step_failure_kind> expected; // none: the ring is flat
};

void add_flat_clause_rows();
void add_flat_order_rows();
void add_flat_bar_rows();
void add_flat_meet_rows();
void add_plan_rows(std::string_view suite, std::vector<plan_row> const& rows);
void check_plan_row(plan_row const& row);

void add_flat_refusal_rows()
{
    add_flat_clause_rows();
    add_flat_order_rows();
    add_flat_bar_rows();
    add_flat_meet_rows();
}

void add_plan_rows(std::string_view suite, std::vector<plan_row> const& rows)
{
    for (plan_row const& row : rows)
    {
        std::string name{suite};
        name.append(".").append(row.name);
        add_test(name, [row] { check_plan_row(row); });
    }
}

// One row for each clause, on upstream's ring that fails it.
void add_flat_clause_rows()
{
    add_plan_rows(
        "skeleton.solve_stages.flat_rings.clause",
        {{.name = "segment_against_wall",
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
         // Every node lies on the x axis, and the walls each tilt 1 in 100 from it, under the tilted floor's
         // resolution, so each runs along its segment while the two pairs lie about 0.02 from each other, over it.
         {.name = "not_one_line_by_walls_alone",
          .make_scene =
              [] {
                  return make_bent_line_scene({point(0, 0), point(1, 0), point(2, 0)}, wall_basis{point(100, 1)},
                                              wall_basis{point(100, -1)});
              },
          .expected = step_failure_kind::flat_not_one_line},
         // The second pair of walls tilts 1 in 100 from the first, under the resolution, and R stands 0.02 off the
         // first stretch's line, over the floor.
         {.name = "not_one_line_by_a_node_alone",
          .make_scene =
              [] {
                  return make_bent_line_scene({point(0, 0), point(1, 0), point(3, 0.02)}, wall_basis{point(1, 0)},
                                              wall_basis{point(100, 1)});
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
          .expected = step_failure_kind::flat_level_doubled}});
}

// Each clause runs over every item before the next: an earlier item failing a later clause never hides a later item
// failing an earlier one.
void add_flat_order_rows()
{
    add_plan_rows(
        "skeleton.solve_stages.flat_rings.order",
        {// At time 1.5 the first segment, P–M, is off its front; the second, M–(1, 2), runs against T2.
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
          .expected = step_failure_kind::flat_level_off_stretch}});
}

// Decision 28's written comparisons. At the floor 2^-20, the time 1 + 2^-20 puts the fronts exactly one floor off the
// nodes, and stretches of 2^-18 are exactly at the bar of four floors; a NaN time leaves every offset NaN, and a NaN
// floor, at the resolution of the default one, makes the bar NaN.
void add_flat_bar_rows()
{
    perceptual_floor_length const binary_floor{0x1p-20};
    add_plan_rows(
        "skeleton.solve_stages.flat_rings.bar",
        {{.name = "front_offset_at_the_floor_passes",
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
          .expected = step_failure_kind::flat_stretch_under_bar}});
}

// Decision 16, where overlapping stretches stand under the floor from each other's ends both along and across, lest a
// node cut the segment, and over it diagonally, lest the nodes be one: 0.9 floors each way is both.
void add_flat_meet_rows()
{
    double const floors = default_floor.value;
    double const off = 0.9 * floors;
    vector2 const origin = point(0, 0);
    vector2 const flat_end = point(20 * floors, 0);
    vector2 const tilted_start = point(0.95 * floors, 0.4 * floors);
    vector2 const tilted_end = point(2.45 * floors, -3.6 * floors);
    add_plan_rows(
        "skeleton.solve_stages.flat_rings.meet",
        {{.name = "parallel_stretches_overlapping_meet",
          .make_scene =
              [off] { return make_tour_scene({point(0, 0), point(10, 0), point(off, off), point(10 + off, off)}); },
          .expected = step_failure_kind::flat_stretches_meet},
         // C–D runs back over A–B, so its start is the farther along A–B's line.
         {.name = "parallel_stretches_overlapping_backward_meet",
          .make_scene =
              [off] { return make_chain_scene({point(0, 0), point(10, 0), point(10 + off, off), point(off, off)}); },
          .expected = step_failure_kind::flat_stretches_meet},
         {.name = "parallel_stretches_off_each_others_line_do_not_meet",
          .make_scene = [] { return make_tour_scene({point(0, 0), point(4, 0), point(0, 2), point(4, 2)}); },
          .expected = step_failure_kind::flat_not_one_line},
         // A–B's line passes C–D beyond D, at (2, 0).
         {.name = "stretches_that_do_not_cross_do_not_meet",
          .make_scene = [] { return make_tour_scene({point(0, 0), point(4, 0), point(2, -2), point(2, -1)}); },
          .expected = step_failure_kind::flat_not_one_line},
         // The tilted stretch crosses the flat one 1.1 floors along it, under the floor from the tilted start alone,
         // and the tilted start stands too near the flat start along it to cut it and over a floor from it to be its
         // node.
         {.name = "crossing_at_the_first_stretchs_end_alone_meets",
          .make_scene = [tilted_start, tilted_end, origin,
                         flat_end] { return make_tour_scene({tilted_start, tilted_end, origin, flat_end}); },
          .expected = step_failure_kind::flat_stretches_meet},
         {.name = "crossing_at_the_second_stretchs_end_alone_meets",
          .make_scene = [origin, flat_end, tilted_start,
                         tilted_end] { return make_tour_scene({origin, flat_end, tilted_start, tilted_end}); },
          .expected = step_failure_kind::flat_stretches_meet}});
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
}
