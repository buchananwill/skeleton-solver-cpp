#include "solve_stages_checks.h"
#include "solve_stages_ladder_states.h"
#include "solve_stages_rows.h"
#include "solve_stages_terminal_states.h"
#include "test_registry.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/vector2.h>

#include <optional>
#include <string>
#include <utility>
#include <vector>

// The snap pre-pass of handle_pair (events 72). Every row leaves the pair on a shared source, bisectors 4 and 5 at node
// 4 = (1, 1), so that the pair ends on the same termination whether a snap was taken or refused: a snap shows in the
// in-edges of the node it went to, which the termination leaves, and in no target.
namespace skeleton_solver_tests::detail
{
using skeleton_solver::node_id;
using skeleton_solver::vector2;

[[nodiscard]] std::vector<node_in_edges> make_terminated_in_edges(std::vector<node_in_edges> snapped);
[[nodiscard]] terminal_row make_snap_row(std::string name, std::vector<vector2> const& nodes, vector2 basis,
                                         std::vector<node_in_edges> snapped);
[[nodiscard]] terminal_row make_dated_snap_row(std::string name, vector2 basis, std::vector<node_in_edges> snapped);

// The shared source takes both edges whatever a snap did; `snapped` are the nodes a snap left an in-edge on.
std::vector<node_in_edges> make_terminated_in_edges(std::vector<node_in_edges> snapped)
{
    snapped.insert(snapped.begin(), node_in_edges{.node = 4, .in_edges = {4, 5}});
    return snapped;
}

// The first bisector leaves the shared source along `basis`, the second straight up.
terminal_row make_snap_row(std::string name, std::vector<vector2> const& nodes, vector2 basis,
                           std::vector<node_in_edges> snapped)
{
    std::vector<vector2> hand_nodes{point(1, 1)};
    hand_nodes.insert(hand_nodes.end(), nodes.begin(), nodes.end());
    return terminal_row{
        .name = std::move(name),
        .state = make_terminal_state({.scene = {.hand_nodes = hand_nodes,
                                                .bisectors = {make_parallel_parented(node_id{4}, basis),
                                                              make_parallel_parented(node_id{4}, point(0, 1))}},
                                      .turned = {}}),
        .ids = {4, 5},
        .expected = {.failure = std::nullopt,
                     .targets = {node_id{4}, node_id{4}},
                     .added = {},
                     .changed = make_terminated_in_edges(std::move(snapped)),
                     .culled = {},
                     .diagnostics = 0,
                     .is_closed = true}};
}

// Node 5 at (1.5, 1) is dated by a third bisector born there, which a snap must arrive with.
terminal_row make_dated_snap_row(std::string name, vector2 basis, std::vector<node_in_edges> snapped)
{
    return terminal_row{
        .name = std::move(name),
        .state = make_terminal_state({.scene = {.hand_nodes = {point(1, 1), point(1.5, 1)},
                                                .bisectors = {make_parallel_parented(node_id{4}, basis),
                                                              make_parallel_parented(node_id{4}, point(0, 1)),
                                                              make_parallel_parented(node_id{5}, point(0, 1))}},
                                      .turned = {}}),
        .ids = {4, 5},
        .expected = {.failure = std::nullopt,
                     .targets = {node_id{4}, node_id{4}, std::nullopt},
                     .added = {},
                     .changed = make_terminated_in_edges(std::move(snapped)),
                     .culled = {},
                     .diagnostics = 0,
                     .is_closed = true}};
}

// snaps_to_a_node_on_the_ray, nearest_node_wins, first_of_equal_distances_wins and
// dated_node_at_the_same_moment_is_snapped keep upstream's phantom in-edge: ISSUE-snap-phantom-in-edge.
void add_pair_snap_rows()
{
    vector2 const right = point(1, 0);
    std::vector<terminal_row> const rows{
        make_snap_row("no_node_on_either_ray_leaves_every_node_alone", {}, right, {}),
        make_snap_row("snaps_to_a_node_on_the_ray", {point(1.5, 1)}, right, {{.node = 5, .in_edges = {4}}}),
        make_snap_row("nearest_node_wins", {point(1.8, 1), point(1.5, 1)}, right, {{.node = 6, .in_edges = {4}}}),
        make_snap_row("first_of_equal_distances_wins", {point(1.5, 1), point(1.5, 1)}, right,
                      {{.node = 5, .in_edges = {4}}}),
        make_snap_row("node_behind_the_ray_is_refused", {point(0.5, 1)}, right, {}),
        make_snap_row("node_off_the_ray_is_refused", {point(1.5, 1.5)}, right, {}),
        make_snap_row("node_at_zero_distance_is_skipped", {point(1, 1)}, right, {}),
        make_snap_row("snap_before_the_birth_is_refused", {point(0.5, 1)}, point(-1, 0), {}),
        make_snap_row("exterior_node_is_dated_zero_and_refused", {}, point(1, 1), {}),
        make_dated_snap_row("dated_node_at_the_same_moment_is_snapped", right, {{.node = 5, .in_edges = {4}}}),
        make_dated_snap_row("dated_node_at_another_moment_is_refused", point(2, 0), {}),
        // The first bisector reaches node 6 before its birth, the second node 5 at another moment than its date.
        {.name = "one_refuses_before_birth_and_the_other_a_dated_node",
         .state = make_terminal_state({.scene = {.hand_nodes = {point(1, 1), point(1.5, 1), point(0.5, 1)},
                                                 .bisectors = {make_parallel_parented(node_id{4}, point(-1, 0)),
                                                               make_parallel_parented(node_id{4}, point(2, 0)),
                                                               make_parallel_parented(node_id{5}, point(0, 1))}},
                                       .turned = {}}),
         .ids = {4, 5},
         .expected = {.failure = std::nullopt,
                      .targets = {node_id{4}, node_id{4}, std::nullopt},
                      .added = {},
                      .changed = make_terminated_in_edges({}),
                      .culled = {},
                      .diagnostics = 0,
                      .is_closed = true}}};
    for (terminal_row const& row : rows)
    {
        add_test("skeleton.solve_stages.pair.snap." + row.name, [row] { check_terminal_row(row); });
    }
}
}
