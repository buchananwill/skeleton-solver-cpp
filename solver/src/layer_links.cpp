#include "fp_guard.h"

#include "layer_links.h"

#include "bisection.h"
#include "collision_event.h"
#include "edge_queries.h"
#include "exterior_graph.h"
#include "geometry_roles.h"
#include "orbit.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "skeleton_solver/input_refusal.h"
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
#include <map>
#include <optional>
#include <set>
#include <span>
#include <variant>
#include <vector>

namespace skeleton_solver::detail
{
// A link to read or write: the `side` link of `holder`, where an absent holder has none to read and takes no write.
struct neighbour_slot
{
    std::optional<wavefront_member> holder;
    ring_direction side{};
};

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

// A ring of pending births from its first, closed on itself where `is_whole`.
struct pending_ring
{
    std::vector<birth_token> members;
    bool is_whole{};
};

struct parent_walls
{
    clockwise_parent_id clockwise;
    widdershins_parent_id widdershins;
};

[[nodiscard]] std::size_t to_birth_slot(birth_token token);
[[nodiscard]] bool is_pending_token(layer_links const& layer, birth_token token);
[[nodiscard]] std::optional<wavefront_member> pick_link(wavefront_links const& links, ring_direction side);
[[nodiscard]] wavefront_links replace_link(wavefront_links links, ring_direction side,
                                           std::optional<wavefront_member> value);
// LayerLinks.clockwiseOf and widdershinsOf: the stored link of a bisector, the pending link of a pending birth.
[[nodiscard]] std::optional<wavefront_member> read_neighbour(solver_state const& state, layer_links const& layer,
                                                             neighbour_slot slot);
// LayerLinks.setClockwise and setWiddershins.
void write_neighbour(solver_state& state, layer_links& layer, neighbour_slot slot,
                     std::optional<wavefront_member> value);
[[nodiscard]] std::vector<wavefront_member> find_layer_orbit(solver_state const& state, layer_links const& layer,
                                                             wavefront_member start, ring_direction side);
[[nodiscard]] std::set<orbit_key> find_ring_through(solver_state const& state, layer_links const& layer,
                                                    wavefront_member start);
[[nodiscard]] birth_token link_pending_birth(solver_state& state, layer_links& layer, bisection born,
                                             wavefront_links outer);
[[nodiscard]] std::optional<parent_walls> find_parent_walls(solver_state const& state, layer_links const& layer,
                                                            std::optional<wavefront_member> member);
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
[[nodiscard]] int count_exterior_steps(graph const& solved, exterior_id from, exterior_id to);
void list_once(std::vector<birth_token>& listed, birth_token token);
void list_all_once(std::vector<birth_token>& listed, std::span<birth_token const> tokens);
void mark_placed(std::set<int>& placed, std::span<birth_token const> tokens);
[[nodiscard]] pending_ring trace_pending_ring(solver_state const& state, layer_links const& layer, birth_token start);
[[nodiscard]] bool are_born_at_one_node(layer_links const& layer, std::span<birth_token const> members);
[[nodiscard]] std::vector<birth_token> find_candidate_run(solver_state const& state, layer_links const& layer,
                                                          birth_token token, std::span<birth_token const> candidates);
[[nodiscard]] bool may_run_go_unborn(solver_state const& state, layer_links const& layer,
                                     std::span<birth_token const> run);
[[nodiscard]] neighbour_slot clockwise_slot_of(std::optional<wavefront_member> holder);
[[nodiscard]] neighbour_slot widdershins_slot_of(std::optional<wavefront_member> holder);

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

int measure_partition_arc(solver_state const& state, layer_links const& layer, birth_token token)
{
    if (!is_pending_token(layer, token))
    {
        return 0;
    }
    int arc = 0;
    exterior_id parent = to_exterior_id(layer.births[to_birth_slot(token)].born.clockwise_parent.value);
    for (wavefront_member const& member :
         find_layer_orbit(state, layer, wavefront_member{token}, ring_direction::clockwise))
    {
        std::optional<parent_walls> const next = find_parent_walls(state, layer, member);
        if (!next.has_value())
        {
            break;
        }
        exterior_id const next_clockwise = to_exterior_id(next->clockwise.value);
        arc += count_exterior_steps(state.graph, parent, next_clockwise);
        parent = next_clockwise;
    }
    return arc;
}

std::vector<birth_token> find_births_closed_at_one_node(solver_state const& state, layer_links const& layer)
{
    std::vector<birth_token> closed;
    std::set<int> placed;
    for (std::size_t slot = 0; slot < layer.births.size(); ++slot)
    {
        birth_token const token{static_cast<int>(slot)};
        if (!is_pending_token(layer, token) || placed.contains(token.value))
        {
            continue;
        }
        pending_ring const ring = trace_pending_ring(state, layer, token);
        if (!ring.is_whole)
        {
            placed.insert(token.value);
            continue;
        }
        mark_placed(placed, ring.members);
        if (are_born_at_one_node(layer, ring.members))
        {
            list_all_once(closed, ring.members);
        }
    }
    return closed;
}

std::vector<birth_token> find_droppable_births(solver_state const& state, layer_links const& layer,
                                               std::span<birth_token const> candidates)
{
    std::vector<birth_token> droppable;
    std::vector<birth_token> pending_candidates;
    for (birth_token const& candidate : candidates)
    {
        list_once(is_pending_token(layer, candidate) ? pending_candidates : droppable, candidate);
    }
    std::set<int> placed;
    for (birth_token const& token : pending_candidates)
    {
        if (placed.contains(token.value))
        {
            continue;
        }
        std::vector<birth_token> const run = find_candidate_run(state, layer, token, pending_candidates);
        mark_placed(placed, run);
        if (may_run_go_unborn(state, layer, run))
        {
            list_all_once(droppable, run);
        }
    }
    return droppable;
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

neighbour_slot clockwise_slot_of(std::optional<wavefront_member> holder)
{
    return neighbour_slot{.holder = holder, .side = ring_direction::clockwise};
}

neighbour_slot widdershins_slot_of(std::optional<wavefront_member> holder)
{
    return neighbour_slot{.holder = holder, .side = ring_direction::widdershins};
}

std::size_t to_birth_slot(birth_token token)
{
    return static_cast<std::size_t>(token.value);
}

// A token that no birth of this layer holds, or that has left the pending births, reads as no link, as upstream's
// absent entry does.
bool is_pending_token(layer_links const& layer, birth_token token)
{
    bool const is_born_here = token.value >= 0 && to_birth_slot(token) < layer.births.size();
    return is_born_here && layer.births[to_birth_slot(token)].is_pending;
}

std::optional<wavefront_member> pick_link(wavefront_links const& links, ring_direction side)
{
    return side == ring_direction::clockwise ? links.clockwise.value : links.widdershins.value;
}

wavefront_links replace_link(wavefront_links links, ring_direction side, std::optional<wavefront_member> value)
{
    if (side == ring_direction::clockwise)
    {
        links.clockwise = clockwise_link{value};
    }
    else
    {
        links.widdershins = widdershins_link{value};
    }
    return links;
}

std::optional<wavefront_member> read_neighbour(solver_state const& state, layer_links const& layer, neighbour_slot slot)
{
    if (!slot.holder.has_value())
    {
        return std::nullopt;
    }
    if (std::holds_alternative<birth_token>(*slot.holder))
    {
        birth_token const token = std::get<birth_token>(*slot.holder);
        return is_pending_token(layer, token) ? pick_link(layer.births[to_birth_slot(token)].links, slot.side)
                                              : std::nullopt;
    }
    edge_id const id = std::get<edge_id>(*slot.holder);
    return slot.side == ring_direction::clockwise ? read_stored_clockwise(state, id)
                                                  : read_stored_widdershins(state, id);
}

// A negative id is skipped as upstream skips it; every other id must have its slot, as retire_bisectors needs.
void write_neighbour(solver_state& state, layer_links& layer, neighbour_slot slot,
                     std::optional<wavefront_member> value)
{
    if (!slot.holder.has_value())
    {
        return;
    }
    if (std::holds_alternative<birth_token>(*slot.holder))
    {
        birth_token const token = std::get<birth_token>(*slot.holder);
        if (is_pending_token(layer, token))
        {
            pending_birth& birth = layer.births[to_birth_slot(token)];
            birth.links = replace_link(birth.links, slot.side, value);
        }
        return;
    }
    edge_id const id = std::get<edge_id>(*slot.holder);
    if (id.value >= 0)
    {
        store_links(state, id, replace_link(get_links(state, id), slot.side, value));
    }
}

std::vector<wavefront_member> find_layer_orbit(solver_state const& state, layer_links const& layer,
                                               wavefront_member start, ring_direction side)
{
    auto const next = [&state, &layer, side](wavefront_member member) {
        return read_neighbour(state, layer, neighbour_slot{.holder = member, .side = side});
    };
    return find_orbit(next, start);
}

// ringThrough: the orbit that breaks is returned as far as it went.
std::set<orbit_key> find_ring_through(solver_state const& state, layer_links const& layer, wavefront_member start)
{
    std::set<orbit_key> ring{make_orbit_key(start)};
    for (wavefront_member const& member : find_layer_orbit(state, layer, start, ring_direction::clockwise))
    {
        ring.insert(make_orbit_key(member));
    }
    return ring;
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

// parentsOf: nothing for a member that is neither a pending birth nor a live bisector.
std::optional<parent_walls> find_parent_walls(solver_state const& state, layer_links const& layer,
                                              std::optional<wavefront_member> member)
{
    if (!member.has_value())
    {
        return std::nullopt;
    }
    if (std::holds_alternative<birth_token>(*member))
    {
        birth_token const token = std::get<birth_token>(*member);
        if (!is_pending_token(layer, token))
        {
            return std::nullopt;
        }
        bisection const& born = layer.births[to_birth_slot(token)].born;
        return parent_walls{.clockwise = born.clockwise_parent, .widdershins = born.widdershins_parent};
    }
    edge_id const id = std::get<edge_id>(*member);
    if (!is_live_bisector(state, id))
    {
        return std::nullopt;
    }
    interior_edge const& bisector = get_interior_edge(state.graph, id);
    return parent_walls{.clockwise = bisector.clockwise_parent, .widdershins = bisector.widdershins_parent};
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

// The ring a pending birth stands on, as far as the pending births go: whole where it closes back on `start`.
pending_ring trace_pending_ring(solver_state const& state, layer_links const& layer, birth_token start)
{
    pending_ring ring{.members = {start}, .is_whole = true};
    for (wavefront_member const& member :
         find_layer_orbit(state, layer, wavefront_member{start}, ring_direction::clockwise))
    {
        bool const is_pending_member =
            std::holds_alternative<birth_token>(member) && is_pending_token(layer, std::get<birth_token>(member));
        if (!is_pending_member)
        {
            ring.is_whole = false;
            break;
        }
        ring.members.push_back(std::get<birth_token>(member));
    }
    std::optional<wavefront_member> const after_last =
        read_neighbour(state, layer, clockwise_slot_of(wavefront_member{ring.members.back()}));
    ring.is_whole = ring.is_whole && after_last == std::optional<wavefront_member>{wavefront_member{start}};
    return ring;
}

bool are_born_at_one_node(layer_links const& layer, std::span<birth_token const> members)
{
    std::set<int> sources;
    for (birth_token const& member : members)
    {
        sources.insert(layer.births[to_birth_slot(member)].born.source.value);
    }
    return sources.size() == 1;
}

// The maximal run of candidates through `token`: widdershins to its first, then clockwise to its last.
std::vector<birth_token> find_candidate_run(solver_state const& state, layer_links const& layer, birth_token token,
                                            std::span<birth_token const> candidates)
{
    auto const is_candidate = [candidates](wavefront_member member) {
        return std::holds_alternative<birth_token>(member)
               && std::ranges::find(candidates, std::get<birth_token>(member)) != candidates.end();
    };
    birth_token first = token;
    for (wavefront_member const& previous :
         find_layer_orbit(state, layer, wavefront_member{token}, ring_direction::widdershins))
    {
        if (!is_candidate(previous))
        {
            break;
        }
        first = std::get<birth_token>(previous);
    }
    std::vector<birth_token> run{first};
    for (wavefront_member const& next :
         find_layer_orbit(state, layer, wavefront_member{first}, ring_direction::clockwise))
    {
        if (!is_candidate(next))
        {
            break;
        }
        run.push_back(std::get<birth_token>(next));
    }
    return run;
}

// A run may go unborn where the clockwise parent of its widdershins neighbour is the widdershins parent of its
// clockwise neighbour, or where either neighbour is neither live nor pending.
bool may_run_go_unborn(solver_state const& state, layer_links const& layer, std::span<birth_token const> run)
{
    std::optional<parent_walls> const widdershins = find_parent_walls(
        state, layer, read_neighbour(state, layer, widdershins_slot_of(wavefront_member{run.front()})));
    std::optional<parent_walls> const clockwise =
        find_parent_walls(state, layer, read_neighbour(state, layer, clockwise_slot_of(wavefront_member{run.back()})));
    return !widdershins.has_value() || !clockwise.has_value()
           || widdershins->clockwise.value == clockwise->widdershins.value;
}

// exteriorGap, in clockwise steps round the loop from `from` to `to`; 1 across two loops.
int count_exterior_steps(graph const& solved, exterior_id from, exterior_id to)
{
    loop_index const loop_of_from = find_loop(solved, from);
    if (loop_of_from != find_loop(solved, to))
    {
        return 1;
    }
    int const count = solved.loops[static_cast<std::size_t>(loop_of_from.value)].count;
    int steps = 0;
    for (exterior_id wall = from; wall != to && steps < count; ++steps)
    {
        wall = get_adjacent_exterior_edge(solved, wall, ring_direction::clockwise);
    }
    return steps;
}

void list_all_once(std::vector<birth_token>& listed, std::span<birth_token const> tokens)
{
    for (birth_token const& token : tokens)
    {
        list_once(listed, token);
    }
}

void mark_placed(std::set<int>& placed, std::span<birth_token const> tokens)
{
    for (birth_token const& token : tokens)
    {
        placed.insert(token.value);
    }
}

void list_once(std::vector<birth_token>& listed, birth_token token)
{
    if (std::ranges::find(listed, token) == listed.end())
    {
        listed.push_back(token);
    }
}
}

#include "fp_guard_end.h"
