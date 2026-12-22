#include "solve_stages_birth_states.h"

#include "edge_queries.h"
#include "layer_births.h"
#include "layer_links.h"
#include "solve_stages_checks.h"
#include "solve_stages_layer_link_states.h"
#include "solve_stages_link_states.h"
#include "solver_state.h"
#include "step_failure.h"
#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <iterator>
#include <optional>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::edge_id;
using skeleton_solver::detail::birth_token;
using skeleton_solver::detail::layer_births;
using skeleton_solver::detail::layer_links;
using skeleton_solver::detail::solver_state;

hand_birth make_square_corner_birth(birth_corner_number corner, birth_source_number source, clockwise_number clockwise,
                                    widdershins_number widdershins)
{
    return hand_birth{.clockwise_parent = clockwise_parent_number{corner.value},
                      .widdershins_parent = widdershins_parent_number{(corner.value + 3) % 4},
                      .clockwise = clockwise,
                      .widdershins = widdershins,
                      .source = source.value};
}

hand_birth make_square_corner_birth(birth_corner_number corner, clockwise_number clockwise,
                                    widdershins_number widdershins)
{
    return make_square_corner_birth(corner, birth_source_number{corner.value}, clockwise, widdershins);
}

hand_birth make_birth_beside_bisector(birth_corner_number corner, beside_member_number member)
{
    return make_square_corner_birth(corner, clockwise_number{member.value}, widdershins_number{member.value});
}

void link_ring_of_two(solver_state& state, beside_member_number member, int token)
{
    set_links(state, edge_id{member.value}, clockwise_number{to_token_number(token)},
              widdershins_number{to_token_number(token)});
}

std::optional<layer_births> bear_listed_births(solver_state& state, layer_links& layer, std::vector<int> const& members,
                                               token_lists const& borne)
{
    std::vector<std::vector<birth_token>> borne_tokens;
    for (std::vector<int> const& event_births : borne)
    {
        std::vector<birth_token>& tokens = borne_tokens.emplace_back();
        std::ranges::transform(event_births, std::back_inserter(tokens),
                               [](int number) { return birth_token{number}; });
    }
    skeleton_solver::detail::step_result<layer_births> const result =
        skeleton_solver::detail::bear_births(state, layer, make_edge_ids(members), borne_tokens);
    if (!std::holds_alternative<layer_births>(result))
    {
        fail_wrong_alternative("a failure where births were expected");
        return std::nullopt;
    }
    return std::get<layer_births>(result);
}

void expect_births(std::optional<layer_births> const& births, std::vector<int> const& outgoing,
                   std::vector<int> const& partitions)
{
    if (!births.has_value())
    {
        return;
    }
    EXPECT_EQ(list_ids(births->outgoing), outgoing);
    EXPECT_EQ(list_ids(births->partitions.value), partitions);
}

int read_clockwise_parent(solver_state const& state, edge_id id)
{
    return skeleton_solver::detail::get_interior_edge(state.graph, id).clockwise_parent.value.value;
}
}
