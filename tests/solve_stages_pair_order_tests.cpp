#include "solve_stages_checks.h"
#include "solve_stages_ladder_states.h"
#include "solve_stages_rows.h"
#include "solve_stages_terminal_states.h"
#include "test_registry.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/vector2.h>

#include <optional>
#include <vector>

// The first steps of handle_pair after the snaps (events 73): the pair that snaps whole, the head-on and shared-source
// terminations, and the collision. Every pair is bisectors 4 and 5 on the square.
namespace skeleton_solver_tests::detail
{
using skeleton_solver::node_id;
using skeleton_solver::vector2;

void add_pair_order_rows()
{
    vector2 const right = point(1, 0);
    vector2 const left = point(-1, 0);
    vector2 const up = point(0, 1);
    std::vector<terminal_row> const rows{
        {.name = "both_edges_snap_to_one_node_and_close",
         .state = make_terminal_state({.scene = {.hand_nodes = {point(1, 1)},
                                                 .bisectors = {make_parallel_parented(node_id{0}, point(0.5, 0.5)),
                                                               make_right_bisector(node_id{3}, point(-0.5, 0.5))}},
                                       .turned = {}}),
         .kind = terminal_kind::pair,
         .ids = {4, 5},
         .expected = {.failure = std::nullopt,
                      .targets = {4, 4},
                      .added = {},
                      .changed = {{.node = 4, .in_edges = {4, 5}}},
                      .culled = {},
                      .diagnostics = 0,
                      .is_closed = true,
                      .tolerance = 0}},
        // Each reaches the other's source at 2, a node dated 0 by the bisector born there: no snap, and a head-on pair.
        {.name = "head_on_pair_is_cross_wired",
         .state = make_terminal_state({.scene = {.hand_nodes = {point(0, 1), point(2, 1)},
                                                 .bisectors = {make_parallel_parented(node_id{4}, right),
                                                               make_right_bisector(node_id{5}, left)}},
                                       .turned = {}}),
         .kind = terminal_kind::pair,
         .ids = {4, 5},
         .expected = {.failure = std::nullopt,
                      .targets = {5, 4},
                      .added = {},
                      .changed = {{.node = 4, .in_edges = {5}}, {.node = 5, .in_edges = {4}}},
                      .culled = {},
                      .diagnostics = 0,
                      .is_closed = true,
                      .tolerance = 0}},
        // Bisector 4 snaps to node 6 ahead of it and bisector 5 refuses every node, arriving before its birth. The
        // cross-wiring then retargets 4, and node 6 keeps the in-edge of the snap.
        {.name = "head_on_pair_keeps_the_snap_made_before_it",
         .state = make_terminal_state({.scene = {.hand_nodes = {point(0, 1), point(2, 1), point(1, 1)},
                                                 .bisectors = {make_parallel_parented(node_id{4}, right),
                                                               make_parallel_parented(node_id{5}, left)}},
                                       .turned = {}}),
         .kind = terminal_kind::pair,
         .ids = {4, 5},
         .expected = {.failure = std::nullopt,
                      .targets = {5, 4},
                      .added = {},
                      .changed = {{.node = 4, .in_edges = {5}},
                                  {.node = 5, .in_edges = {4}},
                                  {.node = 6, .in_edges = {4}}},
                      .culled = {},
                      .diagnostics = 0,
                      .is_closed = true,
                      .tolerance = 0}},
        {.name = "identical_source_terminates_at_the_shared_source",
         .state = make_terminal_state({.scene = {.hand_nodes = {point(1, 1)},
                                                 .bisectors = {make_parallel_parented(node_id{4}, right),
                                                               make_parallel_parented(node_id{4}, up)}},
                                       .turned = {}}),
         .kind = terminal_kind::pair,
         .ids = {4, 5},
         .expected = {.failure = std::nullopt,
                      .targets = {4, 4},
                      .added = {},
                      .changed = {{.node = 4, .in_edges = {4, 5}}},
                      .culled = {},
                      .diagnostics = 0,
                      .is_closed = true,
                      .tolerance = 0}},
        // Two nodes at one point: the pair ends on the lower, which a node at that point finds first.
        {.name = "identical_source_at_two_nodes_ends_on_the_lower",
         .state = make_terminal_state({.scene = {.hand_nodes = {point(1, 1), point(1, 1)},
                                                 .bisectors = {make_parallel_parented(node_id{4}, right),
                                                               make_parallel_parented(node_id{5}, up)}},
                                       .turned = {}}),
         .kind = terminal_kind::pair,
         .ids = {4, 5},
         .expected = {.failure = std::nullopt,
                      .targets = {4, 4},
                      .added = {},
                      .changed = {{.node = 4, .in_edges = {4, 5}}},
                      .culled = {},
                      .diagnostics = 0,
                      .is_closed = true,
                      .tolerance = 0}},
        // The rays meet at (2, 1), 2 along the first and 0.5 along the second, both arriving at time 2. The position is
        // the first ray's distance through a normalised separation, so it is within rounding and not to the bit.
        {.name = "converging_pair_terminates_both_at_the_collision",
         .state = make_terminal_state({.scene = {.hand_nodes = {point(0, 1), point(2, 0.5)},
                                                 .bisectors = {make_parallel_parented(node_id{4}, right),
                                                               make_parallel_parented(node_id{5}, up)}},
                                       .turned = {}}),
         .kind = terminal_kind::pair,
         .ids = {4, 5},
         .expected = {.failure = std::nullopt,
                      .targets = {6, 6},
                      .added = {{.position = point(2, 1), .in_edges = {4, 5}}},
                      .changed = {},
                      .culled = {},
                      .diagnostics = 0,
                      .is_closed = true,
                      .tolerance = 1e-12}}};
    for (terminal_row const& row : rows)
    {
        add_test("skeleton.solve_stages.pair.order." + row.name, [row] { check_terminal_row(row); });
    }
}
}
