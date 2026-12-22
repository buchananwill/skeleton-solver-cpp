#include "solve_stages_checks.h"
#include "solve_stages_ladder_states.h"
#include "solve_stages_pricing_states.h"
#include "solve_stages_rows.h"
#include "solve_stages_terminal_states.h"
#include "solver_state.h"
#include "step_failure.h"
#include "test_registry.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <optional>
#include <vector>

// What handle_pair does where no collision is found at once (events 73, 74): the degenerate closure, the reverse
// ordering, the ladder and the failures. Every pair is on the square unless said, and none of its snaps is taken but
// where a row says so.
namespace skeleton_solver_tests::detail
{
using skeleton_solver::clockwise_parent_id;
using skeleton_solver::edge_id;
using skeleton_solver::node_id;
using skeleton_solver::vector2;
using skeleton_solver::widdershins_parent_id;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_failure_kind;

[[nodiscard]] solver_state make_broken_split_state();

// The strip's pair 4 and 6 fails in pricing; a node on 6's ray takes its snap first.
solver_state make_broken_split_state()
{
    solver_state state = make_broken_double_strike_state();
    add_hand_node(state.graph, point(7, 3));
    return state;
}

void add_pair_ladder_rows()
{
    double const lane = make_ladder_state({.hand_nodes = {}, .bisectors = {}}).tolerances.lane.value;
    vector2 const up = point(0, 1);
    vector2 const down = point(0, -1);
    // The leading source is `lane / 2` off the trailing one's ray: no snap reaches it, and the coaxial test does.
    vector2 const lateral_leader = point(1 + lane / 2, 2);
    std::vector<terminal_row> const rows{
        // Node 5 is dated 0.5 by bisector 4, so bisector 6 is not snapped to it, and arrives there at 1.5: the moment
        // bisector 5 was born.
        {.name = "no_collision_closes_on_the_degenerate_closure",
         .state = make_terminal_state(
             {.scene = {.hand_nodes = {point(1.5, 1), point(1.5, 2)},
                        .bisectors = {make_right_bisector(node_id{5}, down), make_parallel_parented(node_id{5}, up),
                                      make_parallel_parented(node_id{4}, up)}},
              .turned = {}}),
         .kind = terminal_kind::pair,
         .ids = {5, 6},
         .expected = {.failure = std::nullopt,
                      .targets = {-1, 5, 5},
                      .added = {},
                      .changed = {{.node = 5, .in_edges = {5, 6}}},
                      .culled = {5},
                      .diagnostics = 0,
                      .is_closed = true,
                      .tolerance = 0}},
        // The first pair meets nothing from the leader's side, and the reverse ordering finds the trailer's co-linear
        // event: the pair closes on the first source, which leads.
        {.name = "reverse_ordering_closes_on_the_leading_first_source",
         .state = make_terminal_state(
             {.scene = {.hand_nodes = {point(1, 1), lateral_leader},
                        .bisectors = {make_parallel_parented(node_id{5}, up), make_parallel_parented(node_id{4}, up)}},
              .turned = {}}),
         .kind = terminal_kind::pair,
         .ids = {4, 5},
         .expected = {.failure = std::nullopt,
                      .targets = {5, 5},
                      .added = {},
                      .changed = {{.node = 5, .in_edges = {4, 5}}},
                      .culled = {4},
                      .diagnostics = 0,
                      .is_closed = true,
                      .tolerance = 0}},
        {.name = "co_linear_event_closes_on_the_leading_second_source",
         .state = make_terminal_state(
             {.scene = {.hand_nodes = {point(1, 1), lateral_leader},
                        .bisectors = {make_parallel_parented(node_id{4}, up), make_parallel_parented(node_id{5}, up)}},
              .turned = {}}),
         .kind = terminal_kind::pair,
         .ids = {4, 5},
         .expected = {.failure = std::nullopt,
                      .targets = {5, 5},
                      .added = {},
                      .changed = {{.node = 5, .in_edges = {4, 5}}},
                      .culled = {5},
                      .diagnostics = 0,
                      .is_closed = true,
                      .tolerance = 0}},
        {.name = "parallel_pair_closes_on_the_ladder_at_the_leading_source",
         .state = make_terminal_state(
             {.scene = {.hand_nodes = {point(0.5, 0), point(1, 1)},
                        .bisectors = {make_parallel_parented(node_id{4}, up), make_parallel_parented(node_id{5}, up)}},
              .turned = {}}),
         .kind = terminal_kind::pair,
         .ids = {4, 5},
         .expected = {.failure = std::nullopt,
                      .targets = {5, 5},
                      .added = {},
                      .changed = {{.node = 5, .in_edges = {4, 5}}},
                      .culled = {5},
                      .diagnostics = 0,
                      .is_closed = true,
                      .tolerance = 0}},
        // Opposed rays half a unit apart are no head-on pair, and the third wall's parent keeps the closure from
        // them: the ladder completes the pair, cross-wired.
        {.name = "completion_is_cross_wired_and_priced_nowhere",
         .state = make_terminal_state(
             {.scene = {.hand_nodes = {point(0.5, 0), point(1, 2)},
                        .bisectors = {make_parallel_parented(node_id{4}, up),
                                      make_parented_bisector(node_id{5}, down, clockwise_parent_id{edge_id{0}},
                                                             widdershins_parent_id{edge_id{1}})}},
              .turned = {}}),
         .kind = terminal_kind::pair,
         .ids = {4, 5},
         .expected = {.failure = std::nullopt,
                      .targets = {5, 4},
                      .added = {},
                      .changed = {{.node = 4, .in_edges = {5}}, {.node = 5, .in_edges = {4}}},
                      .culled = {},
                      .diagnostics = 1,
                      .is_closed = true,
                      .tolerance = 0}},
        // Bisector 5 snaps to node 6 ahead of it, and nothing else terminates the pair: the snap stays.
        {.name = "no_pair_event_keeps_the_snap",
         .state = make_terminal_state({.scene = {.hand_nodes = {point(1, 1), point(1, 2), point(1, 3)},
                                                 .bisectors = {make_parallel_parented(node_id{4}, point(1, 0)),
                                                               make_parallel_parented(node_id{5}, up)}},
                                       .turned = {}}),
         .kind = terminal_kind::pair,
         .ids = {4, 5},
         .expected = {.failure = step_failure_kind::no_pair_event,
                      .targets = {-1, 6},
                      .added = {},
                      .changed = {{.node = 6, .in_edges = {5}}},
                      .culled = {},
                      .diagnostics = 0,
                      .is_closed = false,
                      .tolerance = 0}},
        // The pricing fails on a broken link of wall 1, after bisector 6 snapped to node 4.
        {.name = "pricing_failure_keeps_the_snap",
         .state = make_broken_split_state(),
         .kind = terminal_kind::pair,
         .ids = {4, 6},
         .expected = {.failure = step_failure_kind::broken_wavefront_link,
                      .targets = {-1, -1, 4, -1},
                      .added = {},
                      .changed = {{.node = 4, .in_edges = {6}}},
                      .culled = {},
                      .diagnostics = 0,
                      .is_closed = false,
                      .tolerance = 0}}};
    for (terminal_row const& row : rows)
    {
        add_test("skeleton.solve_stages.pair.ladder." + row.name, [row] { check_terminal_row(row); });
    }
}
}
