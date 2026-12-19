#include "solve_stages_link_states.h"

#include "solve_stages_checks.h"
#include "solver_state.h"
#include "wavefront_link_types.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>

#include <cstddef>
#include <optional>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::node_id;
using skeleton_solver::detail::birth_token;
using skeleton_solver::detail::solver_state;
using skeleton_solver::detail::wavefront_member;

wavefront_member make_member(int number)
{
    if (number >= 0)
    {
        return wavefront_member{edge_id{number}};
    }
    return wavefront_member{birth_token{-2 - number}};
}

std::optional<wavefront_member> make_link(int number)
{
    if (number == -1)
    {
        return std::nullopt;
    }
    return make_member(number);
}

int number_link(std::optional<wavefront_member> const& link)
{
    if (!link.has_value())
    {
        return -1;
    }
    if (std::holds_alternative<edge_id>(*link))
    {
        return std::get<edge_id>(*link).value;
    }
    return -2 - std::get<birth_token>(*link).value;
}

void set_links(solver_state& state, int id, int clockwise, int widdershins)
{
    skeleton_solver::detail::wavefront_links& slot = state.wavefront[static_cast<std::size_t>(id)];
    slot = skeleton_solver::detail::wavefront_links{
        .clockwise = skeleton_solver::detail::clockwise_link{make_link(clockwise)},
        .widdershins = skeleton_solver::detail::widdershins_link{make_link(widdershins)}};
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

solver_state make_linked_square_state()
{
    solver_state state = skeleton_solver::detail::make_solver_state(make_square_boundary());
    add_first_bisectors(state, {3, 0, 1, 2});
    set_links(state, 4, 5, 7);
    set_links(state, 5, 6, 4);
    set_links(state, 6, 7, 5);
    set_links(state, 7, 4, 6);
    return state;
}

solver_state make_linked_holed_state()
{
    solver_state state = skeleton_solver::detail::make_solver_state(make_holed_boundary());
    add_first_bisectors(state, {3, 0, 1, 2, 7, 4, 5, 6});
    set_links(state, 8, 9, 11);
    set_links(state, 9, 10, 8);
    set_links(state, 10, 11, 9);
    set_links(state, 11, 8, 10);
    set_links(state, 12, 13, 15);
    set_links(state, 13, 14, 12);
    set_links(state, 14, 15, 13);
    set_links(state, 15, 12, 14);
    return state;
}
}
