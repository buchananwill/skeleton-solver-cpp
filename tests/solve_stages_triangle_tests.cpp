#include "solve_stages_checks.h"
#include "solve_stages_ladder_states.h"
#include "solve_stages_pricing_states.h"
#include "solve_stages_rows.h"
#include "solve_stages_terminal_states.h"
#include "step_failure.h"
#include "test_registry.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

// handle_triangle (events 76, 81): the three-line solve and what follows it where it refuses. Bisectors 4, 5 and 6 on
// the square, none of them snapped.
namespace skeleton_solver_tests::detail
{
using skeleton_solver::clockwise_parent_id;
using skeleton_solver::edge_id;
using skeleton_solver::node_id;
using skeleton_solver::vector2;
using skeleton_solver::widdershins_parent_id;
using skeleton_solver::detail::step_failure_kind;

struct wall_pair
{
    clockwise_parent_id clockwise;
    widdershins_parent_id widdershins;
};

[[nodiscard]] terminal_setup make_diverging_setup(std::array<wall_pair, 3> parents, std::vector<turned_wall> turned);
[[nodiscard]] terminal_row make_failed_row(std::string name, terminal_setup setup, step_failure_kind failure);
[[nodiscard]] terminal_row make_tie_row(std::string name, std::vector<int> ids);

// Three rays leaving one centre, (1, 1), from beyond it: every pairing diverges and no closure or completion exists.
terminal_setup make_diverging_setup(std::array<wall_pair, 3> parents, std::vector<turned_wall> turned)
{
    std::array<vector2, 3> const bases{point(1, 0), point(0, 1), point(-1, -1)};
    std::vector<hand_bisector> bisectors;
    for (std::size_t index = 0; index < bases.size(); ++index)
    {
        bisectors.push_back(make_parented_bisector(node_id{static_cast<int>(index) + 4}, bases[index],
                                                   parents[index].clockwise, parents[index].widdershins));
    }
    return terminal_setup{
        .scene = {.hand_nodes = {point(1.2, 1), point(1, 1.2), point(0.8, 0.8)}, .bisectors = std::move(bisectors)},
        .turned = std::move(turned)};
}

// The step fails with nothing changed.
terminal_row make_failed_row(std::string name, terminal_setup setup, step_failure_kind failure)
{
    return terminal_row{.name = std::move(name),
                        .state = make_terminal_state(setup),
                        .ids = {4, 5, 6},
                        .expected = {.failure = failure,
                                     .targets = {std::nullopt, std::nullopt, std::nullopt},
                                     .added = {},
                                     .changed = {},
                                     .culled = {},
                                     .diagnostics = 0,
                                     .is_closed = false}};
}

// Two horizontal rays cross one vertical ray from (1, 0), whose arrival is 1 wherever it is met: the events at
// (1, 0.5) and at (1, 1.5) arrive together to the bit, and the pairing tried first gives (1, 0.5).
terminal_row make_tie_row(std::string name, std::vector<int> ids)
{
    return terminal_row{
        .name = std::move(name),
        .state = make_terminal_state({.scene = {.hand_nodes = {point(0, 0.5), point(1, 0), point(0, 1.5)},
                                                .bisectors = {make_parallel_parented(node_id{4}, point(1, 0)),
                                                              make_parallel_parented(node_id{5}, point(0, 1)),
                                                              make_parallel_parented(node_id{6}, point(1, 0))}},
                                      .turned = {}}),
        .ids = std::move(ids),
        .expected = {.failure = std::nullopt,
                     .targets = {node_id{7}, node_id{7}, node_id{7}},
                     .added = {{.position = point(1, 0.5), .in_edges = {4, 5, 6}}},
                     .changed = {},
                     .culled = {},
                     .diagnostics = 0,
                     .is_closed = true}};
}

void add_triangle_rows()
{
    vector2 const up = point(0, 1);
    step_failure_kind const refused = step_failure_kind::no_triangle_event;
    clockwise_parent_id const clockwise_0{edge_id{0}};
    clockwise_parent_id const clockwise_1{edge_id{1}};
    clockwise_parent_id const clockwise_2{edge_id{2}};
    clockwise_parent_id const clockwise_3{edge_id{3}};
    widdershins_parent_id const widdershins_0{edge_id{0}};
    widdershins_parent_id const widdershins_1{edge_id{1}};
    widdershins_parent_id const widdershins_2{edge_id{2}};
    widdershins_parent_id const widdershins_3{edge_id{3}};
    wall_pair const walls_0_2{.clockwise = clockwise_0, .widdershins = widdershins_2};
    wall_pair const walls_1_0{.clockwise = clockwise_1, .widdershins = widdershins_0};
    wall_pair const walls_2_1{.clockwise = clockwise_2, .widdershins = widdershins_1};
    wall_pair const walls_0_1{.clockwise = clockwise_0, .widdershins = widdershins_1};
    wall_pair const walls_3_1{.clockwise = clockwise_3, .widdershins = widdershins_1};
    wall_pair const walls_1_3{.clockwise = clockwise_1, .widdershins = widdershins_3};
    wall_pair const walls_3_0{.clockwise = clockwise_3, .widdershins = widdershins_0};
    std::array<wall_pair, 3> const three_parents{walls_0_2, walls_1_0, walls_2_1};
    std::vector<terminal_row> const rows{
        {.name = "three_lines_meet_at_one_point_and_all_terminate_there",
         .state = make_terminal_state(make_diverging_setup(three_parents, {})),
         .ids = {4, 5, 6},
         .expected = {.failure = std::nullopt,
                      .targets = {node_id{7}, node_id{7}, node_id{7}},
                      .added = {{.position = point(1, 1), .in_edges = {4, 5, 6}}},
                      .changed = {},
                      .culled = {},
                      .diagnostics = 0,
                      .is_closed = true}},
        // Only the last pairing, (0, 2), has an event: the bisector 6 source lies ahead of 4's on one line.
        {.name = "the_last_pairing_alone_terminates_all_three_at_its_point",
         .state = make_terminal_state(
             {.scene = {.hand_nodes = {point(1, 1), point(1.7, 1.5), point(1, 2)},
                        .bisectors = {make_parallel_parented(node_id{4}, up), make_parallel_parented(node_id{5}, up),
                                      make_parallel_parented(node_id{6}, up)}},
              .turned = {}}),
         .ids = {4, 5, 6},
         .expected = {.failure = std::nullopt,
                      .targets = {node_id{6}, node_id{6}, node_id{6}},
                      .added = {},
                      .changed = {{.node = 6, .in_edges = {4, 5, 6}}},
                      .culled = {},
                      .diagnostics = 0,
                      .is_closed = true}},
        // Bisectors 4 and 5 meet at (2, 1) at time 2, in both of their orderings; 6 diverges from them both.
        {.name = "the_best_pairing_event_terminates_all_three_at_its_point",
         .state = make_terminal_state({.scene = {.hand_nodes = {point(0, 1), point(2, 0.5), point(3, 3)},
                                                 .bisectors = {make_parallel_parented(node_id{4}, point(1, 0)),
                                                               make_parallel_parented(node_id{5}, up),
                                                               make_parallel_parented(node_id{6}, point(1, 0))}},
                                       .turned = {}}),
         .ids = {4, 5, 6},
         .expected = {.failure = std::nullopt,
                      .targets = {node_id{7}, node_id{7}, node_id{7}},
                      .added = {{.position = point(2, 1), .in_edges = {4, 5, 6}}},
                      .changed = {},
                      .culled = {},
                      .diagnostics = 0,
                      .is_closed = true}},
        // Parallel and parallel, and 4 and 5 opposed half a unit apart: no pairing meets, the wall 1 and wall 3 parents
        // keep the closure away, and the completion of 4 with 5 is priced head-on at the midpoint of their separation
        // along 4's ray, sqrt(4.25) / 2 from (0.5, 0), where the rates cancel. The bits are the TypeScript's at
        // 6ae0121.
        {.name = "completion_is_priced_head_on_and_all_three_terminate_at_the_midpoint",
         .state = make_terminal_state(
             {.scene = {.hand_nodes = {point(0.5, 0), point(1, 2), point(3, 3)},
                        .bisectors = {make_parented_bisector(node_id{4}, up, walls_0_2.clockwise,
                                                             walls_0_2.widdershins),
                                      make_parented_bisector(node_id{5}, point(0, -1), walls_0_1.clockwise,
                                                             walls_0_1.widdershins),
                                      make_parented_bisector(node_id{6}, point(1, 0), walls_3_1.clockwise,
                                                             walls_3_1.widdershins)}},
              .turned = {}}),
         .ids = {4, 5, 6},
         .expected = {.failure = std::nullopt,
                      .targets = {node_id{7}, node_id{7}, node_id{7}},
                      .added = {{.position = point(0.5, 1.0307764064044151), .in_edges = {4, 5, 6}}},
                      .changed = {},
                      .culled = {},
                      .diagnostics = 1,
                      .is_closed = true}},
        {.name = "parallel_rays_close_on_the_ladder_at_the_leading_source",
         .state = make_terminal_state(
             {.scene = {.hand_nodes = {point(0.5, 0), point(1, 1), point(1.5, 2)},
                        .bisectors = {make_parallel_parented(node_id{4}, up), make_parallel_parented(node_id{5}, up),
                                      make_parallel_parented(node_id{6}, up)}},
              .turned = {}}),
         .ids = {4, 5, 6},
         .expected = {.failure = std::nullopt,
                      .targets = {node_id{6}, node_id{6}, node_id{6}},
                      .added = {},
                      .changed = {{.node = 6, .in_edges = {4, 5, 6}}},
                      .culled = {edge_id{6}},
                      .diagnostics = 0,
                      .is_closed = true}},
        make_tie_row("the_first_pairing_wins_an_exact_tie", {4, 5, 6}),
        make_tie_row("the_second_pairing_wins_an_exact_tie_with_the_third", {6, 4, 5}),
        make_failed_row("two_distinct_parents_refuse_the_solve",
                        make_diverging_setup({walls_0_2, walls_0_2, walls_0_2}, {}), refused),
        make_failed_row("four_distinct_parents_refuse_the_solve",
                        make_diverging_setup({walls_0_2, walls_1_3, walls_0_2}, {}), refused),
        // Walls 0 and 2 run the same way: their two rows are equal and the determinant is exactly zero.
        make_failed_row("singular_determinant_refuses_the_solve",
                        make_diverging_setup(three_parents, {{.wall = 2, .basis = up}}), refused),
        // Walls 1 and 3 turned about: the lines meet at the offset -1, with the normals pointing outward.
        make_failed_row("negative_offset_refuses_the_solve",
                        make_diverging_setup({walls_0_1, walls_3_0, walls_1_3},
                                             {{.wall = 1, .basis = point(-1, 0)}, {.wall = 3, .basis = point(1, 0)}}),
                        refused),
        // A NaN determinant is within no bound, so the solve answers, with a position no node can take.
        make_failed_row("a_nan_wall_basis_solves_to_a_point_that_is_refused",
                        make_diverging_setup(three_parents, {{.wall = 0, .basis = point(not_a_number, not_a_number)}}),
                        step_failure_kind::non_finite_node),
        // Four parents refuse the solve, and the first pairing is the strip's pair over a broken link.
        {.name = "pricing_failure_is_returned",
         .state = make_broken_double_strike_state(),
         .ids = {4, 6, 5},
         .expected = {.failure = step_failure_kind::broken_wavefront_link,
                      .targets = {std::nullopt, std::nullopt, std::nullopt, std::nullopt},
                      .added = {},
                      .changed = {},
                      .culled = {},
                      .diagnostics = 0,
                      .is_closed = false}}};
    for (terminal_row const& row : rows)
    {
        add_test("skeleton.solve_stages.triangle." + row.name, [row] { check_terminal_row(row); });
    }
}
}
