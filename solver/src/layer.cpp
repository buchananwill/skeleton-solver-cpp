#include "fp_guard.h"

#include "layer.h"

#include "collision.h"
#include "collision_event.h"
#include "layer_births.h"
#include "layer_children.h"
#include "layer_events.h"
#include "layer_links.h"
#include "layer_refusals.h"
#include "layer_resolution.h"
#include "ring_children.h"
#include "several_rings.h"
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
[[nodiscard]] step_result<std::optional<collision_event>>
climb_ladder_for_layer(solver_state& state, std::span<edge_id const> members, std::span<wavefront_ring const> rings);
[[nodiscard]] std::optional<step_failure_kind> refuse_unsettled_layer(solver_state const& state,
                                                                      std::span<wavefront_ring const> rings,
                                                                      std::span<collision_event const> events,
                                                                      layer_merges const& merges);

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
        step_result<std::optional<collision_event>> const climbed = climb_ladder_for_layer(state, input.members, rings);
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
    // Asked on several rings alone, as upstream asks it: on one ring a pairwise split can still meet a third front, and
    // refusing it there would change single-loop bits.
    if (has_several_rings(rings))
    {
        std::optional<step_failure_kind> const refusal = refuse_unsettled_layer(state, rings, events, merges);
        if (refusal.has_value())
        {
            return *refusal;
        }
    }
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
    if (has_several_rings(rings))
    {
        return close_rings_into_children(state, input, events, std::get<layer_births>(births));
    }
    return find_children_of_one_ring(state, std::get<layer_births>(births));
}

// terminalLadderLayer: the completion event that becomes the layer, or none where a closure finished the step. A step
// of several rings never climbs, since its closures and completion would pair bisectors of different rings.
step_result<std::optional<collision_event>>
climb_ladder_for_layer(solver_state& state, std::span<edge_id const> members, std::span<wavefront_ring const> rings)
{
    if (has_several_rings(rings))
    {
        return step_failure_kind::no_event_across_rings;
    }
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

// refuseUnsettledLayer
std::optional<step_failure_kind> refuse_unsettled_layer(solver_state const& state,
                                                        std::span<wavefront_ring const> rings,
                                                        std::span<collision_event const> events,
                                                        layer_merges const& merges)
{
    return merges.has_value() ? find_whole_layer_refusal(*merges) : find_pairwise_layer_refusal(state, rings, events);
}
}

#include "fp_guard_end.h"
