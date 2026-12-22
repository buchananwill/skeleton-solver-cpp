#pragma once

#include "arrival.h"
#include "geometry_roles.h"
#include "skeleton_solver/element_ids.h"

#include <optional>

// collision-helpers.ts, the arrival vocabulary.
namespace skeleton_solver
{
struct graph;

namespace detail
{
enum class arrival_order { earlier, same, later }; // compareArrivals' -1, 0, 1

[[nodiscard]] double get_time(arrival read);                                   // timeOf
[[nodiscard]] double get_source_offset(graph const& solved, edge_id bisector); // sourceOffsetDistance
// arrivalOf, on the bisector's own ray
[[nodiscard]] arrival make_arrival(graph const& solved, edge_id bisector, ray_distance along);
[[nodiscard]] arrival make_birth_arrival(graph const& solved, edge_id bisector); // birthArrivalOf
// make_arrival, absent where it precedes the birth by the held window or more.
[[nodiscard]] std::optional<arrival> find_arrival_since_birth(graph const& solved, edge_id bisector,
                                                              ray_distance along);
[[nodiscard]] std::optional<arrival> find_node_birth_arrival(graph const& solved, node_id dated); // nodeBirthArrival
[[nodiscard]] arrival get_later_arrival(arrival first, arrival second);                           // laterArrival
[[nodiscard]] arrival_order compare_arrivals(arrival first, arrival second, simultaneity_window_length window);
[[nodiscard]] bool do_arrivals_share_moment(arrival first, arrival second);    // arrivalsShareMoment
[[nodiscard]] arrival_order compare_by_arrival(arrival first, arrival second); // byArrival
}
}
