#include "fp_guard.h"

#include "layer.h"

#include "collision.h"
#include "collision_event.h"
#include "layer_births.h"
#include "layer_children.h"
#include "layer_events.h"
#include "layer_links.h"
#include "layer_resolution.h"
#include "skeleton_solver/element_ids.h"
#include "solver_state.h"
#include "step_failure.h"
#include "step_input.h"
#include "terminal_ladder.h"
#include "wavefront_member.h"

#include <optional>
#include <span>
#include <variant>
#include <vector>

namespace skeleton_solver::detail
{
[[nodiscard]] step_result<std::optional<collision_event>> climb_ladder_for_layer(solver_state& state,
                                                                                 std::span<edge_id const> members);
[[nodiscard]] std::vector<step_input> find_layer_children(solver_state const& state, step_input const& input,
                                                          std::span<collision_event const> events,
                                                          layer_births const& births);

step_result<std::vector<step_input>> handle_layer(solver_state& state, step_input const& input,
                                                  std::span<wavefront_ring const> rings)
{
    layer_links layer;
    step_result<std::vector<collision_event>> const gathered = create_collisions(state, input.members);
    if (std::holds_alternative<step_failure_kind>(gathered))
    {
        return std::get<step_failure_kind>(gathered);
    }
    auto const& collisions = std::get<std::vector<collision_event>>(gathered);
    std::vector<collision_event> window = select_layer_window(collisions);
    // The ladder is for a step with no event: a window can be empty beside events, where no arrival compares.
    if (collisions.empty())
    {
        step_result<std::optional<collision_event>> const climbed = climb_ladder_for_layer(state, input.members);
        if (std::holds_alternative<step_failure_kind>(climbed))
        {
            return std::get<step_failure_kind>(climbed);
        }
        auto const& completion = std::get<std::optional<collision_event>>(climbed);
        if (!completion.has_value())
        {
            return std::vector<step_input>{};
        }
        window = {*completion};
    }
    step_result<layer_resolution> const resolved = resolve_layer_events(state, rings, window);
    if (std::holds_alternative<step_failure_kind>(resolved))
    {
        return std::get<step_failure_kind>(resolved);
    }
    auto const& [events, merges] = std::get<layer_resolution>(resolved);
    step_result<layer_borne> const borne =
        merges.has_value() ? resolve_whole(state, layer, events, *merges) : resolve_pairwise(state, layer, events);
    if (std::holds_alternative<step_failure_kind>(borne))
    {
        return std::get<step_failure_kind>(borne);
    }
    step_result<layer_births> const births = bear_births(state, layer, input.members, std::get<layer_borne>(borne));
    if (std::holds_alternative<step_failure_kind>(births))
    {
        return std::get<step_failure_kind>(births);
    }
    return find_layer_children(state, input, events, std::get<layer_births>(births));
}

// terminalLadderLayer: the completion event that becomes the layer, or none where a closure finished the step.
step_result<std::optional<collision_event>> climb_ladder_for_layer(solver_state& state,
                                                                   std::span<edge_id const> members)
{
    std::optional<terminal_rung> const rung = climb_terminal_ladder(state, members);
    if (!rung.has_value())
    {
        return step_failure_kind::no_layer_event;
    }
    if (std::holds_alternative<colliding_edges>(*rung))
    {
        return std::optional<collision_event>{price_head_on_pair(state, std::get<colliding_edges>(*rung))};
    }
    std::optional<step_failure_kind> const failure = apply_closure(state, members, std::get<closure_position>(*rung));
    if (failure.has_value())
    {
        return *failure;
    }
    // The layer holds no birth before its resolution, so upstream's settling of it here writes nothing.
    return std::optional<collision_event>{};
}

// The input and the final events are what node 8's children of several rings read.
std::vector<step_input> find_layer_children(solver_state const& state, step_input const&,
                                            std::span<collision_event const>, layer_births const& births)
{
    return find_children_of_one_ring(state, births);
}
}

#include "fp_guard_end.h"
