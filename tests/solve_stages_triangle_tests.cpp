#include "solve_stages_checks.h"
#include "solve_stages_ladder_states.h"
#include "solve_stages_rows.h"
#include "solve_stages_terminal_states.h"
#include "step_failure.h"
#include "test_registry.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <array>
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
    int clockwise{};
    int widdershins{};
};

[[nodiscard]] hand_bisector make_walled_bisector(node_id source, vector2 basis, wall_pair parents);
[[nodiscard]] terminal_setup make_diverging_setup(std::array<wall_pair, 3> parents, std::vector<turned_wall> turned);
[[nodiscard]] terminal_row make_refused_row(std::string name, terminal_setup setup);

hand_bisector make_walled_bisector(node_id source, vector2 basis, wall_pair parents)
{
    return make_parented_bisector(source, basis, clockwise_parent_id{edge_id{parents.clockwise}},
                                  widdershins_parent_id{edge_id{parents.widdershins}});
}

// Three rays leaving one centre, (1, 1), from beyond it: every pairing diverges and no closure or completion exists.
terminal_setup make_diverging_setup(std::array<wall_pair, 3> parents, std::vector<turned_wall> turned)
{
    return terminal_setup{.scene = {.hand_nodes = {point(1.2, 1), point(1, 1.2), point(0.8, 0.8)},
                                    .bisectors = {make_walled_bisector(node_id{4}, point(1, 0), parents[0]),
                                                  make_walled_bisector(node_id{5}, point(0, 1), parents[1]),
                                                  make_walled_bisector(node_id{6}, point(-1, -1), parents[2])}},
                          .turned = std::move(turned)};
}

// The solve refuses and the rays leave nothing for the rest: no triangle event, nothing changed.
terminal_row make_refused_row(std::string name, terminal_setup setup)
{
    return terminal_row{.name = std::move(name),
                        .state = make_terminal_state(setup),
                        .kind = terminal_kind::triangle,
                        .ids = {4, 5, 6},
                        .expected = {.failure = step_failure_kind::no_triangle_event,
                                     .targets = {-1, -1, -1},
                                     .added = {},
                                     .changed = {},
                                     .culled = {},
                                     .diagnostics = 0,
                                     .is_closed = false,
                                     .tolerance = 0}};
}

void add_triangle_rows()
{
    vector2 const up = point(0, 1);
    wall_pair const walls_0_2{.clockwise = 0, .widdershins = 2};
    wall_pair const walls_1_0{.clockwise = 1, .widdershins = 0};
    wall_pair const walls_2_1{.clockwise = 2, .widdershins = 1};
    wall_pair const walls_0_1{.clockwise = 0, .widdershins = 1};
    wall_pair const walls_3_1{.clockwise = 3, .widdershins = 1};
    wall_pair const walls_1_3{.clockwise = 1, .widdershins = 3};
    wall_pair const walls_3_0{.clockwise = 3, .widdershins = 0};
    std::array<wall_pair, 3> const three_parents{walls_0_2, walls_1_0, walls_2_1};
    std::vector<terminal_row> const rows{
        {.name = "three_lines_meet_at_one_point_and_all_terminate_there",
         .state = make_terminal_state(make_diverging_setup(three_parents, {})),
         .kind = terminal_kind::triangle,
         .ids = {4, 5, 6},
         .expected = {.failure = std::nullopt,
                      .targets = {7, 7, 7},
                      .added = {{.position = point(1, 1), .in_edges = {4, 5, 6}}},
                      .changed = {},
                      .culled = {},
                      .diagnostics = 0,
                      .is_closed = true,
                      .tolerance = 0}},
        // Only the last pairing, (0, 2), has an event: the bisector 6 source lies ahead of 4's on one line.
        {.name = "the_last_pairing_alone_terminates_all_three_at_its_point",
         .state = make_terminal_state(
             {.scene = {.hand_nodes = {point(1, 1), point(1.7, 1.5), point(1, 2)},
                        .bisectors = {make_parallel_parented(node_id{4}, up), make_parallel_parented(node_id{5}, up),
                                      make_parallel_parented(node_id{6}, up)}},
              .turned = {}}),
         .kind = terminal_kind::triangle,
         .ids = {4, 5, 6},
         .expected = {.failure = std::nullopt,
                      .targets = {6, 6, 6},
                      .added = {},
                      .changed = {{.node = 6, .in_edges = {4, 5, 6}}},
                      .culled = {},
                      .diagnostics = 0,
                      .is_closed = true,
                      .tolerance = 0}},
        // Bisectors 4 and 5 meet at (2, 1) at time 2, in both of their orderings; 6 diverges from them both. The
        // position is within rounding of it, as the pair's collision is.
        {.name = "the_best_pairing_event_terminates_all_three_at_its_point",
         .state = make_terminal_state({.scene = {.hand_nodes = {point(0, 1), point(2, 0.5), point(3, 3)},
                                                 .bisectors = {make_parallel_parented(node_id{4}, point(1, 0)),
                                                               make_parallel_parented(node_id{5}, up),
                                                               make_parallel_parented(node_id{6}, point(1, 0))}},
                                       .turned = {}}),
         .kind = terminal_kind::triangle,
         .ids = {4, 5, 6},
         .expected = {.failure = std::nullopt,
                      .targets = {7, 7, 7},
                      .added = {{.position = point(2, 1), .in_edges = {4, 5, 6}}},
                      .changed = {},
                      .culled = {},
                      .diagnostics = 0,
                      .is_closed = true,
                      .tolerance = 1e-12}},
        // Parallel and parallel, and 4 and 5 opposed half a unit apart: no pairing meets, the wall 1 and wall 3 parents
        // keep the closure away, and the completion of 4 with 5 is priced head-on at the midpoint of their separation
        // along 4's ray, sqrt(4.25) / 2 from (0.5, 0), where the rates cancel. The position is within rounding of it.
        {.name = "completion_is_priced_head_on_and_all_three_terminate_at_the_midpoint",
         .state =
             make_terminal_state({.scene = {.hand_nodes = {point(0.5, 0), point(1, 2), point(3, 3)},
                                            .bisectors = {make_walled_bisector(node_id{4}, up, walls_0_2),
                                                          make_walled_bisector(node_id{5}, point(0, -1), walls_0_1),
                                                          make_walled_bisector(node_id{6}, point(1, 0), walls_3_1)}},
                                  .turned = {}}),
         .kind = terminal_kind::triangle,
         .ids = {4, 5, 6},
         .expected = {.failure = std::nullopt,
                      .targets = {7, 7, 7},
                      .added = {{.position = point(0.5, 1.0307764064044151), .in_edges = {4, 5, 6}}},
                      .changed = {},
                      .culled = {},
                      .diagnostics = 1,
                      .is_closed = true,
                      .tolerance = 1e-12}},
        {.name = "parallel_rays_close_on_the_ladder_at_the_leading_source",
         .state = make_terminal_state(
             {.scene = {.hand_nodes = {point(0.5, 0), point(1, 1), point(1.5, 2)},
                        .bisectors = {make_parallel_parented(node_id{4}, up), make_parallel_parented(node_id{5}, up),
                                      make_parallel_parented(node_id{6}, up)}},
              .turned = {}}),
         .kind = terminal_kind::triangle,
         .ids = {4, 5, 6},
         .expected = {.failure = std::nullopt,
                      .targets = {6, 6, 6},
                      .added = {},
                      .changed = {{.node = 6, .in_edges = {4, 5, 6}}},
                      .culled = {6},
                      .diagnostics = 0,
                      .is_closed = true,
                      .tolerance = 0}},
        make_refused_row("two_distinct_parents_refuse_the_solve",
                         make_diverging_setup({walls_0_2, walls_0_2, walls_0_2}, {})),
        make_refused_row("four_distinct_parents_refuse_the_solve",
                         make_diverging_setup({walls_0_2, walls_1_3, walls_0_2}, {})),
        // Walls 0 and 2 run the same way: their two rows are equal and the determinant is exactly zero.
        make_refused_row("singular_determinant_refuses_the_solve",
                         make_diverging_setup(three_parents, {{.wall = 2, .basis = up}})),
        // Walls 1 and 3 turned about: the lines meet at the offset -1, with the normals pointing outward.
        make_refused_row("negative_offset_refuses_the_solve",
                         make_diverging_setup({walls_0_1, walls_3_0, walls_1_3}, {{.wall = 1, .basis = point(-1, 0)},
                                                                                  {.wall = 3, .basis = point(1, 0)}}))};
    for (terminal_row const& row : rows)
    {
        add_test("skeleton.solve_stages.triangle." + row.name, [row] { check_terminal_row(row); });
    }
}
}
