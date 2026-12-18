#include "expect_read.h"
#include "oracle_reader_samples.h"
#include "suites.h"
#include "test_registry.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/strong_value.h>
#include <skeleton_solver/winding_policy.h>

#include <gtest/gtest.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/index_entry.h>
#include <skeleton_solver_oracle/parse_token.h>
#include <skeleton_solver_oracle/read_fault.h>
#include <skeleton_solver_oracle/read_result.h>
#include <skeleton_solver_oracle/read_text.h>
#include <skeleton_solver_oracle/trace.h>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace skeleton_solver_tests
{
namespace detail
{
using skeleton_solver::edge_id;
using skeleton_solver::node_id;
using skeleton_solver_oracle::read_fault;

enum class planted_file { solved_case, refused_case, index, trace };

using replaced_line = skeleton_solver::strong_value<struct replaced_line_tag, std::string_view>;
using replacing_text = skeleton_solver::strong_value<struct replacing_text_tag, std::string_view>;

// One line of a sound file replaced by the text, which is none or several lines, and the fault that must follow.
struct planted_fault
{
    std::string_view name;
    planted_file file{};
    replaced_line from;
    replacing_text to;
    read_fault fault{};
    int line{};
};

[[nodiscard]] std::optional<std::string> replace_line(std::string_view text, replaced_line from, replacing_text to);
std::string_view sample_of(planted_file file);
std::optional<skeleton_solver_oracle::read_failure> failure_of(planted_file file, std::string_view text);
template <typename Value>
std::optional<skeleton_solver_oracle::read_failure>
failure_in(skeleton_solver_oracle::read_result<Value> const& result);
void add_fault_rows();
void check_fault(planted_fault const& row);
void check_unreadable_files();
void check_number_forms();
void check_count_and_bit_forms();
void check_solved_case();
void check_case_blocks();
void check_forgetting_blocks();
void check_refused_case();
void check_trace_blocks();
void check_index_entries();
void check_crlf();
std::optional<skeleton_solver::stepped_solve_result> read_stepped(std::string_view text);

inline constexpr std::array<planted_fault, 36> planted_faults{{
    {.name = "format_number",
     .file = planted_file::solved_case,
     .from = replaced_line{"skeleton_case 1"},
     .to = replacing_text{"skeleton_case 2"},
     .fault = read_fault::wrong_format,
     .line = 1},
    {.name = "record_out_of_place",
     .file = planted_file::solved_case,
     .from = replaced_line{"complete 1"},
     .to = replacing_text{"reversed 0 0"},
     .fault = read_fault::unexpected_record,
     .line = 12},
    {.name = "id_repeated",
     .file = planted_file::solved_case,
     .from = replaced_line{"node 1 2 4"},
     .to = replacing_text{"node 0 2 4"},
     .fault = read_fault::unexpected_record,
     .line = 26},
    {.name = "record_left_over",
     .file = planted_file::solved_case,
     .from = replaced_line{"end"},
     .to = replacing_text{"node 0 0 0\nend"},
     .fault = read_fault::unexpected_record,
     .line = 62},
    {.name = "value_surplus",
     .file = planted_file::solved_case,
     .from = replaced_line{"complete 1"},
     .to = replacing_text{"complete 1 1"},
     .fault = read_fault::wrong_value_count,
     .line = 12},
    {.name = "value_missing",
     .file = planted_file::solved_case,
     .from = replaced_line{"complete 1"},
     .to = replacing_text{"complete"},
     .fault = read_fault::wrong_value_count,
     .line = 12},
    {.name = "end_with_value",
     .file = planted_file::solved_case,
     .from = replaced_line{"end"},
     .to = replacing_text{"end 1"},
     .fault = read_fault::wrong_value_count,
     .line = 62},
    {.name = "number_malformed",
     .file = planted_file::solved_case,
     .from = replaced_line{"node 1 2 4"},
     .to = replacing_text{"node 1 2 four"},
     .fault = read_fault::invalid_value,
     .line = 26},
    {.name = "flag_malformed",
     .file = planted_file::solved_case,
     .from = replaced_line{"reversed 0 0"},
     .to = replacing_text{"reversed 0 2"},
     .fault = read_fault::invalid_value,
     .line = 16},
    {.name = "id_beyond_count",
     .file = planted_file::solved_case,
     .from = replaced_line{"node 2 4 0"},
     .to = replacing_text{"node 7 4 0"},
     .fault = read_fault::out_of_range,
     .line = 27},
    {.name = "target_beyond_nodes",
     .file = planted_file::solved_case,
     .from = replaced_line{"target 0 1"},
     .to = replacing_text{"target 0 9"},
     .fault = read_fault::out_of_range,
     .line = 40},
    {.name = "parent_not_exterior",
     .file = planted_file::solved_case,
     .from = replaced_line{"interior 3 0 2 inf"},
     .to = replacing_text{"interior 3 0 3 inf"},
     .fault = read_fault::out_of_range,
     .line = 46},
    {.name = "count_of_vertices",
     .file = planted_file::solved_case,
     .from = replaced_line{"loop 0 3"},
     .to = replacing_text{"loop 0 4"},
     .fault = read_fault::inconsistent_count,
     .line = 7},
    {.name = "count_of_diagnostics",
     .file = planted_file::solved_case,
     .from = replaced_line{"diagnostics 1"},
     .to = replacing_text{"diagnostics 2"},
     .fault = read_fault::inconsistent_count,
     .line = 19},
    {.name = "count_of_weights",
     .file = planted_file::solved_case,
     .from = replaced_line{"exterior_weights 3 1 1 1"},
     .to = replacing_text{"exterior_weights 2 1 1"},
     .fault = read_fault::inconsistent_count,
     .line = 20},
    {.name = "new_id_without_record",
     .file = planted_file::solved_case,
     .from = replaced_line{"node 3 2 1.25"},
     .to = replacing_text{""},
     .fault = read_fault::inconsistent_count,
     .line = 55},
    {.name = "no_loop",
     .file = planted_file::solved_case,
     .from = replaced_line{"loops 1"},
     .to = replacing_text{"loops 0"},
     .fault = read_fault::inconsistent_count,
     .line = 2},
    {.name = "no_snapshot",
     .file = planted_file::solved_case,
     .from = replaced_line{"snapshots 2 1"},
     .to = replacing_text{"snapshots 0 -"},
     .fault = read_fault::inconsistent_count,
     .line = 23},
    {.name = "failed_snapshot_beyond",
     .file = planted_file::solved_case,
     .from = replaced_line{"snapshots 2 1"},
     .to = replacing_text{"snapshots 2 2"},
     .fault = read_fault::out_of_range,
     .line = 23},
    {.name = "span_beyond_exterior",
     .file = planted_file::solved_case,
     .from = replaced_line{"loop_span 0 0 3"},
     .to = replacing_text{"loop_span 0 1 3"},
     .fault = read_fault::out_of_range,
     .line = 22},
    {.name = "mapped_vertex_beyond",
     .file = planted_file::solved_case,
     .from = replaced_line{"vertex_to_node 0 3 0 - 2"},
     .to = replacing_text{"vertex_to_node 0 3 0 - 3"},
     .fault = read_fault::out_of_range,
     .line = 14},
    {.name = "mapped_edge_beyond",
     .file = planted_file::solved_case,
     .from = replaced_line{"edge_to_edge 0 3 0 1 2"},
     .to = replacing_text{"edge_to_edge 0 3 0 1 3"},
     .fault = read_fault::out_of_range,
     .line = 15},
    {.name = "diagnostic_edge_beyond",
     .file = planted_file::solved_case,
     .from = replaced_line{"diagnostic 0 causality_violation offset edge 3 0.5"},
     .to = replacing_text{"diagnostic 0 causality_violation offset edge 6 0.5"},
     .fault = read_fault::out_of_range,
     .line = 18},
    {.name = "end_missing",
     .file = planted_file::solved_case,
     .from = replaced_line{"end"},
     .to = replacing_text{""},
     .fault = read_fault::missing_end,
     .line = 0},
    {.name = "text_after_end",
     .file = planted_file::solved_case,
     .from = replaced_line{"end"},
     .to = replacing_text{"end\nend"},
     .fault = read_fault::text_after_end,
     .line = 63},
    {.name = "refusal_index_kind",
     .file = planted_file::refused_case,
     .from = replaced_line{"outcome refused weight_not_finite_positive 0 edge 1"},
     .to = replacing_text{"outcome refused weight_not_finite_positive 0 vertex 1"},
     .fault = read_fault::invalid_value,
     .line = 11},
    {.name = "refusal_index_beyond",
     .file = planted_file::refused_case,
     .from = replaced_line{"outcome refused weight_not_finite_positive 0 edge 1"},
     .to = replacing_text{"outcome refused weight_not_finite_positive 0 edge 3"},
     .fault = read_fault::out_of_range,
     .line = 11},
    {.name = "refusal_loop_beyond",
     .file = planted_file::refused_case,
     .from = replaced_line{"outcome refused weight_not_finite_positive 0 edge 1"},
     .to = replacing_text{"outcome refused weight_not_finite_positive 1 edge 1"},
     .fault = read_fault::out_of_range,
     .line = 11},
    {.name = "index_suite",
     .file = planted_file::index,
     .from = replaced_line{"case single triangle upstream clean Triangle"},
     .to = replacing_text{"case Single triangle upstream clean Triangle"},
     .fault = read_fault::invalid_value,
     .line = 6},
    {.name = "index_name_path",
     .file = planted_file::index,
     .from = replaced_line{"case single triangle upstream clean Triangle"},
     .to = replacing_text{"case single ../x upstream clean Triangle"},
     .fault = read_fault::invalid_value,
     .line = 6},
    {.name = "index_roster",
     .file = planted_file::index,
     .from = replaced_line{"case single triangle upstream clean Triangle"},
     .to = replacing_text{"case single triangle upstream maybe Triangle"},
     .fault = read_fault::invalid_value,
     .line = 6},
    {.name = "index_count",
     .file = planted_file::index,
     .from = replaced_line{"cases 2"},
     .to = replacing_text{"cases 3"},
     .fault = read_fault::inconsistent_count,
     .line = 5},
    {.name = "trace_input_beyond",
     .file = planted_file::trace,
     .from = replaced_line{"input 0 3 3 4 5"},
     .to = replacing_text{"input 0 3 3 4 9"},
     .fault = read_fault::out_of_range,
     .line = 6},
    {.name = "trace_link_beyond",
     .file = planted_file::trace,
     .from = replaced_line{"link 3 4 5"},
     .to = replacing_text{"link 3 4 9"},
     .fault = read_fault::out_of_range,
     .line = 19},
    {.name = "trace_new_id_without_record",
     .file = planted_file::trace,
     .from = replaced_line{"position 3 0 -0.25"},
     .to = replacing_text{""},
     .fault = read_fault::inconsistent_count,
     .line = 23},
    {.name = "trace_exterior_beyond",
     .file = planted_file::trace,
     .from = replaced_line{"exterior 3"},
     .to = replacing_text{"exterior 7"},
     .fault = read_fault::inconsistent_count,
     .line = 4},
}};
}

void add_oracle_reader_planted_tests()
{
    detail::add_fault_rows();
    add_test("skeleton.oracle_reader.faults.unreadable_file", detail::check_unreadable_files);
    add_test("skeleton.oracle_reader.tokens.number_forms", detail::check_number_forms);
    add_test("skeleton.oracle_reader.tokens.count_and_bit_forms", detail::check_count_and_bit_forms);
    add_test("skeleton.oracle_reader.case.solved", detail::check_solved_case);
    add_test("skeleton.oracle_reader.case.refused", detail::check_refused_case);
    add_test("skeleton.oracle_reader.blocks.add_and_change", detail::check_case_blocks);
    add_test("skeleton.oracle_reader.blocks.forget", detail::check_forgetting_blocks);
    add_test("skeleton.oracle_reader.blocks.trace", detail::check_trace_blocks);
    add_test("skeleton.oracle_reader.index.planted", detail::check_index_entries);
    add_test("skeleton.oracle_reader.crlf.case_and_trace", detail::check_crlf);
}

namespace detail
{
std::optional<std::string> replace_line(std::string_view text, replaced_line from, replacing_text to)
{
    std::string framed{"\n"};
    framed.append(text);
    std::string wanted{"\n"};
    wanted.append(from.value).append("\n");
    std::size_t const at = framed.find(wanted);
    if (at == std::string::npos || framed.find(wanted, at + 1) != std::string::npos)
    {
        return std::nullopt;
    }
    std::string replacement{"\n"};
    replacement.append(to.value);
    if (!to.value.empty())
    {
        replacement.append("\n");
    }
    framed.replace(at, wanted.size(), replacement);
    return framed.substr(1);
}

std::string_view sample_of(planted_file file)
{
    switch (file)
    {
    case planted_file::solved_case:
        return sample_solved_case;
    case planted_file::refused_case:
        return sample_refused_case;
    case planted_file::index:
        return sample_index;
    case planted_file::trace:
        return sample_trace;
    }
    return {};
}

std::optional<skeleton_solver_oracle::read_failure> failure_of(planted_file file, std::string_view text)
{
    switch (file)
    {
    case planted_file::solved_case:
    case planted_file::refused_case:
        return failure_in(skeleton_solver_oracle::read_case(text));
    case planted_file::index:
        return failure_in(skeleton_solver_oracle::read_index(text));
    case planted_file::trace:
        return failure_in(skeleton_solver_oracle::read_trace(text));
    }
    return std::nullopt;
}

template <typename Value>
std::optional<skeleton_solver_oracle::read_failure> failure_in(skeleton_solver_oracle::read_result<Value> const& result)
{
    if (!std::holds_alternative<skeleton_solver_oracle::read_failure>(result))
    {
        return std::nullopt;
    }
    return std::get<skeleton_solver_oracle::read_failure>(result);
}

void add_fault_rows()
{
    for (auto const& row : planted_faults)
    {
        std::string name{"skeleton.oracle_reader.faults."};
        name.append(row.name);
        add_test(name, [row] { check_fault(row); });
    }
}

void check_fault(planted_fault const& row)
{
    std::optional<std::string> const text = replace_line(sample_of(row.file), row.from, row.to);
    ASSERT_TRUE(text.has_value()) << "the sample holds no single line " << row.from.value;
    auto const failure = failure_of(row.file, text.value_or(std::string{}));
    if (!failure)
    {
        ADD_FAILURE() << "the planted file was read";
        return;
    }
    EXPECT_EQ(skeleton_solver_oracle::spell(failure->fault), skeleton_solver_oracle::spell(row.fault));
    EXPECT_EQ(failure->line, row.line);
}

void check_unreadable_files()
{
    std::string const directory{SKELETON_SOLVER_ORACLE_DIRECTORY};
    for (std::string const& path : {directory, directory + "/no_such_file"})
    {
        auto const failure = failure_in(skeleton_solver_oracle::read_text(path));
        if (!failure)
        {
            ADD_FAILURE() << path << " was read";
            continue;
        }
        EXPECT_EQ(skeleton_solver_oracle::spell(failure->fault), "unreadable_file") << path;
        EXPECT_EQ(failure->line, 0) << path;
    }
}

void check_number_forms()
{
    for (std::string_view const refused :
         {"", "+1", ".5", "1.", "01", "1e5", "1E+5", "0x1p3", "infinity", "-nan", "NaN", "1 ", "1e+999", "--1", "-"})
    {
        EXPECT_FALSE(skeleton_solver_oracle::parse_number(refused).has_value()) << refused;
    }
    EXPECT_TRUE(std::signbit(skeleton_solver_oracle::parse_number("-0").value_or(1.0)));
    EXPECT_EQ(skeleton_solver_oracle::parse_number("1e+21").value_or(0), 1e21);
    EXPECT_EQ(skeleton_solver_oracle::parse_number("-2.5e-7").value_or(0), -2.5e-7);
}

void check_count_and_bit_forms()
{
    for (std::string_view const refused : {"", "01", "-1", "+1", "1.0", "2147483648"})
    {
        EXPECT_FALSE(skeleton_solver_oracle::parse_count(refused).has_value()) << refused;
    }
    EXPECT_EQ(skeleton_solver_oracle::parse_count("0").value_or(-1), 0);
    EXPECT_EQ(skeleton_solver_oracle::parse_count("2147483647").value_or(-1), 2147483647);
    for (std::string_view const refused : {"3FF0000000000000", "3ff000000000000", "3ff00000000000000"})
    {
        EXPECT_FALSE(skeleton_solver_oracle::parse_bits(refused).has_value()) << refused;
    }
    EXPECT_EQ(skeleton_solver_oracle::parse_bits("3ff0000000000001").value_or(0), 0x3ff0000000000001U);
}

void check_solved_case()
{
    auto const stepped = read_stepped(sample_solved_case);
    if (!stepped)
    {
        return;
    }
    EXPECT_TRUE(stepped->result.complete);
    EXPECT_EQ(stepped->first_failed_snapshot.value_or(0), 1U);
    EXPECT_EQ(stepped->result.normalisation.to_unit_scale.value, 0.25);
    EXPECT_EQ(stepped->result.normalisation.from_unit_scale.value, 4.0);
    ASSERT_EQ(stepped->result.loop_maps.size(), 1U);
    auto const& map = stepped->result.loop_maps.front();
    std::vector<std::optional<node_id>> const nodes{node_id{0}, std::nullopt, node_id{2}};
    EXPECT_EQ(map.vertex_to_node, nodes);
    ASSERT_EQ(stepped->result.diagnostics.size(), 1U);
    auto const& causality = stepped->result.diagnostics.front().causality;
    if (!causality)
    {
        ADD_FAILURE() << "the diagnostic has no causality";
        return;
    }
    EXPECT_TRUE(causality->oracle == skeleton_solver::causality_oracle::offset);
    EXPECT_TRUE(causality->element_id == (std::variant<edge_id, node_id>{edge_id{3}}));
    EXPECT_EQ(causality->magnitude, 0.5);
}

void check_refused_case()
{
    auto const record = expect_read(skeleton_solver_oracle::read_case(sample_refused_case));
    if (!record)
    {
        return;
    }
    EXPECT_TRUE(record->input.winding == skeleton_solver::winding_policy::as_given);
    EXPECT_FALSE(record->input.noise_floor.has_value());
    EXPECT_EQ(record->input.perceptual_floor ? record->input.perceptual_floor->value : 0.0, 0.5);
    ASSERT_EQ(record->input.loops.size(), 1U);
    EXPECT_EQ(record->input.loops.front().weights, (std::vector<double>{1, 0, 1}));
    ASSERT_TRUE(std::holds_alternative<skeleton_solver::input_refusal>(record->outcome));
    auto const& refusal = std::get<skeleton_solver::input_refusal>(record->outcome);
    EXPECT_TRUE(refusal.kind == skeleton_solver::refusal_kind::weight_not_finite_positive);
    EXPECT_EQ(refusal.loop.value_or(skeleton_solver::loop_index{-1}).value, 0);
    auto const index = refusal.index.value_or(skeleton_solver::input_vertex_index{-1});
    ASSERT_TRUE(std::holds_alternative<skeleton_solver::input_edge_index>(index));
    EXPECT_EQ(std::get<skeleton_solver::input_edge_index>(index).value, 1);
}

void check_case_blocks()
{
    auto const stepped = read_stepped(sample_solved_case);
    if (!stepped)
    {
        return;
    }
    ASSERT_EQ(stepped->snapshots.size(), 2U);
    auto const& first = stepped->snapshots.front();
    auto const& second = stepped->snapshots.back();
    ASSERT_EQ(first.nodes.size(), 3U);
    ASSERT_EQ(second.nodes.size(), 4U);
    ASSERT_EQ(second.edges.size(), 6U);
    ASSERT_EQ(second.interior_edges.size(), 3U);
    EXPECT_EQ(second.nodes[3].position.y, 1.25);
    EXPECT_EQ(second.nodes[3].in_edges.value, (std::vector<edge_id>{edge_id{3}, edge_id{4}, edge_id{5}}));
    EXPECT_FALSE(first.edges[3].target.has_value());
    EXPECT_EQ(second.edges[3].target.value_or(node_id{-1}), node_id{3});
    EXPECT_EQ(second.interior_edges[0].edge_id, edge_id{3});
    EXPECT_EQ(second.interior_edges[0].widdershins_parent.value, edge_id{2});
    EXPECT_FALSE(second.interior_edges[2].max_offset.has_value());
    EXPECT_TRUE(second.interior_edges[2].culled);
    EXPECT_EQ(stepped->result.graph.nodes.size(), 4U);
}

void check_forgetting_blocks()
{
    std::optional<std::string> const three =
        replace_line(sample_solved_case, replaced_line{"snapshots 2 1"}, replacing_text{"snapshots 3 1"});
    std::optional<std::string> const text =
        replace_line(three.value_or(std::string{}), replaced_line{"target 5 3\nend"},
                     replacing_text{"target 5 3\nsnapshot 2 3 5\nout 2 1 2\ntarget 3 -\ntarget 4 -\nend"});
    ASSERT_TRUE(text.has_value());
    auto const stepped = read_stepped(text.value_or(std::string{}));
    if (!stepped)
    {
        return;
    }
    ASSERT_EQ(stepped->snapshots.size(), 3U);
    auto const& third = stepped->snapshots.back();
    EXPECT_EQ(third.nodes.size(), 3U);
    EXPECT_EQ(third.edges.size(), 5U);
    EXPECT_EQ(third.interior_edges.size(), 2U);
    EXPECT_EQ(stepped->snapshots[1].nodes.size(), 4U);
    EXPECT_EQ(stepped->snapshots[1].edges.size(), 6U);

    // Without new records, a carried one still names an edge that the counts have dropped.
    std::optional<std::string> const stale =
        replace_line(three.value_or(std::string{}), replaced_line{"target 5 3\nend"},
                     replacing_text{"target 5 3\nsnapshot 2 3 5\nend"});
    ASSERT_TRUE(stale.has_value());
    auto const failure = failure_in(skeleton_solver_oracle::read_case(stale.value_or(std::string{})));
    if (!failure)
    {
        ADD_FAILURE() << "the stale reference was read";
        return;
    }
    EXPECT_EQ(skeleton_solver_oracle::spell(failure->fault), "out_of_range");
    EXPECT_EQ(failure->line, 33);
}

void check_trace_blocks()
{
    std::optional<std::string> const three =
        replace_line(sample_trace, replaced_line{"boundaries 2"}, replacing_text{"boundaries 3"});
    std::optional<std::string> const text =
        replace_line(three.value_or(std::string{}), replaced_line{"link 5 - -\nend"},
                     replacing_text{"link 5 - -\nboundary 2 3 5 4\ninputs 0\nend"});
    ASSERT_TRUE(text.has_value());
    auto const trace = expect_read(skeleton_solver_oracle::read_trace(text.value_or(std::string{})));
    if (!trace)
    {
        return;
    }
    EXPECT_EQ(trace->num_exterior_edges, 3);
    ASSERT_EQ(trace->boundaries.size(), 3U);
    auto const& first = trace->boundaries[0];
    auto const& second = trace->boundaries[1];
    auto const& third = trace->boundaries[2];
    ASSERT_EQ(first.inputs.size(), 1U);
    EXPECT_EQ(first.inputs[0], (std::vector<edge_id>{edge_id{3}, edge_id{4}, edge_id{5}}));
    ASSERT_EQ(first.links.size(), 3U);
    EXPECT_FALSE(first.links[2].widdershins.has_value());
    ASSERT_EQ(second.positions.size(), 4U);
    EXPECT_EQ(second.positions[3].y, -0.25);
    EXPECT_EQ(second.max_offsets.size(), 3U);
    EXPECT_FALSE(first.accepted.front());
    EXPECT_TRUE(second.accepted.front());
    EXPECT_FALSE(second.links[0].clockwise.has_value());
    EXPECT_EQ(third.positions.size(), 3U);
    EXPECT_EQ(third.max_offsets.size(), 2U);
    EXPECT_EQ(third.accepted.size(), 4U);
    EXPECT_EQ(third.links.size(), 2U);
}

void check_index_entries()
{
    auto const entries = expect_read(skeleton_solver_oracle::read_index(sample_index));
    if (!entries)
    {
        return;
    }
    ASSERT_EQ(entries->size(), 2U);
    auto const& second = entries->back();
    EXPECT_EQ(second.authority.value, "d12");
    EXPECT_TRUE(second.roster == skeleton_solver_oracle::case_roster::known_defect);
    EXPECT_EQ(second.title.value, "Two  Words (holed)");
    EXPECT_EQ(skeleton_solver_oracle::make_case_id(second), "holed_two_words");
    EXPECT_EQ(skeleton_solver_oracle::make_case_path(second), "cases/holed/two_words.case");
    EXPECT_EQ(skeleton_solver_oracle::make_trace_path(second), "cases/holed/two_words.trace");
}

void check_crlf()
{
    std::string case_text;
    std::string trace_text;
    for (char const each : sample_solved_case)
    {
        case_text.append(each == '\n' ? "\r\n" : std::string(1, each));
    }
    for (char const each : sample_trace)
    {
        trace_text.append(each == '\n' ? "\r\n" : std::string(1, each));
    }
    auto const stepped = read_stepped(case_text);
    auto const trace = expect_read(skeleton_solver_oracle::read_trace(trace_text));
    if (!stepped || !trace)
    {
        return;
    }
    EXPECT_EQ(stepped->snapshots.size(), 2U);
    EXPECT_EQ(trace->boundaries.size(), 2U);
}

std::optional<skeleton_solver::stepped_solve_result> read_stepped(std::string_view text)
{
    auto const record = expect_read(skeleton_solver_oracle::read_case(text));
    if (!record)
    {
        return std::nullopt;
    }
    if (!std::holds_alternative<skeleton_solver::stepped_solve_result>(record->outcome))
    {
        ADD_FAILURE() << "the case was refused";
        return std::nullopt;
    }
    return std::get<skeleton_solver::stepped_solve_result>(record->outcome);
}
}
}
