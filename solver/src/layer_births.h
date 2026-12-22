#pragma once

#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/strong_value.h"
#include "step_failure.h"
#include "wavefront_member.h"

#include <span>
#include <vector>

// algorithm-complex-cases.ts: bearBirths and selectPartitionEvents.
namespace skeleton_solver::detail
{
struct layer_links;
struct solver_state;

// The bisectors the partition events bore, in the order they were born.
using partition_birth_ids = strong_value<struct partition_birth_ids_tag, std::vector<edge_id>>;

struct layer_births
{
    std::vector<edge_id> outgoing; // the unaccepted members in input order, the partition births, the collapse births
    partition_birth_ids partitions;
};

// bearBirths: `borne` is each event's births, as the link writers returned their tokens, in the order the events were
// resolved: an event of more than one partitions, one of one collapses and one of none bears nothing. A ring of births
// all at one node is never born. A birth to bear that names no birth of the layer, or has a parent that lies in no
// loop, fails with `broken_wavefront_link` before any is borne. The layer is settled before the births return, and left
// as it stands where a birth fails with `accepted_parent`.
[[nodiscard]] step_result<layer_births> bear_births(solver_state& state, layer_links& layer,
                                                    std::span<edge_id const> members,
                                                    std::span<std::vector<birth_token> const> borne);
// The ids of `members` that are not accepted, in the order given.
[[nodiscard]] std::vector<edge_id> find_unaccepted(solver_state const& state, std::span<edge_id const> members);
}
