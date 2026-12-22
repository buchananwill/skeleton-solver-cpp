#include "interactive_demo_inspection_fixtures.h"
#include "interactive_demo_inspection_rows.h"

#include <skeleton_solver/element_ids.h>

#include <optional>
#include <skeleton_solver_demo/selection.h>
#include <skeleton_solver_demo/session.h>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::node_id;

// What nothing selected shows of the fixtures' normalisation, then these three lines.
[[nodiscard]] std::vector<std::string> make_nothing_selected_lines(std::string complete, std::string nodes,
                                                                   std::string edges);

std::vector<inspection_row> make_graph_selection_rows()
{
    return {
        {.name = "nothing_at_the_result",
         .shown = inspected_case::removals,
         .step = std::nullopt,
         .chosen = std::monostate{},
         .expected = make_nothing_selected_lines("complete no", "nodes 7", "edges 8")},
        {.name = "nothing_at_the_first_step_counts_that_step",
         .shown = inspected_case::removals,
         .step = skeleton_solver_demo::snapshot_index{0},
         .chosen = std::monostate{},
         .expected = make_nothing_selected_lines("complete no", "nodes 6", "edges 6")},
        {.name = "nothing_of_a_complete_result",
         .shown = inspected_case::intact,
         .step = std::nullopt,
         .chosen = std::monostate{},
         .expected = make_nothing_selected_lines("complete yes", "nodes 7", "edges 8")},
        {.name = "nothing_of_a_refusal",
         .shown = inspected_case::refused,
         .step = std::nullopt,
         .chosen = std::monostate{},
         .expected = {}},
        {.name = "nothing_with_no_outcome",
         .shown = inspected_case::unsolved,
         .step = std::nullopt,
         .chosen = std::monostate{},
         .expected = {}},
        {.name = "node_without_out_edges",
         .shown = inspected_case::removals,
         .step = std::nullopt,
         .chosen = node_id{6},
         .expected = {"node 6", "position (2, 2)", "in edges 6", "out edges none"}},
        {.name = "node_with_three_out_edges",
         .shown = inspected_case::removals,
         .step = std::nullopt,
         .chosen = node_id{0},
         .expected = {"node 0", "position (0, 0)", "in edges 2", "out edges 0, 6, 7"}},
        {.name = "node_beyond_the_result",
         .shown = inspected_case::removals,
         .step = std::nullopt,
         .chosen = node_id{7},
         .expected = {"node 7 not in this step"}},
        {.name = "node_negative",
         .shown = inspected_case::removals,
         .step = std::nullopt,
         .chosen = node_id{-1},
         .expected = {"node -1 not in this step"}},
        {.name = "node_not_yet_born_at_the_first_step",
         .shown = inspected_case::removals,
         .step = skeleton_solver_demo::snapshot_index{0},
         .chosen = node_id{6},
         .expected = {"node 6 not in this step"}},
        {.name = "node_held_at_the_first_step",
         .shown = inspected_case::removals,
         .step = skeleton_solver_demo::snapshot_index{0},
         .chosen = node_id{5},
         .expected = {"node 5", "position (1, 2)", "in edges 4", "out edges 5"}},
        {.name = "node_of_a_refusal_is_not_in_the_step",
         .shown = inspected_case::refused,
         .step = std::nullopt,
         .chosen = node_id{0},
         .expected = {"node 0 not in this step"}},
        {.name = "node_with_no_outcome_is_not_in_the_step",
         .shown = inspected_case::unsolved,
         .step = std::nullopt,
         .chosen = node_id{0},
         .expected = {"node 0 not in this step"}},
        {.name = "edge_interior",
         .shown = inspected_case::removals,
         .step = std::nullopt,
         .chosen = edge_id{6},
         .expected = {"edge 6", "source 0", "target 6", "basis (1, 1)", "clockwise parent 0", "widdershins parent 2",
                      "culled no", "max offset 0.25"}},
        {.name = "edge_culled_without_a_target",
         .shown = inspected_case::removals,
         .step = std::nullopt,
         .chosen = edge_id{7},
         .expected = {"edge 7", "source 0", "target none", "basis (0.5, 0)", "clockwise parent 6",
                      "widdershins parent 6", "culled yes", "max offset none"}},
        {.name = "edge_exterior_has_its_weight",
         .shown = inspected_case::removals,
         .step = std::nullopt,
         .chosen = edge_id{1},
         .expected = {"edge 1", "source 1", "target 2", "basis (0, -1)", "weight 3"}},
        {.name = "edge_beyond_the_result",
         .shown = inspected_case::removals,
         .step = std::nullopt,
         .chosen = edge_id{8},
         .expected = {"edge 8 not in this step"}},
        {.name = "edge_not_yet_born_at_the_first_step",
         .shown = inspected_case::removals,
         .step = skeleton_solver_demo::snapshot_index{0},
         .chosen = edge_id{6},
         .expected = {"edge 6 not in this step"}},
        {.name = "edge_of_a_refusal_is_not_in_the_step",
         .shown = inspected_case::refused,
         .step = std::nullopt,
         .chosen = edge_id{0},
         .expected = {"edge 0 not in this step"}},
    };
}

std::vector<std::string> make_nothing_selected_lines(std::string complete, std::string nodes, std::string edges)
{
    return {"normalisation centre (2, 2)",
            "normalisation to unit 0.25",
            "normalisation from unit 4",
            "normalisation degenerate extent no",
            std::move(complete),
            std::move(nodes),
            std::move(edges)};
}
}
