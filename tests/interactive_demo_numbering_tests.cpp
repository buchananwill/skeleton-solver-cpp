#include "interactive_demo_canvas_fixtures.h"
#include "interactive_demo_rows.h"
#include "test_registry.h"

#include <skeleton_solver/input_refusal.h>

#include <gtest/gtest.h>

#include <optional>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_oracle/case_record.h>
#include <vector>

namespace skeleton_solver_tests::detail
{
void check_hidden_labels();
void check_result_ids();
void check_reversed_ids();
void check_holed_ids();
void check_clipped_line_ids();
void check_removed_vertex_mark();
void check_step_ids();
void check_indices_without_outcome();
void check_indices_on_refusal();
[[nodiscard]] described_texts list_labels(skeleton_solver_demo::session const& shown);

void add_numbering_label_rows()
{
    add_test("skeleton.interactive_demo.numbering.labels_are_off_when_hidden", check_hidden_labels);
    add_test("skeleton.interactive_demo.numbering.ids_of_the_result", check_result_ids);
    add_test("skeleton.interactive_demo.numbering.ids_of_a_reversed_square", check_reversed_ids);
    add_test("skeleton.interactive_demo.numbering.ids_over_a_hole", check_holed_ids);
    add_test("skeleton.interactive_demo.numbering.ids_of_clipped_lines_sit_on_the_drawn_part", check_clipped_line_ids);
    add_test("skeleton.interactive_demo.numbering.removed_vertex_has_an_x", check_removed_vertex_mark);
    add_test("skeleton.interactive_demo.numbering.ids_at_a_step", check_step_ids);
    add_test("skeleton.interactive_demo.numbering.input_indices_without_an_outcome", check_indices_without_outcome);
    add_test("skeleton.interactive_demo.numbering.input_indices_on_a_refusal", check_indices_on_refusal);
}

void check_hidden_labels()
{
    EXPECT_TRUE(compose_plain(skeleton_solver_demo::make_replay_session(make_canvas_record())).labels.empty());
}

void check_result_ids()
{
    EXPECT_EQ(
        list_labels(skeleton_solver_demo::make_replay_session(make_canvas_record())),
        (described_texts{"n0 106,294", "n1 106,94", "n2 306,94", "n3 306,294", "n4 206,194", "e0 100,200", "e1 200,100",
                         "e2 300,200", "e3 200,300", "e4 150,250", "e5 150,150", "e6 250,150", "e7 250,250"}));
}

// Canvas 13's worked example on a square of 4: (0, 0) is n3 and the edge from it to (4, 0) is e2.
void check_reversed_ids()
{
    described_texts const labels = list_labels(skeleton_solver_demo::make_replay_session(make_reversed_record()));
    ASSERT_GE(labels.size(), 9U);
    EXPECT_EQ(labels[0], "n3 106,294");
    EXPECT_EQ(labels[5], "e2 200,300");
}

// The hole's corners and edges carry on from the outline's, and its one interior node is n7.
void check_holed_ids()
{
    EXPECT_EQ(list_labels(skeleton_solver_demo::make_replay_session(make_holed_record())),
              (described_texts{"n0 106,294", "n1 106,94", "n2 306,94", "n3 306,294", "n4 156,244", "n5 206,244",
                               "n6 206,194", "n7 256,144", "e0 100,200", "e1 200,100", "e2 300,200", "e3 200,300",
                               "e4 175,250", "e5 200,225", "e6 175,225", "e7 200,200"}));
}

// Edges 5 to 7 are cut at the canvas's right edge and numbered at the middle of what is left, and edge 4, wholly right
// of the canvas, has no id.
void check_clipped_line_ids()
{
    EXPECT_EQ(list_labels(skeleton_solver_demo::make_replay_session(make_clipped_record())),
              (described_texts{"n0 106,294", "n1 106,94", "n2 306,94", "n3 306,294", "n4 606,194", "e0 100,200",
                               "e1 200,100", "e2 300,200", "e3 200,300", "e5 250,130", "e6 350,117", "e7 350,283"}));
}

// The removed (0, 2) has the x on it, (0, 4) is n1 though it is input vertex 2, and the two input edges that make e0
// give its id once, on the first.
void check_removed_vertex_mark()
{
    EXPECT_EQ(list_labels(skeleton_solver_demo::make_replay_session(make_removal_record())),
              (described_texts{"n0 106,294", "x 100,200 removed", "n1 106,94", "n2 306,94", "n3 306,294", "n4 206,194",
                               "e0 100,250", "e1 200,100", "e2 300,200", "e3 200,300", "e4 150,250", "e5 150,150",
                               "e6 250,150", "e7 250,250"}));
}

// At step 0 the edges 5 to 7 are stubs of basis (0.6, 0.8), numbered at their middle.
void check_step_ids()
{
    skeleton_solver_demo::session shown = skeleton_solver_demo::make_replay_session(make_canvas_record());
    skeleton_solver_demo::show_step(shown, skeleton_solver_demo::snapshot_index{0});
    EXPECT_EQ(list_labels(shown), (described_texts{"n0 106,294", "n1 106,94", "n2 306,94", "n3 306,294", "n4 206,194",
                                                   "e0 100,200", "e1 200,100", "e2 300,200", "e3 200,300", "e4 150,250",
                                                   "e5 107,90", "e6 307,90", "e7 307,290"}));
}

void check_indices_without_outcome()
{
    skeleton_solver_oracle::case_record record = make_canvas_record();
    record.input.loops.push_back(
        {.vertices = {{.x = 1, .y = 1}, {.x = 2, .y = 1}, {.x = 2, .y = 2}}, .weights = std::nullopt});
    skeleton_solver_demo::session shown = skeleton_solver_demo::make_replay_session(record);
    skeleton_solver_demo::show_origin(shown, skeleton_solver_demo::shown_origin::solved);
    EXPECT_EQ(list_labels(shown), (described_texts{"v0 106,294", "v1 106,94", "v2 306,94", "v3 306,294", "1:v0 156,244",
                                                   "1:v1 206,244", "1:v2 206,194"}));
}

void check_indices_on_refusal()
{
    skeleton_solver_oracle::case_record record = make_canvas_record();
    record.outcome = skeleton_solver::input_refusal{.kind = skeleton_solver::refusal_kind::self_intersecting,
                                                    .loop = std::nullopt,
                                                    .index = std::nullopt,
                                                    .detail = {}};
    EXPECT_EQ(list_labels(skeleton_solver_demo::make_replay_session(record)),
              (described_texts{"v0 106,294", "v1 106,94", "v2 306,94", "v3 306,294"}));
}

described_texts list_labels(skeleton_solver_demo::session const& shown)
{
    return describe_labels(
        skeleton_solver_demo::compose_canvas(shown, make_canvas_view(), skeleton_solver_demo::id_labels::shown));
}
}
