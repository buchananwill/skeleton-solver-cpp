#include "result_records.h"

#include "record_reader.h"
#include "record_values.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/loop_map.h>
#include <skeleton_solver/normalisation.h>
#include <skeleton_solver/vector2.h>

#include <array>
#include <cstddef>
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

std::optional<refusal_place> read_refusal_place(record_reader& reader, refusal_kind kind);
skeleton_solver::loop_map read_loop_map(record_reader& reader, case_loop const& input, int place);
std::vector<std::optional<skeleton_solver::node_id>> read_vertex_map(record_reader& reader);
std::vector<skeleton_solver::edge_id> read_edge_map(record_reader& reader, int place);
bool read_reversed(record_reader& reader, int place);
skeleton_solver::diagnostic read_diagnostic(record_reader& reader);
skeleton_solver::causality_detail read_causality(record_reader& reader);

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

inline constexpr std::array<std::pair<std::string_view, diagnostic_kind>, 13> diagnostic_names{{
    {"winding_normalised", diagnostic_kind::winding_normalised},
    {"vertices_canonicalised", diagnostic_kind::vertices_canonicalised},
    {"step_failure", diagnostic_kind::step_failure},
    {"unresolved_edges", diagnostic_kind::unresolved_edges},
    {"coaxial_completion", diagnostic_kind::coaxial_completion},
    {"causality_violation", diagnostic_kind::causality_violation},
    {"simultaneous_across_rings", diagnostic_kind::simultaneous_across_rings},
    {"multi_ring_step_refused", diagnostic_kind::multi_ring_step_refused},
    {"holed_topology_violation", diagnostic_kind::holed_topology_violation},
    {"holed_equal_time_violation", diagnostic_kind::holed_equal_time_violation},
    {"holed_time_order_violation", diagnostic_kind::holed_time_order_violation},
    {"holed_planarity_violation", diagnostic_kind::holed_planarity_violation},
    {"holed_unculled_self_loop", diagnostic_kind::holed_unculled_self_loop},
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
    std::optional<skeleton_solver::loop_index> loop;
    if (!is_absent(reader))
    {
        loop = skeleton_solver::loop_index{read_count(reader)};
    }
    std::optional<refusal_place> const index = read_refusal_place(reader, kind);
    // An index with no loop named is the outline's.
    int const loop_place = loop ? loop->value : 0;
    if (std::cmp_greater_equal(loop_place, input.loops.size()))
    {
        reader.fail(read_fault::out_of_range);
    }
    else if (index)
    {
        int const at = std::visit([](auto const& named) { return named.value; }, *index);
        if (std::cmp_greater_equal(at, input.loops[static_cast<std::size_t>(loop_place)].vertices.size()))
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
    bool const is_degenerate = is_flag_set(reader);
    return skeleton_solver::normalisation{
        .centre = centre, .to_unit_scale = to_unit, .from_unit_scale = from_unit, .degenerate_extent = is_degenerate};
}

std::vector<located<skeleton_solver::loop_map>> read_loop_maps(record_reader& reader, case_input const& input)
{
    std::vector<located<skeleton_solver::loop_map>> maps;
    for (std::size_t place = 0; place < input.loops.size() && !reader.has_failed(); ++place)
    {
        reader.take("vertex_to_node");
        source_line const first_line = reader.line();
        maps.push_back(located<skeleton_solver::loop_map>{
            .value = read_loop_map(reader, input.loops[place], static_cast<int>(place)), .line = first_line});
    }
    return maps;
}

std::vector<located<skeleton_solver::diagnostic>> read_diagnostics(record_reader& reader)
{
    reader.take("diagnostics");
    int const count = read_count(reader);
    std::vector<located<skeleton_solver::diagnostic>> diagnostics;
    for (int place = 0; place < count && !reader.has_failed(); ++place)
    {
        reader.take("diagnostic", read_fault::inconsistent_count);
        expect_place(reader, place);
        source_line const line = reader.line();
        diagnostics.push_back(located<skeleton_solver::diagnostic>{.value = read_diagnostic(reader), .line = line});
    }
    return diagnostics;
}

std::vector<skeleton_solver::loop> read_loop_table(record_reader& reader, int num_exterior_nodes)
{
    reader.take("loop_table");
    int const count = read_count(reader);
    std::vector<skeleton_solver::loop> loops;
    for (int place = 0; place < count && !reader.has_failed(); ++place)
    {
        reader.take("loop_span", read_fault::inconsistent_count);
        expect_place(reader, place);
        int const start = read_count(reader);
        int const length = read_count(reader);
        if (start > num_exterior_nodes || length > num_exterior_nodes - start)
        {
            reader.fail(read_fault::out_of_range);
        }
        loops.push_back(skeleton_solver::loop{.start = skeleton_solver::exterior_id{start}, .count = length});
    }
    return loops;
}

std::optional<refusal_place> read_refusal_place(record_reader& reader, refusal_kind kind)
{
    if (is_absent(reader))
    {
        return std::nullopt;
    }
    std::string_view const word = reader.word();
    bool const names_vertex =
        kind == refusal_kind::non_finite_vertex || kind == refusal_kind::weight_change_without_corner;
    if (word == "vertex" && names_vertex)
    {
        return skeleton_solver::input_vertex_index{read_count(reader)};
    }
    if (word == "edge" && kind == refusal_kind::weight_not_finite_positive)
    {
        return skeleton_solver::input_edge_index{read_count(reader)};
    }
    reader.fail(read_fault::invalid_value);
    return std::nullopt;
}

skeleton_solver::loop_map read_loop_map(record_reader& reader, case_loop const& input, int place)
{
    expect_place(reader, place);
    auto vertex_to_node = read_vertex_map(reader);
    if (vertex_to_node.size() != input.vertices.size())
    {
        reader.fail(read_fault::inconsistent_count);
    }
    auto edge_to_edge = read_edge_map(reader, place);
    if (edge_to_edge.size() != input.vertices.size())
    {
        reader.fail(read_fault::inconsistent_count);
    }
    return skeleton_solver::loop_map{.vertex_to_node = std::move(vertex_to_node),
                                     .edge_to_edge = std::move(edge_to_edge),
                                     .reversed = read_reversed(reader, place)};
}

std::vector<std::optional<skeleton_solver::node_id>> read_vertex_map(record_reader& reader)
{
    int const count = read_count(reader);
    std::vector<std::optional<skeleton_solver::node_id>> nodes;
    for (int at = 0; at < count && !reader.has_failed(); ++at)
    {
        std::optional<skeleton_solver::node_id> node;
        if (!is_absent(reader))
        {
            node = skeleton_solver::node_id{read_count(reader)};
        }
        nodes.push_back(node);
    }
    return nodes;
}

std::vector<skeleton_solver::edge_id> read_edge_map(record_reader& reader, int place)
{
    reader.take("edge_to_edge");
    expect_place(reader, place);
    std::vector<skeleton_solver::edge_id> edges;
    for (int const id : read_id_list(reader))
    {
        edges.push_back(skeleton_solver::edge_id{id});
    }
    return edges;
}

bool read_reversed(record_reader& reader, int place)
{
    reader.take("reversed");
    expect_place(reader, place);
    return is_flag_set(reader);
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
    int const id = read_count(reader);
    std::variant<skeleton_solver::edge_id, skeleton_solver::node_id> element{skeleton_solver::edge_id{id}};
    if (names_node)
    {
        element = skeleton_solver::node_id{id};
    }
    double const magnitude = read_number(reader);
    return skeleton_solver::causality_detail{.oracle = oracle, .element_id = element, .magnitude = magnitude};
}
}
