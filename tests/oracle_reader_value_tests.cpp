#include "expect_read.h"
#include "oracle_reader_samples.h"
#include "planted_text.h"
#include "suites.h"
#include "test_registry.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/loop_map.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/winding_policy.h>

#include <gtest/gtest.h>

#include <optional>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/index_entry.h>
#include <skeleton_solver_oracle/read_fault.h>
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

void check_solved_case();
void check_refused_case();
void check_case_blocks();
void check_forgetting_blocks();
void check_stale_reference();
void check_trace_blocks();
void check_index_entries();
void check_crlf();
[[nodiscard]] std::optional<std::string> make_third_snapshot(replacing_text ending);
[[nodiscard]] std::string make_crlf(std::string_view text);
[[nodiscard]] std::optional<skeleton_solver::stepped_solve_result> read_stepped(std::string_view text);
}

void add_oracle_reader_value_tests()
{
    add_test("skeleton.oracle_reader.case.solved", detail::check_solved_case);
    add_test("skeleton.oracle_reader.case.refused", detail::check_refused_case);
    add_test("skeleton.oracle_reader.blocks.add_and_change", detail::check_case_blocks);
    add_test("skeleton.oracle_reader.blocks.forget", detail::check_forgetting_blocks);
    add_test("skeleton.oracle_reader.blocks.stale_reference", detail::check_stale_reference);
    add_test("skeleton.oracle_reader.blocks.trace", detail::check_trace_blocks);
    add_test("skeleton.oracle_reader.index.planted", detail::check_index_entries);
    add_test("skeleton.oracle_reader.crlf.case_and_trace", detail::check_crlf);
}

namespace detail
{
void check_solved_case()
{
    std::optional<skeleton_solver::stepped_solve_result> const stepped = read_stepped(sample_solved_case);
    if (!stepped)
    {
        return;
    }
    EXPECT_TRUE(stepped->result.complete);
    EXPECT_EQ(stepped->first_failed_snapshot.value_or(0), 1U);
    EXPECT_EQ(stepped->result.normalisation.to_unit_scale.value, 0.25);
    EXPECT_EQ(stepped->result.normalisation.from_unit_scale.value, 4.0);
    ASSERT_EQ(stepped->result.loop_maps.size(), 1U);
    skeleton_solver::loop_map const& map = stepped->result.loop_maps.front();
    std::vector<std::optional<node_id>> const nodes{node_id{0}, std::nullopt, node_id{2}};
    EXPECT_EQ(map.vertex_to_node, nodes);
    ASSERT_EQ(stepped->result.diagnostics.size(), 1U);
    std::optional<skeleton_solver::causality_detail> const& causality = stepped->result.diagnostics.front().causality;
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
    std::optional<skeleton_solver_oracle::case_record> const record =
        expect_read(skeleton_solver_oracle::read_case(sample_refused_case));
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
    ASSERT_TRUE(refusal.index.has_value());
    EXPECT_TRUE(std::holds_alternative<skeleton_solver::input_edge_index>(*refusal.index));
    EXPECT_EQ(std::get<skeleton_solver::input_edge_index>(*refusal.index).value, 1);
}

void check_case_blocks()
{
    std::optional<skeleton_solver::stepped_solve_result> const stepped = read_stepped(sample_solved_case);
    if (!stepped)
    {
        return;
    }
    ASSERT_EQ(stepped->snapshots.size(), 2U);
    skeleton_solver::graph const& first = stepped->snapshots.front();
    skeleton_solver::graph const& second = stepped->snapshots.back();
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
    std::optional<std::string> const text =
        make_third_snapshot(replacing_text{"target 5 3\nsnapshot 2 3 5\nout 2 1 2\ntarget 3 -\ntarget 4 -\nend"});
    if (!text)
    {
        ADD_FAILURE() << "the sample holds no single such line";
        return;
    }
    std::optional<skeleton_solver::stepped_solve_result> const stepped = read_stepped(*text);
    if (!stepped)
    {
        return;
    }
    ASSERT_EQ(stepped->snapshots.size(), 3U);
    skeleton_solver::graph const& third = stepped->snapshots.back();
    EXPECT_EQ(third.nodes.size(), 3U);
    EXPECT_EQ(third.edges.size(), 5U);
    EXPECT_EQ(third.interior_edges.size(), 2U);
    EXPECT_EQ(stepped->snapshots[1].nodes.size(), 4U);
    EXPECT_EQ(stepped->snapshots[1].edges.size(), 6U);
}

// Without new records, a carried one still names an edge that the counts have dropped.
void check_stale_reference()
{
    std::optional<std::string> const text = make_third_snapshot(replacing_text{"target 5 3\nsnapshot 2 3 5\nend"});
    if (!text)
    {
        ADD_FAILURE() << "the sample holds no single such line";
        return;
    }
    EXPECT_TRUE(has_fault(get_failure(skeleton_solver_oracle::read_case(*text)),
                          skeleton_solver_oracle::read_fault::out_of_range, 33));
}

void check_trace_blocks()
{
    std::optional<std::string> const three =
        replace_lines(sample_trace, replaced_lines{"boundaries 2"}, replacing_text{"boundaries 3"});
    if (!three)
    {
        ADD_FAILURE() << "the sample holds no single such line";
        return;
    }
    std::optional<std::string> const text = replace_lines(
        *three, replaced_lines{"link 5 - -\nend"}, replacing_text{"link 5 - -\nboundary 2 3 5 4\ninputs 0\nend"});
    if (!text)
    {
        ADD_FAILURE() << "the sample holds no single such line";
        return;
    }
    std::optional<skeleton_solver_oracle::trace> const trace = expect_read(skeleton_solver_oracle::read_trace(*text));
    if (!trace)
    {
        return;
    }
    EXPECT_EQ(trace->num_exterior_edges, 3);
    ASSERT_EQ(trace->boundaries.size(), 3U);
    skeleton_solver_oracle::boundary const& first = trace->boundaries[0];
    skeleton_solver_oracle::boundary const& second = trace->boundaries[1];
    skeleton_solver_oracle::boundary const& third = trace->boundaries[2];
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
    std::optional<std::vector<skeleton_solver_oracle::index_entry>> const entries =
        expect_read(skeleton_solver_oracle::read_index(sample_index));
    if (!entries)
    {
        return;
    }
    ASSERT_EQ(entries->size(), 2U);
    skeleton_solver_oracle::index_entry const& second = entries->back();
    EXPECT_EQ(second.authority.value, "d12");
    EXPECT_TRUE(second.roster == skeleton_solver_oracle::case_roster::known_defect);
    EXPECT_EQ(second.title.value, "Two  Words (holed)");
    EXPECT_EQ(skeleton_solver_oracle::make_case_id(second), "holed_two_words");
    EXPECT_EQ(skeleton_solver_oracle::make_case_path(second), "cases/holed/two_words.case");
    EXPECT_EQ(skeleton_solver_oracle::make_trace_path(second), "cases/holed/two_words.trace");
}

void check_crlf()
{
    std::string const case_text = make_crlf(sample_solved_case);
    std::string const trace_text = make_crlf(sample_trace);
    std::optional<skeleton_solver::stepped_solve_result> const stepped = read_stepped(case_text);
    std::optional<skeleton_solver_oracle::trace> const trace =
        expect_read(skeleton_solver_oracle::read_trace(trace_text));
    if (!stepped || !trace)
    {
        return;
    }
    EXPECT_EQ(stepped->snapshots.size(), 2U);
    EXPECT_EQ(trace->boundaries.size(), 2U);
}

std::optional<std::string> make_third_snapshot(replacing_text ending)
{
    std::optional<std::string> const three =
        replace_lines(sample_solved_case, replaced_lines{"snapshots 2 1"}, replacing_text{"snapshots 3 1"});
    if (!three)
    {
        return std::nullopt;
    }
    return replace_lines(*three, replaced_lines{"target 5 3\nend"}, ending);
}

std::string make_crlf(std::string_view text)
{
    std::string converted;
    for (auto const& each : text)
    {
        converted.append(each == '\n' ? "\r\n" : std::string(1, each));
    }
    return converted;
}

std::optional<skeleton_solver::stepped_solve_result> read_stepped(std::string_view text)
{
    std::optional<skeleton_solver_oracle::case_record> const record =
        expect_read(skeleton_solver_oracle::read_case(text));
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
