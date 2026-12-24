#include "fp_guard.h"

#include "layer_links.h"

#include "bisection.h"
#include "collision_event.h"
#include "edge_queries.h"
#include "exterior_graph.h"
#include "geometry_roles.h"
#include "layer_link_slots.h"
#include "merge_types.h"
#include "orbit.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/vector2.h"
#include "solver_state.h"
#include "step_failure.h"
#include "stored_links.h"
#include "vector_math.h"
#include "wavefront_link_types.h"
#include "wavefront_links.h"
#include "wavefront_member.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <iterator>
#include <map>
#include <optional>
#include <set>
#include <span>
#include <vector>

namespace skeleton_solver::detail
{
// A gap's two sides: the participants bracketing it, and the neighbours outside them as they were read.
struct gap_bracket
{
    last_arrival_id last_arrival;
    first_departure_id first_departure;
    wavefront_links outer; // the last arrival's clockwise neighbour, the first departure's widdershins neighbour
};

// One piece of a struck segment, `from` to `end`, that earlier splits of this layer have cut.
struct segment_piece
{
    wavefront_member from;
    clockwise_link end;
    std::optional<division>
        cut; // the cut that closes this piece; absent on the last, which runs on to the segment's end
};

// A strike's segment, as its event named it, and the point it is struck at; a split's and an on-wall cut's alike.
struct segment_strike
{
    wavefront_segment segment;
    vector2 position;
};

// Where a strike cuts, and the bracket the cut stands in.
struct cut_site
{
    gap_bracket gap;
    segment_piece struck;
    segment_strike strike;
};

[[nodiscard]] wavefront_links release_birth(layer_links& layer, birth_token token,
                                            std::optional<wavefront_member> replacement);
void point_neighbours_at(solver_state& state, layer_links& layer, wavefront_links outer,
                         std::optional<wavefront_member> member);
[[nodiscard]] birth_token link_pending_birth(solver_state& state, layer_links& layer, bisection born,
                                             wavefront_links outer);
[[nodiscard]] gap_bracket read_bracket(solver_state const& state, layer_links const& layer, last_arrival_id last,
                                       first_departure_id first);
void record_successors(layer_links& layer, gap_bracket bracket, birth_token clockwise_successor,
                       birth_token widdershins_successor);
[[nodiscard]] birth_token link_gap(solver_state& state, layer_links& layer, gap_bracket bracket, bisection born);
[[nodiscard]] std::array<birth_token, 2> cut_segment(solver_state& state, layer_links& layer, cut_site site,
                                                     std::array<bisection, 2> born);
[[nodiscard]] wavefront_member find_successor(solver_state const& state, std::map<int, birth_token> const& successors,
                                              edge_id id);
[[nodiscard]] std::optional<division> find_cut_before(layer_links const& layer, std::optional<wavefront_member> member);
[[nodiscard]] double measure_along_wall(solver_state const& state, exterior_id wall, segment_start from,
                                        segment_end to);
[[nodiscard]] std::optional<segment_piece>
find_holding_piece(solver_state const& state, std::span<segment_piece const> candidates, segment_strike strike);
[[nodiscard]] std::vector<segment_piece> collect_pieces(solver_state const& state, layer_links const& layer,
                                                        segment_strike strike);
[[nodiscard]] segment_piece choose_piece(solver_state const& state, std::span<segment_piece const> pieces,
                                         segment_strike strike, std::set<orbit_key> const& striker_ring);
[[nodiscard]] segment_piece find_struck_piece(solver_state const& state, layer_links const& layer,
                                              segment_strike strike, std::set<orbit_key> const& striker_ring);
[[nodiscard]] std::set<orbit_key> find_ring_through_gap(solver_state const& state, layer_links const& layer,
                                                        merge_gap gap);

step_result<birth_token> link_pair_collapse(solver_state& state, layer_links& layer, collapse_sides sides,
                                            bisection born)
{
    edge_id const widdershins = sides.widdershins.value;
    edge_id const clockwise = sides.clockwise.value;
    std::optional<wavefront_member> const clockwise_of_widdershins = read_neighbour(
        state, layer, neighbour_slot{.holder = wavefront_member{widdershins}, .side = ring_direction::clockwise});
    if (!is_link_to(clockwise_of_widdershins, clockwise))
    {
        return step_failure_kind::non_adjacent_collapse;
    }
    gap_bracket const gap = read_bracket(state, layer, last_arrival_id{clockwise}, first_departure_id{widdershins});
    retire_bisectors(state, std::array<edge_id, 2>{widdershins, clockwise});
    return link_gap(state, layer, gap, born);
}

std::array<birth_token, 2> link_vertex_to_vertex(solver_state& state, layer_links& layer, colliding_edges pair,
                                                 std::array<bisection, 2> born)
{
    edge_id const instigator = pair.instigator.value;
    edge_id const target = pair.target.value;
    gap_bracket const first_gap = read_bracket(state, layer, last_arrival_id{instigator}, first_departure_id{target});
    gap_bracket const second_gap = read_bracket(state, layer, last_arrival_id{target}, first_departure_id{instigator});
    retire_bisectors(state, std::array<edge_id, 2>{instigator, target});
    birth_token const first = link_gap(state, layer, first_gap, born[0]);
    birth_token const second = link_gap(state, layer, second_gap, born[1]);
    return {first, second};
}

std::array<birth_token, 2> link_split(solver_state& state, layer_links& layer, split_strike strike,
                                      std::array<bisection, 2> born)
{
    edge_id const instigator = strike.instigator.value;
    segment_strike const struck_at{.segment = strike.segment, .position = strike.position};
    std::set<orbit_key> const striker_ring = find_ring_through(state, layer, wavefront_member{instigator});
    segment_piece const struck = find_struck_piece(state, layer, struck_at, striker_ring);
    gap_bracket const gap = read_bracket(state, layer, last_arrival_id{instigator}, first_departure_id{instigator});
    retire_bisectors(state, std::array<edge_id, 1>{instigator});
    return cut_segment(state, layer, cut_site{.gap = gap, .struck = struck, .strike = struck_at}, born);
}

std::array<birth_token, 2> link_merge_gap_on_wall(solver_state& state, layer_links& layer, wall_cut cut,
                                                  std::array<bisection, 2> born)
{
    segment_strike const struck_at{.segment = cut.segment, .position = cut.position};
    std::set<orbit_key> const striker_ring = find_ring_through_gap(state, layer, cut.gap);
    segment_piece const struck = find_struck_piece(state, layer, struck_at, striker_ring);
    gap_bracket const gap = read_bracket(state, layer, cut.gap.last_arrival, cut.gap.first_departure);
    return cut_segment(state, layer, cut_site{.gap = gap, .struck = struck, .strike = struck_at}, born);
}

birth_token link_merge_gap(solver_state& state, layer_links& layer, merge_gap gap, bisection born)
{
    gap_bracket const bracket = read_bracket(state, layer, gap.last_arrival, gap.first_departure);
    return link_gap(state, layer, bracket, born);
}

void link_birth(solver_state& state, layer_links& layer, birth_token token, edge_id born)
{
    if (!is_pending_token(layer, token))
    {
        return;
    }
    std::optional<wavefront_member> const born_member{wavefront_member{born}};
    wavefront_links const links = release_birth(layer, token, born_member);
    if (has_stored_slot(state, born))
    {
        store_links(state, born, links);
    }
    point_neighbours_at(state, layer, links, born_member);
}

void settle_layer(solver_state& state, layer_links& layer)
{
    for (std::size_t slot = 0; slot < layer.births.size(); ++slot)
    {
        birth_token const token = to_birth_token(slot);
        if (!is_pending_token(layer, token))
        {
            continue;
        }
        wavefront_links const links = release_birth(layer, token, std::nullopt);
        write_neighbour(state, layer,
                        neighbour_slot{.holder = links.widdershins.value, .side = ring_direction::clockwise},
                        links.clockwise.value);
        write_neighbour(state, layer,
                        neighbour_slot{.holder = links.clockwise.value, .side = ring_direction::widdershins},
                        links.widdershins.value);
    }
    layer.births.clear();
    layer.clockwise_successors.value.clear();
    layer.widdershins_successors.value.clear();
    layer.divisions.clear();
}

// A birth leaves the pending ones with its links, a link to itself replaced by `replacement`.
wavefront_links release_birth(layer_links& layer, birth_token token, std::optional<wavefront_member> replacement)
{
    pending_birth& birth = layer.births[to_birth_slot(token)];
    birth.is_pending = false;
    std::optional<wavefront_member> const self{wavefront_member{token}};
    auto const substitute = [self, replacement](std::optional<wavefront_member> link) {
        return link == self ? replacement : link;
    };
    return wavefront_links{.clockwise = clockwise_link{substitute(birth.links.clockwise.value)},
                           .widdershins = widdershins_link{substitute(birth.links.widdershins.value)}};
}

void point_neighbours_at(solver_state& state, layer_links& layer, wavefront_links outer,
                         std::optional<wavefront_member> member)
{
    write_neighbour(state, layer, neighbour_slot{.holder = outer.widdershins.value, .side = ring_direction::clockwise},
                    member);
    write_neighbour(state, layer, neighbour_slot{.holder = outer.clockwise.value, .side = ring_direction::widdershins},
                    member);
}

birth_token link_pending_birth(solver_state& state, layer_links& layer, bisection born, wavefront_links outer)
{
    birth_token const token = to_birth_token(layer.births.size());
    layer.births.push_back(pending_birth{.born = born, .links = outer, .is_pending = true});
    point_neighbours_at(state, layer, outer, wavefront_member{token});
    return token;
}

// bracketOf: the outer neighbours as the layer has them now.
gap_bracket read_bracket(solver_state const& state, layer_links const& layer, last_arrival_id last,
                         first_departure_id first)
{
    return gap_bracket{
        .last_arrival = last,
        .first_departure = first,
        .outer = wavefront_links{
            .clockwise = clockwise_link{read_neighbour(
                state, layer,
                neighbour_slot{.holder = wavefront_member{last.value}, .side = ring_direction::clockwise})},
            .widdershins = widdershins_link{read_neighbour(
                state, layer,
                neighbour_slot{.holder = wavefront_member{first.value}, .side = ring_direction::widdershins})}}};
}

void record_successors(layer_links& layer, gap_bracket bracket, birth_token clockwise_successor,
                       birth_token widdershins_successor)
{
    layer.clockwise_successors.value.insert_or_assign(bracket.last_arrival.value.value, clockwise_successor);
    layer.widdershins_successors.value.insert_or_assign(bracket.first_departure.value.value, widdershins_successor);
}

// linkGap: the bisector stands between the bracket's outer neighbours, the successor on both of its sides.
birth_token link_gap(solver_state& state, layer_links& layer, gap_bracket bracket, bisection born)
{
    birth_token const token = link_pending_birth(state, layer, born, bracket.outer);
    record_successors(layer, bracket, token, token);
    return token;
}

// cutSegment
std::array<birth_token, 2> cut_segment(solver_state& state, layer_links& layer, cut_site site,
                                       std::array<bisection, 2> born)
{
    wavefront_links const before_links{.clockwise = site.gap.outer.clockwise,
                                       .widdershins = widdershins_link{site.struck.from}};
    birth_token const before = link_pending_birth(state, layer, born[0], before_links);
    wavefront_links const after_links{.clockwise = site.struck.end, .widdershins = site.gap.outer.widdershins};
    birth_token const after = link_pending_birth(state, layer, born[1], after_links);
    record_successors(layer, site.gap, before, after);
    layer.divisions.insert_or_assign(
        before.value, division{.wall = site.strike.segment.wall, .position = site.strike.position, .after = after});
    return {before, after};
}

// successorOn: a bisector that nothing in this layer replaced stands for itself.
wavefront_member find_successor(solver_state const& state, std::map<int, birth_token> const& successors, edge_id id)
{
    auto const found = successors.find(id.value);
    bool const is_replaced = is_accepted(state, id) && found != successors.end();
    return is_replaced ? wavefront_member{found->second} : wavefront_member{id};
}

std::optional<division> find_cut_before(layer_links const& layer, std::optional<wavefront_member> member)
{
    std::optional<birth_token> const held = member.has_value() ? find_held_token(*member) : std::nullopt;
    if (!held.has_value())
    {
        return std::nullopt;
    }
    auto const found = layer.divisions.find(held->value);
    return found == layer.divisions.end() ? std::nullopt : std::optional<division>{found->second};
}

// alongEdge
double measure_along_wall(solver_state const& state, exterior_id wall, segment_start from, segment_end to)
{
    vector2 const basis = get_edge(state.graph, to_edge_id(wall)).basis;
    return dot(subtract(to.value, from.value), basis);
}

std::optional<segment_piece> find_holding_piece(solver_state const& state, std::span<segment_piece const> candidates,
                                                segment_strike strike)
{
    for (segment_piece const& candidate : candidates)
    {
        bool const is_held = !candidate.cut.has_value()
                             || measure_along_wall(state, strike.segment.wall, segment_start{candidate.cut->position},
                                                   segment_end{strike.position})
                                    < 0;
        if (is_held)
        {
            return candidate;
        }
    }
    return std::nullopt;
}

// The walk of cuts passes each cut this layer records at most once, which a sound walk does and a cycle of broken links
// does not (DIFF-71).
std::vector<segment_piece> collect_pieces(solver_state const& state, layer_links const& layer, segment_strike strike)
{
    wavefront_member piece_from = find_successor(state, layer.clockwise_successors.value, strike.segment.from.value);
    std::optional<wavefront_member> const to_link{
        find_successor(state, layer.widdershins_successors.value, strike.segment.to.value)};
    std::vector<segment_piece> pieces;
    std::optional<wavefront_member> end =
        read_neighbour(state, layer, neighbour_slot{.holder = piece_from, .side = ring_direction::clockwise});
    for (std::size_t hops = 0; hops < layer.divisions.size() && end != to_link; ++hops)
    {
        std::optional<division> const cut = find_cut_before(layer, end);
        if (!cut.has_value() || cut->wall != strike.segment.wall)
        {
            break;
        }
        pieces.push_back(segment_piece{.from = piece_from, .end = clockwise_link{end}, .cut = cut});
        piece_from = wavefront_member{cut->after};
        end = read_neighbour(state, layer, neighbour_slot{.holder = piece_from, .side = ring_direction::clockwise});
    }
    pieces.push_back(segment_piece{.from = piece_from, .end = clockwise_link{to_link}, .cut = std::nullopt});
    return pieces;
}

segment_piece choose_piece(solver_state const& state, std::span<segment_piece const> pieces, segment_strike strike,
                           std::set<orbit_key> const& striker_ring)
{
    std::vector<segment_piece> on_ring;
    std::ranges::copy_if(pieces, std::back_inserter(on_ring), [&striker_ring](segment_piece const& piece) {
        return striker_ring.contains(make_orbit_key(piece.from));
    });
    if (on_ring.size() == 1)
    {
        return on_ring.front();
    }
    std::optional<segment_piece> const held_on_ring = find_holding_piece(state, on_ring, strike);
    if (held_on_ring.has_value())
    {
        return *held_on_ring;
    }
    return find_holding_piece(state, pieces, strike).value_or(pieces.back());
}

// struckPiece
segment_piece find_struck_piece(solver_state const& state, layer_links const& layer, segment_strike strike,
                                std::set<orbit_key> const& striker_ring)
{
    return choose_piece(state, collect_pieces(state, layer, strike), strike, striker_ring);
}

std::set<orbit_key> find_ring_through_gap(solver_state const& state, layer_links const& layer, merge_gap gap)
{
    std::set<orbit_key> ring = find_ring_through(state, layer, wavefront_member{gap.last_arrival.value});
    std::set<orbit_key> const departure_ring =
        find_ring_through(state, layer, wavefront_member{gap.first_departure.value});
    ring.insert(departure_ring.begin(), departure_ring.end());
    return ring;
}
}

#include "fp_guard_end.h"
