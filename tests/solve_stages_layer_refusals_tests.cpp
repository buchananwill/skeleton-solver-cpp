#include "collision_event.h"
#include "cross_ring_runs.h"
#include "layer_refusals.h"
#include "solve_stages_builders.h"
#include "solve_stages_checks.h"
#include "solve_stages_hand_events.h"
#include "solve_stages_link_states.h"
#include "solve_stages_merge_states.h"
#include "solve_stages_rows.h"
#include "solver_state.h"
#include "step_failure.h"
#include "test_registry.h"
#include "third_fronts.h"
#include "wavefront_member.h"
#include "whole_events.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/vector2.h>

#include <algorithm>
#include <iterator>
#include <optional>
#include <string>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::exterior_id;
using skeleton_solver::perceptual_floor_length;
using skeleton_solver::detail::collision_event;
using skeleton_solver::detail::collision_type;
using skeleton_solver::detail::facing_gap;
using skeleton_solver::detail::merge_placement;
using skeleton_solver::detail::segment_from_id;
using skeleton_solver::detail::segment_to_id;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_failure_kind;
using skeleton_solver::detail::third_front;
using skeleton_solver::detail::third_front_cut;
using skeleton_solver::detail::wavefront_ring;
using skeleton_solver::detail::whole_merge;

using layer_refusal = std::optional<step_failure_kind>;

// What a merge resolved whole carries as its third front.
enum class meeting_shape {
    none,
    cut,
    no_cut,
};

struct whole_refusal_row
{
    std::string name;
    std::vector<meeting_shape> meetings; // one merge each, in order
    layer_refusal expected;
};

// The layer's events are the splits, then the non-splits, so a split always comes first.
struct pairwise_refusal_row
{
    std::string name;
    std::vector<ring_numbers> rings;
    std::vector<hand_event> non_splits;
    std::vector<hand_split> splits;
    layer_refusal expected;
};

void add_whole_layer_refusal_rows();
void add_pairwise_layer_refusal_rows();
void add_pairwise_clause_rows();
void add_pairwise_ring_test_rows();
void add_pairwise_order_rows();
void add_pairwise_event_type_rows();
void add_pairwise_rows(std::vector<pairwise_refusal_row> const& rows);
void check_whole_layer_refusal(whole_refusal_row const& row);
void check_pairwise_layer_refusal(pairwise_refusal_row const& row);
void check_pairwise_passes_unanchored_through();
[[nodiscard]] whole_merge make_met_merge(meeting_shape shape);
[[nodiscard]] std::optional<third_front> make_meeting(meeting_shape shape);
[[nodiscard]] std::vector<collision_event> make_refusal_layer_events(pairwise_refusal_row const& row);
[[nodiscard]] hand_split make_wall_split(int instigator, segment_from_id from, segment_to_id to);
[[nodiscard]] hand_event make_interior_pair(int instigator, int target, skeleton_solver::vector2 position);
[[nodiscard]] hand_event make_typed_pair(collision_type type, int instigator, int target,
                                         skeleton_solver::vector2 position);
[[nodiscard]] std::vector<ring_numbers> make_two_square_rings();

void add_layer_refusal_rows()
{
    add_whole_layer_refusal_rows();
    add_pairwise_layer_refusal_rows();
}

// Node 8 17: a layer resolved whole is refused by its first merge whose third front has no cut.
void add_whole_layer_refusal_rows()
{
    std::vector<whole_refusal_row> const rows{
        {.name = "no_merge_passes", .meetings = {}, .expected = std::nullopt},
        {.name = "merges_meeting_no_third_front_pass",
         .meetings = {meeting_shape::none, meeting_shape::none},
         .expected = std::nullopt},
        {.name = "third_fronts_with_cuts_pass",
         .meetings = {meeting_shape::cut, meeting_shape::none, meeting_shape::cut},
         .expected = std::nullopt},
        {.name = "a_third_front_without_a_cut_refuses",
         .meetings = {meeting_shape::no_cut},
         .expected = step_failure_kind::third_front_refused},
        {.name = "a_later_merge_whose_third_front_has_no_cut_refuses",
         .meetings = {meeting_shape::none, meeting_shape::cut, meeting_shape::no_cut},
         .expected = step_failure_kind::third_front_refused}};
    for (whole_refusal_row const& row : rows)
    {
        add_test("skeleton.solve_stages.layer_refusals.whole." + row.name, [row] { check_whole_layer_refusal(row); });
    }
}

void add_pairwise_layer_refusal_rows()
{
    add_pairwise_clause_rows();
    add_pairwise_ring_test_rows();
    add_pairwise_order_rows();
    add_pairwise_event_type_rows();
    add_test("skeleton.solve_stages.layer_refusals.pairwise.unanchored_merge_passes_through",
             check_pairwise_passes_unanchored_through);
}

// Node 8 17's three reasons, each alone; ring 12 and 13 is a third ring, of two.
void add_pairwise_clause_rows()
{
    add_pairwise_rows({
        {.name = "no_event_passes",
         .rings = make_two_square_rings(),
         .non_splits = {},
         .splits = {},
         .expected = std::nullopt},
        {.name = "a_merge_of_one_run_on_each_of_two_rings_passes",
         .rings = make_two_square_rings(),
         .non_splits = {make_interior_pair(4, 5, point(0, 0)), make_interior_pair(5, 8, point(0, 0))},
         .splits = {},
         .expected = std::nullopt},
        {.name = "a_merge_of_three_rings_is_unpaired",
         .rings = {ring_numbers{{4, 5, 6, 7}}, ring_numbers{{8, 9, 10, 11}}, ring_numbers{{12, 13}}},
         .non_splits = {make_interior_pair(4, 8, point(0, 0)), make_interior_pair(8, 12, point(0, 0))},
         .splits = {},
         .expected = step_failure_kind::merge_across_rings_unpaired},
        {.name = "two_runs_on_one_ring_with_a_third_are_unpaired",
         .rings = make_two_square_rings(),
         .non_splits = {make_interior_pair(4, 6, point(0, 0)), make_interior_pair(6, 8, point(0, 0))},
         .splits = {},
         .expected = step_failure_kind::merge_across_rings_unpaired},
        {.name = "a_run_that_is_its_whole_ring_is_unpaired",
         .rings = {ring_numbers{{4, 5, 6, 7}}, ring_numbers{{12, 13}}},
         .non_splits = {make_interior_pair(12, 13, point(0, 0)), make_interior_pair(13, 4, point(0, 0))},
         .splits = {},
         .expected = step_failure_kind::merge_across_rings_unpaired},
        {.name = "two_runs_on_one_ring_alone_are_not_asked_for_runs",
         .rings = make_two_square_rings(),
         .non_splits = {make_interior_pair(4, 6, point(0, 0))},
         .splits = {},
         .expected = std::nullopt},
        {.name = "shared_merges_with_an_event_across_rings_refuse",
         .rings = make_two_square_rings(),
         .non_splits = {make_interior_pair(4, 5, point(0, 0)), make_interior_pair(5, 6, point(5, 0)),
                        make_interior_pair(7, 8, point(10, 0))},
         .splits = {},
         .expected = step_failure_kind::merges_share_across_rings},
        {.name = "shared_merges_on_one_ring_pass",
         .rings = make_two_square_rings(),
         .non_splits = {make_interior_pair(4, 5, point(0, 0)), make_interior_pair(5, 6, point(5, 0))},
         .splits = {},
         .expected = std::nullopt},
        {.name = "a_split_across_rings_beside_shared_merges_passes",
         .rings = make_two_square_rings(),
         .non_splits = {make_interior_pair(4, 5, point(0, 0)), make_interior_pair(5, 6, point(5, 0))},
         .splits = {make_wall_split(8, segment_from_id{edge_id{9}}, segment_to_id{edge_id{10}})},
         .expected = std::nullopt},
        {.name = "an_event_across_rings_without_shared_merges_passes",
         .rings = make_two_square_rings(),
         .non_splits = {make_interior_pair(7, 8, point(0, 0))},
         .splits = {},
         .expected = std::nullopt},
        {.name = "a_split_meeting_a_third_front_refuses",
         .rings = make_two_square_rings(),
         .non_splits = {make_interior_pair(4, 5, point(0, 0))},
         .splits = {make_wall_split(4, segment_from_id{edge_id{6}}, segment_to_id{edge_id{7}})},
         .expected = step_failure_kind::split_meets_third_front},
        {.name = "a_split_whose_segment_ends_on_an_arrival_passes",
         .rings = make_two_square_rings(),
         .non_splits = {make_interior_pair(4, 5, point(0, 0))},
         .splits = {make_wall_split(4, segment_from_id{edge_id{6}}, segment_to_id{edge_id{5}})},
         .expected = std::nullopt},
        {.name = "a_split_whose_instigator_arrives_at_no_merge_passes",
         .rings = make_two_square_rings(),
         .non_splits = {make_interior_pair(4, 5, point(0, 0))},
         .splits = {make_wall_split(6, segment_from_id{edge_id{8}}, segment_to_id{edge_id{9}})},
         .expected = std::nullopt},
        {.name = "a_split_is_read_against_the_first_merge_holding_its_instigator",
         .rings = make_two_square_rings(),
         .non_splits = {make_interior_pair(5, 6, point(5, 0)), make_interior_pair(4, 5, point(0, 0))},
         .splits = {make_wall_split(5, segment_from_id{edge_id{4}}, segment_to_id{edge_id{7}})},
         .expected = std::nullopt},
    });
}

// Both ring tests read every bisector on no ring, 20 and 21 here, as on one and the same ring.
void add_pairwise_ring_test_rows()
{
    add_pairwise_rows({
        {.name = "a_merge_of_bisectors_on_no_ring_is_on_one_ring",
         .rings = make_two_square_rings(),
         .non_splits = {make_interior_pair(20, 21, point(0, 0))},
         .splits = {},
         .expected = std::nullopt},
        {.name = "a_bisector_on_no_ring_beside_a_rings_is_unpaired",
         .rings = make_two_square_rings(),
         .non_splits = {make_interior_pair(4, 20, point(0, 0))},
         .splits = {},
         .expected = step_failure_kind::merge_across_rings_unpaired},
        {.name = "an_edge_on_two_rings_is_on_the_last",
         .rings = {ring_numbers{{4, 5, 6, 7}}, ring_numbers{{8, 9, 10, 7}}},
         .non_splits = {make_interior_pair(4, 5, point(0, 0)), make_interior_pair(5, 6, point(5, 0)),
                        make_interior_pair(7, 8, point(10, 0))},
         .splits = {},
         .expected = std::nullopt},
        {.name = "an_event_of_bisectors_on_no_ring_is_not_across_rings",
         .rings = make_two_square_rings(),
         .non_splits = {make_interior_pair(4, 5, point(0, 0)), make_interior_pair(5, 6, point(5, 0)),
                        make_interior_pair(20, 21, point(10, 0))},
         .splits = {},
         .expected = std::nullopt},
    });
}

// The reasons are asked in order, whichever event comes first.
void add_pairwise_order_rows()
{
    add_pairwise_rows({
        {.name = "unpaired_before_shared_across_rings",
         .rings = make_two_square_rings(),
         .non_splits = {make_interior_pair(7, 8, point(10, 0)), make_interior_pair(4, 5, point(0, 0)),
                        make_interior_pair(5, 6, point(5, 0)), make_interior_pair(7, 20, point(15, 0))},
         .splits = {},
         .expected = step_failure_kind::merge_across_rings_unpaired},
        {.name = "shared_across_rings_before_a_third_front_meeting",
         .rings = make_two_square_rings(),
         .non_splits = {make_interior_pair(4, 5, point(0, 0)), make_interior_pair(5, 6, point(5, 0)),
                        make_interior_pair(7, 8, point(10, 0))},
         .splits = {make_wall_split(4, segment_from_id{edge_id{6}}, segment_to_id{edge_id{7}})},
         .expected = step_failure_kind::merges_share_across_rings},
    });
}

// The merges gather both kinds of interior event, and neither a phantom nor an out-of-bounds event.
void add_pairwise_event_type_rows()
{
    add_pairwise_rows({
        {.name = "a_non_adjacent_merge_of_three_rings_is_unpaired",
         .rings = {ring_numbers{{4, 5, 6, 7}}, ring_numbers{{8, 9, 10, 11}}, ring_numbers{{12, 13}}},
         .non_splits = {make_typed_pair(collision_type::interior_non_adjacent, 4, 8, point(0, 0)),
                        make_typed_pair(collision_type::interior_non_adjacent, 8, 12, point(0, 0))},
         .splits = {},
         .expected = step_failure_kind::merge_across_rings_unpaired},
        {.name = "a_phantom_event_across_rings_is_no_merge",
         .rings = make_two_square_rings(),
         .non_splits = {make_interior_pair(4, 5, point(0, 0)), make_interior_pair(5, 6, point(5, 0)),
                        make_typed_pair(collision_type::phantom_divergent_offset, 7, 8, point(10, 0))},
         .splits = {},
         .expected = std::nullopt},
        {.name = "an_out_of_bounds_event_across_rings_is_no_merge",
         .rings = make_two_square_rings(),
         .non_splits = {make_interior_pair(4, 5, point(0, 0)), make_interior_pair(5, 6, point(5, 0)),
                        make_typed_pair(collision_type::out_of_bounds, 7, 8, point(10, 0))},
         .splits = {},
         .expected = std::nullopt},
    });
}

void add_pairwise_rows(std::vector<pairwise_refusal_row> const& rows)
{
    for (pairwise_refusal_row const& row : rows)
    {
        add_test("skeleton.solve_stages.layer_refusals.pairwise." + row.name,
                 [row] { check_pairwise_layer_refusal(row); });
    }
}

void check_whole_layer_refusal(whole_refusal_row const& row)
{
    std::vector<whole_merge> merges;
    std::ranges::transform(row.meetings, std::back_inserter(merges), make_met_merge);
    expect_optional_failure_kind(skeleton_solver::detail::find_whole_layer_refusal(merges), row.expected);
}

void check_pairwise_layer_refusal(pairwise_refusal_row const& row)
{
    solver_state const state = make_linked_square_state();
    std::vector<wavefront_ring> const rings = make_rings(row.rings);
    std::vector<collision_event> const events = make_refusal_layer_events(row);
    expect_optional_failure_kind(skeleton_solver::detail::find_pairwise_layer_refusal(state, rings, events),
                                 row.expected);
}

// Node 8 9: the clustering's failure is the refusal's, unchanged.
void check_pairwise_passes_unanchored_through()
{
    solver_state state = make_linked_square_state();
    state.tolerances.floor = perceptual_floor_length{0};
    std::vector<wavefront_ring> const rings = make_rings(make_two_square_rings());
    std::vector<collision_event> const events = make_hand_events({make_interior_pair(4, 5, point(0, 0))});
    expect_optional_failure_kind(skeleton_solver::detail::find_pairwise_layer_refusal(state, rings, events),
                                 step_failure_kind::unanchored_merge);
}

whole_merge make_met_merge(meeting_shape shape)
{
    return whole_merge{.merge = make_origin_merge({4, 5}),
                       .placement = merge_placement{make_ring(ring_numbers{{4, 5, 6, 7}})},
                       .meeting = make_meeting(shape)};
}

std::optional<third_front> make_meeting(meeting_shape shape)
{
    switch (shape)
    {
    case meeting_shape::none:
        return std::nullopt;
    case meeting_shape::cut:
        return third_front{
            .splits = {},
            .cut = third_front_cut{.gaps = {},
                                   .facing = facing_gap{0},
                                   .segment = make_square_segment(exterior_id{0}, segment_from_id{edge_id{6}},
                                                                  segment_to_id{edge_id{7}})}};
    case meeting_shape::no_cut:
        return third_front{.splits = {}, .cut = std::nullopt};
    }
    return std::nullopt;
}

std::vector<collision_event> make_refusal_layer_events(pairwise_refusal_row const& row)
{
    std::vector<collision_event> events;
    std::ranges::transform(row.splits, std::back_inserter(events), make_split_event);
    std::vector<collision_event> const non_splits = make_hand_events(row.non_splits);
    events.insert(events.end(), non_splits.begin(), non_splits.end());
    return events;
}

// A split of the instigator against wall 0, at the origin, striking the segment between `from` and `to`.
hand_split make_wall_split(int instigator, segment_from_id from, segment_to_id to)
{
    return hand_split{.event = {.distance{1},
                                .position = point(0, 0),
                                .instigator{instigator},
                                .target{0},
                                .type = collision_type::interior_against_exterior},
                      .segment = make_square_segment(exterior_id{0}, from, to)};
}

hand_event make_interior_pair(int instigator, int target, skeleton_solver::vector2 position)
{
    return make_typed_pair(collision_type::interior_pair, instigator, target, position);
}

hand_event make_typed_pair(collision_type type, int instigator, int target, skeleton_solver::vector2 position)
{
    return hand_event{.distance{1}, .position = position, .instigator{instigator}, .target{target}, .type = type};
}

// Ring 4 to 7 and ring 8 to 11, two rings of four.
std::vector<ring_numbers> make_two_square_rings()
{
    return {ring_numbers{{4, 5, 6, 7}}, ring_numbers{{8, 9, 10, 11}}};
}
}
