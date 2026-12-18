#include "result_records.h"

#include "block_ids.h"
#include "block_table.h"
#include "diagnostic_records.h"
#include "located.h"
#include "record_reader.h"
#include "record_runs.h"
#include "record_values.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/loop_map.h>
#include <skeleton_solver/normalisation.h>
#include <skeleton_solver/vector2.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <iterator>
#include <optional>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/read_fault.h>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver_oracle::detail
{
using refusal_place = std::variant<skeleton_solver::input_vertex_index, skeleton_solver::input_edge_index>;
using skeleton_solver::diagnostic_kind;
using skeleton_solver::refusal_kind;

[[nodiscard]] std::optional<refusal_place> read_refusal_place(record_reader& reader, refusal_kind kind);
[[nodiscard]] located_loop_map read_loop_map(record_reader& reader, case_loop const& input, int place);
[[nodiscard]] located<std::vector<std::optional<skeleton_solver::node_id>>> read_vertex_map(record_reader& reader,
                                                                                            int place);
[[nodiscard]] located<std::vector<skeleton_solver::edge_id>> read_edge_map(record_reader& reader, int place);
[[nodiscard]] bool read_reversed(record_reader& reader, int place);
[[nodiscard]] skeleton_solver::diagnostic read_diagnostic(record_reader& reader);
[[nodiscard]] skeleton_solver::loop read_loop_span(record_reader& reader, skeleton_solver::exterior_id next_start,
                                                   int vertex_bound);
[[nodiscard]] skeleton_solver::causality_detail read_causality(record_reader& reader);
void check_mapped_vertices(record_reader& reader,
                           located<std::vector<std::optional<skeleton_solver::node_id>>> const& nodes,
                           id_range exterior);

inline constexpr std::array<std::pair<std::string_view, refusal_kind>, 15> refusal_names{{
    {"too_few_vertices", refusal_kind::too_few_vertices},
    {"non_finite_vertex", refusal_kind::non_finite_vertex},
    {"weight_count", refusal_kind::weight_count},
    {"weight_not_finite_positive", refusal_kind::weight_not_finite_positive},
    {"weight_ratio", refusal_kind::weight_ratio},
    {"weight_change_without_corner", refusal_kind::weight_change_without_corner},
    {"mis_wound_loop", refusal_kind::mis_wound_loop},
    {"loop_conflict", refusal_kind::loop_conflict},
    {"self_intersecting", refusal_kind::self_intersecting},
    {"outline_touches_itself", refusal_kind::outline_touches_itself},
    {"outline_without_area", refusal_kind::outline_without_area},
    {"invalid_option", refusal_kind::invalid_option},
    {"input_too_large", refusal_kind::input_too_large},
    {"unsupported_floating_point_environment", refusal_kind::unsupported_floating_point_environment},
    {"extent_out_of_range", refusal_kind::extent_out_of_range},
}};

inline constexpr std::array<std::pair<std::string_view, skeleton_solver::causality_oracle>, 4> oracle_names{{
    {"offset", skeleton_solver::causality_oracle::offset},
    {"clearance", skeleton_solver::causality_oracle::clearance},
    {"direction", skeleton_solver::causality_oracle::direction},
    {"rate", skeleton_solver::causality_oracle::rate},
}};

skeleton_solver::input_refusal read_refusal(record_reader& reader, case_input const& input)
{
    refusal_kind const kind = read_named(reader, refusal_names);
    std::optional<skeleton_solver::loop_index> const loop =
        read_optional(reader, [](record_reader& from) { return skeleton_solver::loop_index{read_count(from)}; });
    std::optional<refusal_place> const index = read_refusal_place(reader, kind);
    // An index with no loop named is the outline's.
    int const loop_place = loop ? loop->value : 0;
    if (std::cmp_greater_equal(loop_place, input.loops.size()))
    {
        reader.fail(read_fault::out_of_range);
    }
    else if (index)
    {
        std::size_t const vertex_count = input.loops[static_cast<std::size_t>(loop_place)].vertices.size();
        bool const is_beyond_loop = std::cmp_greater_equal(get_value(*index), vertex_count);
        if (is_beyond_loop)
        {
            reader.fail(read_fault::out_of_range);
        }
    }
    return skeleton_solver::input_refusal{.kind = kind, .loop = loop, .index = index, .detail = {}};
}

skeleton_solver::normalisation read_normalisation(record_reader& reader)
{
    reader.take("normalisation");
    skeleton_solver::vector2 const centre = read_point(reader);
    skeleton_solver::to_unit_factor const to_unit{read_number(reader)};
    skeleton_solver::from_unit_factor const from_unit{read_number(reader)};
    bool const is_degenerate = read_flag(reader);
    return skeleton_solver::normalisation{
        .centre = centre, .to_unit_scale = to_unit, .from_unit_scale = from_unit, .degenerate_extent = is_degenerate};
}

std::vector<located_loop_map> read_loop_maps(record_reader& reader, case_input const& input)
{
    std::vector<located_loop_map> maps;
    for (std::size_t place = 0; place < input.loops.size() && !reader.has_failed(); ++place)
    {
        maps.push_back(read_loop_map(reader, input.loops[place], static_cast<int>(place)));
    }
    return maps;
}

std::vector<located<skeleton_solver::diagnostic>> read_diagnostics(record_reader& reader)
{
    return read_diagnostic_run(reader, [](record_reader& from) {
        source_line const line = from.get_line();
        return located<skeleton_solver::diagnostic>{.value = read_diagnostic(from), .line = line};
    });
}

std::vector<skeleton_solver::loop> read_loop_table(record_reader& reader, int vertex_bound)
{
    return read_counted_run(reader, counted_kind{"loop_table"}, run_kind{"loop_span"},
                            [vertex_bound, next_start = 0](record_reader& from) mutable {
                                skeleton_solver::loop const span =
                                    read_loop_span(from, skeleton_solver::exterior_id{next_start}, vertex_bound);
                                next_start += span.count;
                                return span;
                            });
}

std::vector<double> read_exterior_weights(record_reader& reader, int count)
{
    reader.take("exterior_weights");
    std::vector<double> weights = read_list(reader, read_number);
    if (std::cmp_not_equal(weights.size(), count))
    {
        reader.fail(read_fault::inconsistent_count);
    }
    return weights;
}

void check_loop_maps(record_reader& reader, std::vector<located_loop_map> const& maps, int num_exterior_nodes)
{
    id_range const exterior = make_ids_below(num_exterior_nodes);
    for (auto const& map : maps)
    {
        check_mapped_vertices(reader, map.vertex_to_node, exterior);
        for (auto const& edge : map.edge_to_edge.value)
        {
            require_id(reader, edge.value, exterior, map.edge_to_edge.line);
        }
    }
}

void check_elements(record_reader& reader, std::vector<located<skeleton_solver::diagnostic>> const& diagnostics,
                    skeleton_solver::graph const& final_graph)
{
    id_range const nodes = make_ids_below(static_cast<int>(final_graph.nodes.size()));
    id_range const interiors{.first = first_live_id{final_graph.num_exterior_nodes},
                             .end = live_id_end{static_cast<int>(final_graph.edges.size())}};
    for (auto const& diagnostic : diagnostics)
    {
        if (!diagnostic.value.causality)
        {
            continue;
        }
        std::variant<skeleton_solver::edge_id, skeleton_solver::node_id> const& element =
            diagnostic.value.causality->element_id;
        bool const is_node = std::holds_alternative<skeleton_solver::node_id>(element);
        require_id(reader, get_value(element), is_node ? nodes : interiors, diagnostic.line);
    }
}

std::vector<skeleton_solver::loop_map> compose_loop_maps(std::vector<located_loop_map> const& maps)
{
    std::vector<skeleton_solver::loop_map> composed;
    std::ranges::transform(maps, std::back_inserter(composed), [](located_loop_map const& map) {
        return skeleton_solver::loop_map{.vertex_to_node = map.vertex_to_node.value,
                                         .edge_to_edge = map.edge_to_edge.value,
                                         .reversed = map.reversed};
    });
    return composed;
}

std::optional<refusal_place> read_refusal_place(record_reader& reader, refusal_kind kind)
{
    if (did_consume_dash(reader))
    {
        return std::nullopt;
    }
    std::string_view const word = reader.read_word();
    bool const names_vertex =
        kind == refusal_kind::non_finite_vertex || kind == refusal_kind::weight_change_without_corner;
    if (word == "vertex" && names_vertex)
    {
        return skeleton_solver::input_vertex_index{read_count(reader)};
    }
    bool const names_edge = kind == refusal_kind::weight_not_finite_positive;
    if (word == "edge" && names_edge)
    {
        return skeleton_solver::input_edge_index{read_count(reader)};
    }
    reader.fail(read_fault::invalid_value);
    return std::nullopt;
}

// Each span starts where the one before ends, which keeps the sum of them within the bound.
skeleton_solver::loop read_loop_span(record_reader& reader, skeleton_solver::exterior_id next_start, int vertex_bound)
{
    int const start = read_count(reader);
    int const length = read_count(reader);
    bool const is_misplaced = start != next_start.value || start >= vertex_bound || length > vertex_bound - start;
    if (is_misplaced)
    {
        reader.fail(read_fault::out_of_range);
        return {};
    }
    return skeleton_solver::loop{.start = skeleton_solver::exterior_id{start}, .count = length};
}

located_loop_map read_loop_map(record_reader& reader, case_loop const& input, int place)
{
    located<std::vector<std::optional<skeleton_solver::node_id>>> vertex_to_node = read_vertex_map(reader, place);
    if (vertex_to_node.value.size() != input.vertices.size())
    {
        reader.fail(read_fault::inconsistent_count);
    }
    located<std::vector<skeleton_solver::edge_id>> edge_to_edge = read_edge_map(reader, place);
    if (edge_to_edge.value.size() != input.vertices.size())
    {
        reader.fail(read_fault::inconsistent_count);
    }
    return located_loop_map{.vertex_to_node = std::move(vertex_to_node),
                            .edge_to_edge = std::move(edge_to_edge),
                            .reversed = read_reversed(reader, place)};
}

located<std::vector<std::optional<skeleton_solver::node_id>>> read_vertex_map(record_reader& reader, int place)
{
    reader.take("vertex_to_node");
    source_line const line = reader.get_line();
    expect_place(reader, place);
    return {.value = read_list(reader, read_optional_node), .line = line};
}

located<std::vector<skeleton_solver::edge_id>> read_edge_map(record_reader& reader, int place)
{
    reader.take("edge_to_edge");
    source_line const line = reader.get_line();
    expect_place(reader, place);
    return {.value = read_list(reader, read_edge_id), .line = line};
}

bool read_reversed(record_reader& reader, int place)
{
    reader.take("reversed");
    expect_place(reader, place);
    return read_flag(reader);
}

skeleton_solver::diagnostic read_diagnostic(record_reader& reader)
{
    diagnostic_kind const kind = read_named(reader, diagnostic_names);
    return skeleton_solver::diagnostic{.kind = kind,
                                       .detail = {},
                                       .causality = kind == diagnostic_kind::causality_violation
                                                        ? std::optional{read_causality(reader)}
                                                        : std::nullopt};
}

skeleton_solver::causality_detail read_causality(record_reader& reader)
{
    skeleton_solver::causality_oracle const oracle = read_named(reader, oracle_names);
    bool const names_node = oracle == skeleton_solver::causality_oracle::clearance;
    expect_word(reader, names_node ? "node" : "edge");
    using element_id = std::variant<skeleton_solver::edge_id, skeleton_solver::node_id>;
    element_id const element = names_node ? element_id{read_node_id(reader)} : element_id{read_edge_id(reader)};
    double const magnitude = read_number(reader);
    return skeleton_solver::causality_detail{.oracle = oracle, .element_id = element, .magnitude = magnitude};
}

void check_mapped_vertices(record_reader& reader,
                           located<std::vector<std::optional<skeleton_solver::node_id>>> const& nodes,
                           id_range exterior)
{
    for (auto const& node : nodes.value)
    {
        if (node)
        {
            require_id(reader, node->value, exterior, nodes.line);
        }
    }
}
}
