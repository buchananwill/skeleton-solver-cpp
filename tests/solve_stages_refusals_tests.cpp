#include "solve_stages_rows.h"
#include "step_failure.h"
#include "test_registry.h"

#include <skeleton_solver/diagnostic.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// Node 8's refusal kinds: each one's diagnostic (node 8 6) and its one fixed sentence (node 8 8).
namespace skeleton_solver_tests::detail
{
using skeleton_solver::diagnostic_kind;
using skeleton_solver::detail::step_failure_kind;

struct step_refusal_row
{
    std::string name;
    step_failure_kind kind;
    diagnostic_kind refusal;
    std::string_view sentence;
};

[[nodiscard]] std::vector<step_refusal_row> make_step_refusal_rows();
void check_step_refusal(step_refusal_row const& row);
void check_no_final_event_is_no_refusal();
void check_every_sentence_is_distinct();

void add_refusal_rows()
{
    for (step_refusal_row const& row : make_step_refusal_rows())
    {
        add_test("skeleton.solve_stages.refusals." + row.name, [row] { check_step_refusal(row); });
    }
    add_test("skeleton.solve_stages.refusals.no_final_event_is_no_refusal", check_no_final_event_is_no_refusal);
    add_test("skeleton.solve_stages.refusals.every_sentence_is_distinct", check_every_sentence_is_distinct);
}

std::vector<step_refusal_row> make_step_refusal_rows()
{
    diagnostic_kind const multi = diagnostic_kind::multi_ring_step_refused;
    diagnostic_kind const simultaneous = diagnostic_kind::simultaneous_across_rings;
    return {
        {.name = "no_event_across_rings",
         .kind = step_failure_kind::no_event_across_rings,
         .refusal = multi,
         .sentence = "A step of several rings produced no event."},
        {.name = "ring_crosses_itself",
         .kind = step_failure_kind::ring_crosses_itself,
         .refusal = multi,
         .sentence = "A ring's polygon crosses itself, so the sign of its area cannot classify it as outer or inner."},
        {.name = "ring_without_area",
         .kind = step_failure_kind::ring_without_area,
         .refusal = multi,
         .sentence =
             "A ring's area is at or under the degenerate-area bar, so it cannot be classified as outer or inner."},
        {.name = "witness_beside_outer_ring",
         .kind = step_failure_kind::witness_beside_outer_ring,
         .refusal = multi,
         .sentence =
             "An inner ring's witness lies within the floor of an outer ring, so which ring holds it cannot be read."},
        {.name = "witness_in_no_outer_ring",
         .kind = step_failure_kind::witness_in_no_outer_ring,
         .refusal = multi,
         .sentence = "An inner ring's witness lies in no outer ring."},
        {.name = "flat_segment_against_wall",
         .kind = step_failure_kind::flat_segment_against_wall,
         .refusal = multi,
         .sentence = "A degenerate ring is not a flat termination: a segment between its nodes does not run along its "
                     "wall's basis."},
        {.name = "flat_segment_off_front",
         .kind = step_failure_kind::flat_segment_off_front,
         .refusal = multi,
         .sentence = "A degenerate ring is not a flat termination: a node of a segment lies off its wall's front at "
                     "the layer's time."},
        {.name = "flat_stretch_cover_count",
         .kind = step_failure_kind::flat_stretch_cover_count,
         .refusal = multi,
         .sentence = "A degenerate ring is not a flat termination: a stretch is not covered once each way."},
        {.name = "flat_stretch_same_way",
         .kind = step_failure_kind::flat_stretch_same_way,
         .refusal = multi,
         .sentence = "A degenerate ring is not a flat termination: a stretch is covered twice the same way."},
        {.name = "flat_stretch_walls_not_antiparallel",
         .kind = step_failure_kind::flat_stretch_walls_not_antiparallel,
         .refusal = multi,
         .sentence = "A degenerate ring is not a flat termination: a stretch lies on walls that are not antiparallel."},
        {.name = "flat_stretches_meet",
         .kind = step_failure_kind::flat_stretches_meet,
         .refusal = multi,
         .sentence =
             "A degenerate ring is not a flat termination: two stretches cross or overlap away from a shared node."},
        {.name = "flat_not_a_tree",
         .kind = step_failure_kind::flat_not_a_tree,
         .refusal = multi,
         .sentence = "A degenerate ring is not a flat termination: its stretches do not join its nodes as a tree."},
        {.name = "flat_not_one_line",
         .kind = step_failure_kind::flat_not_one_line,
         .refusal = multi,
         .sentence = "A degenerate ring is not a flat termination: its stretches do not lie on one line."},
        {.name = "flat_stretch_under_bar",
         .kind = step_failure_kind::flat_stretch_under_bar,
         .refusal = multi,
         .sentence = "A degenerate ring is not a flat termination: a stretch is no longer than the flat stretch bar."},
        {.name = "flat_level_not_newborn",
         .kind = step_failure_kind::flat_level_not_newborn,
         .refusal = multi,
         .sentence = "A degenerate ring is not a flat termination: a level member was not born in this layer."},
        {.name = "flat_level_off_stretch",
         .kind = step_failure_kind::flat_level_off_stretch,
         .refusal = multi,
         .sentence =
             "A degenerate ring is not a flat termination: a level member runs along no stretch of its parents."},
        {.name = "flat_level_doubled",
         .kind = step_failure_kind::flat_level_doubled,
         .refusal = multi,
         .sentence =
             "A degenerate ring is not a flat termination: two level members run the same way along one stretch."},
        {.name = "third_front_refused",
         .kind = step_failure_kind::third_front_refused,
         .refusal = simultaneous,
         .sentence = "A vertex event meets a third front whose resolution is refused."},
        {.name = "merge_across_rings_unpaired",
         .kind = step_failure_kind::merge_across_rings_unpaired,
         .refusal = simultaneous,
         .sentence = "A vertex event gathers bisectors of several rings in other than one run on each of two, so its "
                     "pairing would depend on the angular order round its node."},
        {.name = "merges_share_across_rings",
         .kind = step_failure_kind::merges_share_across_rings,
         .refusal = simultaneous,
         .sentence =
             "Two vertex events of the layer share a bisector, and an interior event meets bisectors of two rings."},
        {.name = "split_meets_third_front",
         .kind = step_failure_kind::split_meets_third_front,
         .refusal = simultaneous,
         .sentence = "A split meets a third front: its instigator arrives at a vertex event that neither end of its "
                     "struck segment reaches."},
    };
}

void check_step_refusal(step_refusal_row const& row)
{
    EXPECT_EQ(skeleton_solver::detail::find_refusal_diagnostic(row.kind), std::optional{row.refusal});
    EXPECT_EQ(skeleton_solver::detail::describe_step_failure(row.kind), row.sentence);
}

// SSC.D569: upstream pushes nothing for this throw, so it has its sentence and no diagnostic.
void check_no_final_event_is_no_refusal()
{
    EXPECT_EQ(skeleton_solver::detail::find_refusal_diagnostic(step_failure_kind::no_final_event), std::nullopt);
    EXPECT_EQ(skeleton_solver::detail::describe_step_failure(step_failure_kind::no_final_event),
              "A layer of several rings has an empty final event set, so it has no time.");
}

// Every kind before count, node 7's and node 8's, and the sentence of a value that names no failure.
void check_every_sentence_is_distinct()
{
    std::vector<std::string_view> sentences;
    for (int index = 0; index <= static_cast<int>(step_failure_kind::count); ++index)
    {
        sentences.push_back(skeleton_solver::detail::describe_step_failure(static_cast<step_failure_kind>(index)));
    }
    EXPECT_EQ(sentences.size(), std::size_t{34});
    std::ranges::sort(sentences);
    EXPECT_EQ(std::ranges::adjacent_find(sentences), sentences.end());
}
}
