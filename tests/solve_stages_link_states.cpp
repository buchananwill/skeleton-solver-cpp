#include "solve_stages_link_states.h"

#include "edge_queries.h"
#include "solve_stages_checks.h"
#include "solver_state.h"
#include "wavefront_link_types.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::node_id;
using skeleton_solver::detail::birth_token;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::wavefront_member;

void expect_same_links(solver_state const& actual, solver_state const& expected);

void expect_same_graph_and_acceptance(solver_state const& actual, solver_state const& expected)
{
    expect_same_graph(actual.graph, expected.graph);
    EXPECT_EQ(actual.accepted, expected.accepted);
}

void expect_state_unchanged(solver_state const& state, solver_state const& before)
{
    expect_same_graph_and_acceptance(state, before);
    expect_same_links(state, before);
    EXPECT_EQ(state.diagnostics.size(), before.diagnostics.size());
}

void expect_same_links(solver_state const& actual, solver_state const& expected)
{
    ASSERT_EQ(actual.wavefront.size(), expected.wavefront.size());
    for (std::size_t slot = 0; slot < actual.wavefront.size(); ++slot)
    {
        skeleton_solver::detail::wavefront_links const& links = expected.wavefront[slot];
        expect_link_numbers(actual.wavefront[slot], clockwise_number{number_link(links.clockwise.value)},
                            widdershins_number{number_link(links.widdershins.value)}, std::to_string(slot));
    }
}

int to_token_number(int index)
{
    return -2 - index;
}

wavefront_member make_member(int number)
{
    if (number >= 0)
    {
        return wavefront_member{edge_id{number}};
    }
    return wavefront_member{birth_token{to_token_number(number)}};
}

std::optional<wavefront_member> make_link(int number)
{
    if (number == -1)
    {
        return std::nullopt;
    }
    return make_member(number);
}

int number_link(std::optional<wavefront_member> link)
{
    if (!link.has_value())
    {
        return -1;
    }
    if (std::holds_alternative<edge_id>(*link))
    {
        return std::get<edge_id>(*link).value;
    }
    return to_token_number(std::get<birth_token>(*link).value);
}

skeleton_solver::detail::wavefront_links make_wavefront_links(clockwise_number clockwise,
                                                              widdershins_number widdershins)
{
    return skeleton_solver::detail::wavefront_links{
        .clockwise = skeleton_solver::detail::clockwise_link{make_link(clockwise.value)},
        .widdershins = skeleton_solver::detail::widdershins_link{make_link(widdershins.value)}};
}

void expect_link_numbers(skeleton_solver::detail::wavefront_links const& links, clockwise_number clockwise,
                         widdershins_number widdershins, std::string const& holder)
{
    EXPECT_EQ(number_link(links.clockwise.value), clockwise.value) << "clockwise link of " << holder;
    EXPECT_EQ(number_link(links.widdershins.value), widdershins.value) << "widdershins link of " << holder;
}

void set_links(solver_state& state, edge_id id, clockwise_number clockwise, widdershins_number widdershins)
{
    state.wavefront[skeleton_solver::detail::to_slot(id)] = make_wavefront_links(clockwise, widdershins);
}

void expect_links(solver_state const& state, edge_id id, clockwise_number clockwise, widdershins_number widdershins)
{
    expect_link_numbers(state.wavefront[skeleton_solver::detail::to_slot(id)], clockwise, widdershins,
                        std::to_string(id.value));
}

void set_clockwise_edge(solver_state& state, edge_id id, edge_id target)
{
    state.wavefront[skeleton_solver::detail::to_slot(id)].clockwise =
        skeleton_solver::detail::clockwise_link{wavefront_member{target}};
}

void link_ring(solver_state& state, std::vector<int> const& ring)
{
    std::size_t const count = ring.size();
    for (std::size_t index = 0; index < count; ++index)
    {
        set_links(state, edge_id{ring[index]}, clockwise_number{ring[(index + 1) % count]},
                  widdershins_number{ring[(index + count - 1) % count]});
    }
}

void add_first_bisectors(solver_state& state, std::vector<int> const& previous_wall)
{
    for (std::size_t node = 0; node < previous_wall.size(); ++node)
    {
        add_hand_bisector(
            state,
            hand_bisector{.source = node_id{static_cast<int>(node)},
                          .clockwise_parent = skeleton_solver::clockwise_parent_id{edge_id{static_cast<int>(node)}},
                          .widdershins_parent = skeleton_solver::widdershins_parent_id{edge_id{previous_wall[node]}},
                          .basis = point(0.5, 0.5)});
    }
}

std::vector<int> make_square_previous_walls()
{
    return {3, 0, 1, 2};
}

solver_state make_unlinked_square_state()
{
    solver_state state = make_square_state_with_bisectors(0);
    add_first_bisectors(state, make_square_previous_walls());
    return state;
}

solver_state make_linked_square_state()
{
    solver_state state = make_unlinked_square_state();
    link_ring(state, {4, 5, 6, 7});
    return state;
}

solver_state make_unlinked_holed_state()
{
    solver_state state = skeleton_solver::detail::make_solver_state(make_holed_boundary());
    add_first_bisectors(state, {3, 0, 1, 2, 7, 4, 5, 6});
    return state;
}

solver_state make_linked_holed_state()
{
    solver_state state = make_unlinked_holed_state();
    link_ring(state, {8, 9, 10, 11});
    link_ring(state, {12, 13, 14, 15});
    return state;
}
}
