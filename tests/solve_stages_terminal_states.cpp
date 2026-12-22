#include "solve_stages_terminal_states.h"

#include "solve_stages_checks.h"
#include "solve_stages_ladder_states.h"
#include "solve_stages_link_states.h"
#include "solver_state.h"
#include "step_failure.h"
#include "terminal_cases.h"
#include "wavefront_link_types.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::clockwise_parent_id;
using skeleton_solver::edge_id;
using skeleton_solver::node_id;
using skeleton_solver::vector2;
using skeleton_solver::widdershins_parent_id;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::step_failure_kind;
using skeleton_solver::detail::wavefront_links;

[[nodiscard]] std::optional<step_failure_kind> run_terminal(solver_state& state, std::vector<edge_id> const& ids);
[[nodiscard]] bool is_member(std::vector<int> const& members, int id);
void check_failure(std::optional<step_failure_kind> actual, std::optional<step_failure_kind> expected);
void check_targets(solver_state const& state, terminal_expectation const& expected);
void check_nodes(solver_state const& state, solver_state const& before, terminal_expectation const& expected);
void check_old_nodes(solver_state const& state, solver_state const& before, terminal_expectation const& expected);
void check_added_nodes(solver_state const& state, std::size_t old_count, terminal_expectation const& expected);
[[nodiscard]] std::vector<int> find_expected_in_edges(solver_state const& before, terminal_expectation const& expected,
                                                      std::size_t node);
void check_culled(solver_state const& state, terminal_expectation const& expected);
void check_closing(solver_state const& state, terminal_row const& row);

solver_state make_terminal_state(terminal_setup const& setup)
{
    solver_state state = make_ladder_state(setup.scene);
    for (turned_wall const& turned : setup.turned)
    {
        state.graph.edges[static_cast<std::size_t>(turned.wall)].basis = turned.basis;
    }
    for (auto slot = static_cast<std::size_t>(state.graph.num_exterior_nodes); slot < state.graph.edges.size(); ++slot)
    {
        auto const source = static_cast<std::size_t>(state.graph.edges[slot].source.value);
        state.graph.nodes[source].out_edges.value.push_back(edge_id{static_cast<int>(slot)});
        set_clockwise_edge(state, edge_id{static_cast<int>(slot)}, edge_id{0});
    }
    return state;
}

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

terminal_setup make_completion_setup()
{
    return terminal_setup{
        .scene = {.hand_nodes = {point(0.5, 0), point(1, 2), point(3, 3)},
                  .bisectors = {make_parallel_parented(node_id{4}, point(0, 1)),
                                make_parented_bisector(node_id{5}, point(0, -1), clockwise_parent_id{edge_id{0}},
                                                       widdershins_parent_id{edge_id{1}}),
                                make_parented_bisector(node_id{6}, point(1, 0), clockwise_parent_id{edge_id{3}},
                                                       widdershins_parent_id{edge_id{1}})}},
        .turned = {}};
}

hand_bisector make_right_bisector(node_id source, vector2 basis)
{
    return make_parented_bisector(source, basis, clockwise_parent_id{edge_id{2}}, widdershins_parent_id{edge_id{0}});
}

void check_terminal_row(terminal_row const& row)
{
    solver_state state = row.state;
    std::vector<edge_id> const ids = make_edge_ids(row.ids);
    check_failure(run_terminal(state, ids), row.expected.failure);
    check_targets(state, row.expected);
    check_nodes(state, row.state, row.expected);
    check_culled(state, row.expected);
    check_closing(state, row);
    expect_coaxial_completions(state, row.expected.diagnostics);
}

std::optional<step_failure_kind> run_terminal(solver_state& state, std::vector<edge_id> const& ids)
{
    if (ids.size() == 2)
    {
        return skeleton_solver::detail::handle_pair(state, std::array<edge_id, 2>{ids[0], ids[1]});
    }
    return skeleton_solver::detail::handle_triangle(state, std::array<edge_id, 3>{ids[0], ids[1], ids[2]});
}

bool is_member(std::vector<int> const& members, int id)
{
    return std::ranges::find(members, id) != members.end();
}

void check_failure(std::optional<step_failure_kind> actual, std::optional<step_failure_kind> expected)
{
    ASSERT_EQ(actual.has_value(), expected.has_value());
    if (actual.has_value() && expected.has_value())
    {
        expect_failure_kind(*actual, *expected);
    }
}

void check_targets(solver_state const& state, terminal_expectation const& expected)
{
    auto const first = static_cast<std::size_t>(state.graph.num_exterior_nodes);
    ASSERT_EQ(state.graph.edges.size(), first + expected.targets.size());
    for (std::size_t index = 0; index < expected.targets.size(); ++index)
    {
        EXPECT_EQ(state.graph.edges[first + index].target, expected.targets[index])
            << "target of edge " << first + index;
    }
}

void check_nodes(solver_state const& state, solver_state const& before, terminal_expectation const& expected)
{
    ASSERT_EQ(state.graph.nodes.size(), before.graph.nodes.size() + expected.added.size());
    check_old_nodes(state, before, expected);
    check_added_nodes(state, before.graph.nodes.size(), expected);
}

void check_old_nodes(solver_state const& state, solver_state const& before, terminal_expectation const& expected)
{
    for (std::size_t index = 0; index < before.graph.nodes.size(); ++index)
    {
        EXPECT_EQ(list_ids(state.graph.nodes[index].in_edges.value), find_expected_in_edges(before, expected, index))
            << "in-edges of node " << index;
    }
}

std::vector<int> find_expected_in_edges(solver_state const& before, terminal_expectation const& expected,
                                        std::size_t node)
{
    for (node_in_edges const& changed : expected.changed)
    {
        if (changed.node == static_cast<int>(node))
        {
            return changed.in_edges;
        }
    }
    return list_ids(before.graph.nodes[node].in_edges.value);
}

void check_added_nodes(solver_state const& state, std::size_t old_count, terminal_expectation const& expected)
{
    for (std::size_t index = 0; index < expected.added.size(); ++index)
    {
        skeleton_solver::node const& added = state.graph.nodes[old_count + index];
        expect_same_vector(added.position, expected.added[index].position, "position");
        EXPECT_EQ(list_ids(added.in_edges.value), expected.added[index].in_edges) << "in-edges of added node " << index;
    }
}

void check_culled(solver_state const& state, terminal_expectation const& expected)
{
    for (skeleton_solver::interior_edge const& edge : state.graph.interior_edges)
    {
        bool const is_culled = std::ranges::find(expected.culled, edge.edge_id) != expected.culled.end();
        EXPECT_EQ(edge.culled, is_culled) << "culled edge " << edge.edge_id.value;
    }
}

void check_closing(solver_state const& state, terminal_row const& row)
{
    auto const first = static_cast<std::size_t>(state.graph.num_exterior_nodes);
    for (std::size_t slot = first; slot < state.graph.edges.size(); ++slot)
    {
        bool const is_closed = row.expected.is_closed && is_member(row.ids, static_cast<int>(slot));
        EXPECT_EQ(static_cast<bool>(state.accepted[slot]), is_closed) << "acceptance of edge " << slot;
        // A retired bisector has no link; one the step left keeps the row's.
        wavefront_links const expected = is_closed ? wavefront_links{} : row.state.wavefront[slot];
        expect_link_numbers(state.wavefront[slot], clockwise_number{number_link(expected.clockwise.value)},
                            widdershins_number{number_link(expected.widdershins.value)}, std::to_string(slot));
    }
}
}
