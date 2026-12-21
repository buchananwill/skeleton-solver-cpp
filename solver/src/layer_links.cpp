#include "fp_guard.h"

#include "layer_links.h"

#include "bisection.h"
#include "collision_event.h"
#include "edge_queries.h"
#include "geometry_roles.h"
#include "layer_link_slots.h"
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

#include <array>
#include <cstddef>
#include <map>
#include <optional>
#include <set>
#include <span>
#include <variant>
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
    exterior_id wall;
    vector2 position;
};

[[nodiscard]] birth_token link_pending_birth(solver_state& state, layer_links& layer, bisection born,
                                             wavefront_links outer);
[[nodiscard]] gap_bracket read_bracket(solver_state const& state, layer_links const& layer, last_arrival_id last,
                                       first_departure_id first);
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
[[nodiscard]] segment_piece find_struck_piece(solver_state const& state, layer_links const& layer,
                                              segment_strike strike, std::set<orbit_key> const& striker_ring);

step_result<birth_token> link_pair_collapse(solver_state& state, layer_links& layer, collapse_sides sides,
                                            bisection born)
{
    edge_id const widdershins = sides.widdershins.value;
    edge_id const clockwise = sides.clockwise.value;
    std::optional<wavefront_member> const clockwise_of_widdershins =
        read_neighbour(state, layer, clockwise_slot_of(wavefront_member{widdershins}));
    if (!is_link_to(clockwise_of_widdershins, clockwise))
    {
        return step_failure_kind::non_adjacent_collapse;
    }
    gap_bracket const gap = read_bracket(state, layer, last_arrival_id{clockwise}, first_departure_id{widdershins});
    std::array<edge_id, 2> const participants{widdershins, clockwise};
    retire_bisectors(state, participants);
    return link_gap(state, layer, gap, born);
}

std::array<birth_token, 2> link_vertex_to_vertex(solver_state& state, layer_links& layer, colliding_edges pair,
                                                 std::array<bisection, 2> born)
{
    edge_id const instigator = pair.instigator.value;
    edge_id const target = pair.target.value;
    gap_bracket const first_gap = read_bracket(state, layer, last_arrival_id{instigator}, first_departure_id{target});
    gap_bracket const second_gap = read_bracket(state, layer, last_arrival_id{target}, first_departure_id{instigator});
    std::array<edge_id, 2> const participants{instigator, target};
    retire_bisectors(state, participants);
    birth_token const first = link_gap(state, layer, first_gap, born[0]);
    birth_token const second = link_gap(state, layer, second_gap, born[1]);
    return {first, second};
}

std::array<birth_token, 2> link_split(solver_state& state, layer_links& layer, split_strike strike,
                                      std::array<bisection, 2> born)
{
    edge_id const instigator = strike.instigator.value;
    std::set<orbit_key> const striker_ring = find_ring_through(state, layer, wavefront_member{instigator});
    segment_piece const struck = find_struck_piece(
        state, layer, segment_strike{.segment = strike.segment, .position = strike.position}, striker_ring);
    gap_bracket const gap = read_bracket(state, layer, last_arrival_id{instigator}, first_departure_id{instigator});
    std::array<edge_id, 1> const participants{instigator};
    retire_bisectors(state, participants);
    return cut_segment(state, layer,
                       cut_site{.gap = gap, .struck = struck, .wall = strike.segment.wall, .position = strike.position},
                       born);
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
    pending_birth& birth = layer.births[to_birth_slot(token)];
    wavefront_links const links = birth.links;
    birth.is_pending = false;
    std::optional<wavefront_member> const self{wavefront_member{token}};
    std::optional<wavefront_member> const born_member{wavefront_member{born}};
    std::optional<wavefront_member> const clockwise =
        links.clockwise.value == self ? born_member : links.clockwise.value;
    std::optional<wavefront_member> const widdershins =
        links.widdershins.value == self ? born_member : links.widdershins.value;
    store_links(state, born,
                wavefront_links{.clockwise = clockwise_link{clockwise}, .widdershins = widdershins_link{widdershins}});
    write_neighbour(state, layer, clockwise_slot_of(widdershins), born_member);
    write_neighbour(state, layer, widdershins_slot_of(clockwise), born_member);
}

void settle_layer(solver_state& state, layer_links& layer)
{
    for (std::size_t slot = 0; slot < layer.births.size(); ++slot)
    {
        if (!layer.births[slot].is_pending)
        {
            continue;
        }
        wavefront_links const links = layer.births[slot].links;
        layer.births[slot].is_pending = false;
        std::optional<wavefront_member> const self{wavefront_member{birth_token{static_cast<int>(slot)}}};
        std::optional<wavefront_member> const clockwise =
            links.clockwise.value == self ? std::nullopt : links.clockwise.value;
        std::optional<wavefront_member> const widdershins =
            links.widdershins.value == self ? std::nullopt : links.widdershins.value;
        write_neighbour(state, layer, clockwise_slot_of(widdershins), clockwise);
        write_neighbour(state, layer, widdershins_slot_of(clockwise), widdershins);
    }
    layer.births.clear();
    layer.clockwise_successors.value.clear();
    layer.widdershins_successors.value.clear();
    layer.divisions.clear();
}

birth_token link_pending_birth(solver_state& state, layer_links& layer, bisection born, wavefront_links outer)
{
    birth_token const token{static_cast<int>(layer.births.size())};
    layer.births.push_back(pending_birth{.born = born, .links = outer, .is_pending = true});
    std::optional<wavefront_member> const self{wavefront_member{token}};
    write_neighbour(state, layer, clockwise_slot_of(outer.widdershins.value), self);
    write_neighbour(state, layer, widdershins_slot_of(outer.clockwise.value), self);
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
            .clockwise = clockwise_link{read_neighbour(state, layer, clockwise_slot_of(wavefront_member{last.value}))},
            .widdershins =
                widdershins_link{read_neighbour(state, layer, widdershins_slot_of(wavefront_member{first.value}))}}};
}

// linkGap: the bisector stands between the bracket's outer neighbours, the successor on both of its sides.
birth_token link_gap(solver_state& state, layer_links& layer, gap_bracket bracket, bisection born)
{
    birth_token const token = link_pending_birth(state, layer, born, bracket.outer);
    layer.clockwise_successors.value.insert_or_assign(bracket.last_arrival.value.value, token);
    layer.widdershins_successors.value.insert_or_assign(bracket.first_departure.value.value, token);
    return token;
}

// cutSegment: the first birth stands between the piece's `from` and the bracket's clockwise neighbour, the second
// between the bracket's widdershins neighbour and the piece's end, and the cut is recorded on the first.
std::array<birth_token, 2> cut_segment(solver_state& state, layer_links& layer, cut_site site,
                                       std::array<bisection, 2> born)
{
    wavefront_links const before_links{.clockwise = site.gap.outer.clockwise,
                                       .widdershins = widdershins_link{site.struck.from}};
    birth_token const before = link_pending_birth(state, layer, born[0], before_links);
    wavefront_links const after_links{.clockwise = site.struck.end, .widdershins = site.gap.outer.widdershins};
    birth_token const after = link_pending_birth(state, layer, born[1], after_links);
    layer.clockwise_successors.value.insert_or_assign(site.gap.last_arrival.value.value, before);
    layer.widdershins_successors.value.insert_or_assign(site.gap.first_departure.value.value, after);
    layer.divisions.insert_or_assign(before.value,
                                     division{.wall = site.wall, .position = site.position, .after = after});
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
    bool const is_token = member.has_value() && std::holds_alternative<birth_token>(*member);
    if (!is_token)
    {
        return std::nullopt;
    }
    auto const found = layer.divisions.find(std::get<birth_token>(*member).value);
    return found == layer.divisions.end() ? std::nullopt : std::optional<division>{found->second};
}

// alongEdge
double measure_along_wall(solver_state const& state, exterior_id wall, segment_start from, segment_end to)
{
    vector2 const basis = get_edge(state.graph, to_edge_id(wall)).basis;
    return dot(subtract(to.value, from.value), basis);
}

// The first candidate that the strike lies behind the closing cut of, along the wall; a piece with no cut holds it.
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

// struckPiece: the walk of cuts passes each cut this layer records at most once, which a sound walk does and a cycle of
// broken links does not (DIFF-71).
segment_piece find_struck_piece(solver_state const& state, layer_links const& layer, segment_strike strike,
                                std::set<orbit_key> const& striker_ring)
{
    wavefront_member const segment_from =
        find_successor(state, layer.clockwise_successors.value, strike.segment.from.value);
    wavefront_member const to = find_successor(state, layer.widdershins_successors.value, strike.segment.to.value);
    std::optional<wavefront_member> const to_link{to};
    std::vector<segment_piece> pieces;
    wavefront_member piece_from = segment_from;
    std::optional<wavefront_member> end = read_neighbour(state, layer, clockwise_slot_of(piece_from));
    for (std::size_t hops = 0; hops < layer.divisions.size() && end != to_link; ++hops)
    {
        std::optional<division> const cut = find_cut_before(layer, end);
        if (!cut.has_value() || cut->wall != strike.segment.wall)
        {
            break;
        }
        pieces.push_back(segment_piece{.from = piece_from, .end = clockwise_link{end}, .cut = cut});
        piece_from = wavefront_member{cut->after};
        end = read_neighbour(state, layer, clockwise_slot_of(piece_from));
    }
    pieces.push_back(segment_piece{.from = piece_from, .end = clockwise_link{to_link}, .cut = std::nullopt});
    if (pieces.size() == 1)
    {
        return pieces.front();
    }
    std::vector<segment_piece> on_ring;
    for (segment_piece const& piece : pieces)
    {
        if (striker_ring.contains(make_orbit_key(piece.from)))
        {
            on_ring.push_back(piece);
        }
    }
    if (on_ring.size() == 1)
    {
        return on_ring.front();
    }
    std::optional<segment_piece> const held_on_ring =
        on_ring.empty() ? std::nullopt : find_holding_piece(state, on_ring, strike);
    if (held_on_ring.has_value())
    {
        return *held_on_ring;
    }
    return find_holding_piece(state, pieces, strike).value_or(pieces.back());
}
}

#include "fp_guard_end.h"
