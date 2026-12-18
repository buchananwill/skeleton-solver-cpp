#include "corpus_path.h"
#include "expect_read.h"
#include "oracle_reader_boundary_samples.h"
#include "planted_text.h"
#include "suites.h"
#include "test_registry.h"

#include <skeleton_solver/canonical_polygon.h>
#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/loop_map.h>
#include <skeleton_solver/winding_policy.h>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <optional>
#include <skeleton_solver_oracle/boundary_index.h>
#include <skeleton_solver_oracle/boundary_record.h>
#include <skeleton_solver_oracle/outline_predicate.h>
#include <skeleton_solver_oracle/read_fault.h>
#include <skeleton_solver_oracle/read_result.h>
#include <skeleton_solver_oracle/read_text.h>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace skeleton_solver_tests
{
namespace detail
{
using skeleton_solver_oracle::read_fault;

enum class planted_boundary_file { prepared, index };

struct planted_boundary_fault
{
    std::string_view name;
    planted_boundary_file file{};
    replaced_lines from;
    replacing_text to;
    read_fault fault{};
    int line{};
};

void check_committed_boundary();
void check_committed_boundary_case(skeleton_solver_oracle::boundary_case_entry const& entry);
void check_prepared_boundary();
void check_prepared_outcome(skeleton_solver_oracle::boundary_result const& prepared);
void check_solved_polygon(skeleton_solver::canonical_polygon const& polygon);
void check_holed_refused_boundary();
void check_single_refused_boundary();
void check_boundary_index();
void add_boundary_fault_rows();
void check_boundary_fault(planted_boundary_fault row);

inline constexpr std::size_t committed_boundary_count = 354;

inline constexpr std::array<planted_boundary_fault, 18> planted_boundary_faults{{
    {.name = "format_of_a_case",
     .file = planted_boundary_file::prepared,
     .from = replaced_lines{"skeleton_boundary 1"},
     .to = replacing_text{"skeleton_case 1"},
     .fault = read_fault::wrong_format,
     .line = 1},
    {.name = "outcome_of_a_case",
     .file = planted_boundary_file::prepared,
     .from = replaced_lines{"outcome prepared"},
     .to = replacing_text{"outcome solved"},
     .fault = read_fault::invalid_value,
     .line = 12},
    {.name = "table_without_a_loop",
     .file = planted_boundary_file::prepared,
     .from = replaced_lines{"loop_table 1\nloop_span 0 0 3"},
     .to = replacing_text{"loop_table 0"},
     .fault = read_fault::inconsistent_count,
     .line = 14},
    {.name = "span_beyond_input",
     .file = planted_boundary_file::prepared,
     .from = replaced_lines{"loop_span 0 0 3"},
     .to = replacing_text{"loop_span 0 0 5"},
     .fault = read_fault::out_of_range,
     .line = 15},
    {.name = "span_leaves_a_gap",
     .file = planted_boundary_file::prepared,
     .from = replaced_lines{"loop_span 0 0 3"},
     .to = replacing_text{"loop_span 0 1 2"},
     .fault = read_fault::out_of_range,
     .line = 15},
    {.name = "node_beyond_vertices",
     .file = planted_boundary_file::prepared,
     .from = replaced_lines{"vertex_to_node 0 4 2 1 - 0"},
     .to = replacing_text{"vertex_to_node 0 4 3 1 - 0"},
     .fault = read_fault::out_of_range,
     .line = 16},
    {.name = "unit_vertex_missing",
     .file = planted_boundary_file::prepared,
     .from = replaced_lines{"unit_vertex 2 -0.5 -0.25"},
     .to = replacing_text{""},
     .fault = read_fault::inconsistent_count,
     .line = 21},
    {.name = "weights_short",
     .file = planted_boundary_file::prepared,
     .from = replaced_lines{"exterior_weights 3 3 2 1"},
     .to = replacing_text{"exterior_weights 2 3 2"},
     .fault = read_fault::inconsistent_count,
     .line = 22},
    {.name = "diagnostic_unknown",
     .file = planted_boundary_file::prepared,
     .from = replaced_lines{"diagnostic 1 winding_normalised"},
     .to = replacing_text{"diagnostic 1 winding"},
     .fault = read_fault::invalid_value,
     .line = 25},
    {.name = "predicate_unknown",
     .file = planted_boundary_file::prepared,
     .from = replaced_lines{"outline 2 crossing contact"},
     .to = replacing_text{"outline 2 crossing touch"},
     .fault = read_fault::invalid_value,
     .line = 26},
    {.name = "remap_beyond_survivors",
     .file = planted_boundary_file::prepared,
     .from = replaced_lines{"for_solve_remap 4 0 1 - 2"},
     .to = replacing_text{"for_solve_remap 4 0 1 - 3"},
     .fault = read_fault::out_of_range,
     .line = 31},
    {.name = "remap_short",
     .file = planted_boundary_file::prepared,
     .from = replaced_lines{"for_solve_remap 4 0 1 - 2"},
     .to = replacing_text{"for_solve_remap 3 0 1 2"},
     .fault = read_fault::inconsistent_count,
     .line = 31},
    {.name = "for_solve_missing",
     .file = planted_boundary_file::prepared,
     .from = replaced_lines{"for_solve solved 3 1 0.25 2 4\nfor_solve_vertex 0 -0.5 -0.5\nfor_solve_vertex 1 -0.5 0.5\n"
                            "for_solve_vertex 2 0.5 0.75\nfor_solve_remap 4 0 1 - 2"},
     .to = replacing_text{""},
     .fault = read_fault::unexpected_record,
     .line = 27},
    {.name = "blocking_out_of_order",
     .file = planted_boundary_file::index,
     .from = replaced_lines{"blocking step_failure 1"},
     .to = replacing_text{"blocking unresolved_edges 1"},
     .fault = read_fault::unexpected_record,
     .line = 7},
    {.name = "blocking_missing",
     .file = planted_boundary_file::index,
     .from = replaced_lines{"blocking holed_unculled_self_loop 0"},
     .to = replacing_text{""},
     .fault = read_fault::inconsistent_count,
     .line = 17},
    {.name = "outline_without_predicate",
     .file = planted_boundary_file::index,
     .from = replaced_lines{"corpus_outline single two_words 2 degenerate zero_perimeter"},
     .to = replacing_text{"corpus_outline single two_words 0"},
     .fault = read_fault::inconsistent_count,
     .line = 18},
    {.name = "case_count",
     .file = planted_boundary_file::index,
     .from = replaced_lines{"cases 2"},
     .to = replacing_text{"cases 3"},
     .fault = read_fault::inconsistent_count,
     .line = 19},
    {.name = "family_leaves_directory",
     .file = planted_boundary_file::index,
     .from = replaced_lines{"case extent second_case"},
     .to = replacing_text{"case ../extent second_case"},
     .fault = read_fault::invalid_value,
     .line = 21},
}};
}

void add_oracle_reader_boundary_tests()
{
    add_test("skeleton.oracle_reader.boundary.committed", detail::check_committed_boundary);
    add_test("skeleton.oracle_reader.boundary.prepared", detail::check_prepared_boundary);
    add_test("skeleton.oracle_reader.boundary.holed_refused", detail::check_holed_refused_boundary);
    add_test("skeleton.oracle_reader.boundary.single_refused", detail::check_single_refused_boundary);
    add_test("skeleton.oracle_reader.boundary.index", detail::check_boundary_index);
    detail::add_boundary_fault_rows();
}

namespace detail
{
void check_committed_boundary()
{
    std::optional<std::string> const text =
        expect_read(skeleton_solver_oracle::read_text(make_corpus_path("boundary/index.txt")));
    if (!text)
    {
        return;
    }
    std::optional<skeleton_solver_oracle::boundary_index> const index =
        expect_read(skeleton_solver_oracle::read_boundary_index(*text));
    if (!index)
    {
        return;
    }
    EXPECT_EQ(index->cases.size(), committed_boundary_count);
    for (auto const& entry : index->cases)
    {
        check_committed_boundary_case(entry);
    }
}

void check_committed_boundary_case(skeleton_solver_oracle::boundary_case_entry const& entry)
{
    std::string const path = skeleton_solver_oracle::make_boundary_case_path(entry);
    SCOPED_TRACE(path);
    std::optional<std::string> const text = expect_read(skeleton_solver_oracle::read_text(make_corpus_path(path)));
    if (!text)
    {
        return;
    }
    std::optional<skeleton_solver_oracle::boundary_record> const record =
        expect_read(skeleton_solver_oracle::read_boundary_case(*text));
    if (!record)
    {
        return;
    }
    EXPECT_EQ(record->for_solve.has_value(), record->input.loops.size() == 1);
}

void check_prepared_boundary()
{
    std::optional<skeleton_solver_oracle::boundary_record> const record =
        expect_read(skeleton_solver_oracle::read_boundary_case(sample_prepared_boundary));
    if (!record)
    {
        return;
    }
    ASSERT_EQ(record->input.loops.size(), 1U);
    EXPECT_EQ(record->input.loops.front().vertices.size(), 4U);
    ASSERT_TRUE(std::holds_alternative<skeleton_solver_oracle::boundary_result>(record->outcome));
    check_prepared_outcome(std::get<skeleton_solver_oracle::boundary_result>(record->outcome));
    ASSERT_TRUE(record->for_solve.has_value());
    ASSERT_TRUE(std::holds_alternative<skeleton_solver::canonical_polygon>(*record->for_solve));
    check_solved_polygon(std::get<skeleton_solver::canonical_polygon>(*record->for_solve));
}

void check_prepared_outcome(skeleton_solver_oracle::boundary_result const& prepared)
{
    using skeleton_solver::diagnostic_kind;
    using skeleton_solver::node_id;
    using skeleton_solver_oracle::outline_predicate;
    EXPECT_EQ(prepared.normalisation.centre.x, 4.0);
    EXPECT_EQ(prepared.normalisation.centre.y, 2.0);
    EXPECT_EQ(prepared.normalisation.to_unit_scale.value, 0.125);
    EXPECT_EQ(prepared.normalisation.from_unit_scale.value, 8.0);
    EXPECT_FALSE(prepared.normalisation.degenerate_extent);
    ASSERT_EQ(prepared.loops.size(), 1U);
    EXPECT_EQ(prepared.loops.front().start.value, 0);
    EXPECT_EQ(prepared.loops.front().count, 3);
    ASSERT_EQ(prepared.loop_maps.size(), 1U);
    std::vector<std::optional<node_id>> const nodes{node_id{2}, node_id{1}, std::nullopt, node_id{0}};
    EXPECT_TRUE(prepared.loop_maps.front().vertex_to_node == nodes);
    ASSERT_EQ(prepared.loop_maps.front().edge_to_edge.size(), 4U);
    EXPECT_EQ(prepared.loop_maps.front().edge_to_edge.back().value, 2);
    EXPECT_TRUE(prepared.loop_maps.front().reversed);
    ASSERT_EQ(prepared.unit_vertices.size(), 3U);
    EXPECT_EQ(prepared.unit_vertices.back().x, -0.5);
    EXPECT_EQ(prepared.unit_vertices.back().y, -0.25);
    EXPECT_EQ(prepared.weights, (std::vector<double>{3.0, 2.0, 1.0}));
    EXPECT_EQ(prepared.diagnostics, (std::vector<diagnostic_kind>{diagnostic_kind::vertices_canonicalised,
                                                                  diagnostic_kind::winding_normalised}));
    EXPECT_EQ(prepared.outline,
              (std::vector<outline_predicate>{outline_predicate::crossing, outline_predicate::contact}));
}

void check_solved_polygon(skeleton_solver::canonical_polygon const& polygon)
{
    using skeleton_solver::canonical_vertex_index;
    ASSERT_EQ(polygon.vertices.size(), 3U);
    EXPECT_EQ(polygon.vertices.back().x, 0.5);
    EXPECT_EQ(polygon.vertices.back().y, 0.75);
    EXPECT_EQ(polygon.removed.value, 1);
    EXPECT_EQ(polygon.max_deviation, 0.25);
    EXPECT_EQ(polygon.pinned.value, 2);
    EXPECT_EQ(polygon.pinned_under_floor.value, 4);
    std::vector<std::optional<canonical_vertex_index>> const remap{canonical_vertex_index{0}, canonical_vertex_index{1},
                                                                   std::nullopt, canonical_vertex_index{2}};
    EXPECT_TRUE(polygon.index_remap == remap);
}

void check_holed_refused_boundary()
{
    std::optional<skeleton_solver_oracle::boundary_record> const record =
        expect_read(skeleton_solver_oracle::read_boundary_case(sample_holed_refused_boundary));
    if (!record)
    {
        return;
    }
    EXPECT_EQ(record->input.winding, skeleton_solver::winding_policy::as_given);
    EXPECT_FALSE(record->for_solve.has_value());
    ASSERT_TRUE(std::holds_alternative<skeleton_solver::input_refusal>(record->outcome));
    auto const& refusal = std::get<skeleton_solver::input_refusal>(record->outcome);
    EXPECT_EQ(refusal.kind, skeleton_solver::refusal_kind::loop_conflict);
    EXPECT_TRUE(refusal.loop == std::optional{skeleton_solver::loop_index{1}});
    EXPECT_FALSE(refusal.index.has_value());
}

void check_single_refused_boundary()
{
    std::optional<skeleton_solver_oracle::boundary_record> const record =
        expect_read(skeleton_solver_oracle::read_boundary_case(sample_single_refused_boundary));
    if (!record)
    {
        return;
    }
    ASSERT_TRUE(std::holds_alternative<skeleton_solver::input_refusal>(record->outcome));
    EXPECT_EQ(std::get<skeleton_solver::input_refusal>(record->outcome).kind,
              skeleton_solver::refusal_kind::extent_out_of_range);
    ASSERT_TRUE(record->for_solve.has_value());
    ASSERT_TRUE(std::holds_alternative<skeleton_solver::input_refusal>(*record->for_solve));
    auto const& refusal = std::get<skeleton_solver::input_refusal>(*record->for_solve);
    EXPECT_EQ(refusal.kind, skeleton_solver::refusal_kind::weight_not_finite_positive);
    ASSERT_TRUE(refusal.index.has_value());
    ASSERT_TRUE(std::holds_alternative<skeleton_solver::input_edge_index>(*refusal.index));
    EXPECT_EQ(std::get<skeleton_solver::input_edge_index>(*refusal.index).value, 2);
}

void check_boundary_index()
{
    using skeleton_solver_oracle::outline_predicate;
    std::optional<skeleton_solver_oracle::boundary_index> const index =
        expect_read(skeleton_solver_oracle::read_boundary_index(sample_boundary_index));
    if (!index)
    {
        return;
    }
    ASSERT_EQ(index->blocking.size(), 13U);
    EXPECT_EQ(index->blocking[2].kind, skeleton_solver::diagnostic_kind::step_failure);
    EXPECT_TRUE(index->blocking[2].blocking);
    EXPECT_FALSE(index->blocking.back().blocking);
    ASSERT_EQ(index->corpus_outlines.size(), 1U);
    EXPECT_EQ(index->corpus_outlines.front().case_id, "single_two_words");
    EXPECT_EQ(index->corpus_outlines.front().holding,
              (std::vector<outline_predicate>{outline_predicate::degenerate, outline_predicate::zero_perimeter}));
    ASSERT_EQ(index->cases.size(), 2U);
    EXPECT_EQ(skeleton_solver_oracle::make_boundary_case_path(index->cases.back()),
              "boundary/extent/second_case.boundary");
}

void add_boundary_fault_rows()
{
    for (auto const& row : planted_boundary_faults)
    {
        std::string name{"skeleton.oracle_reader.boundary_faults."};
        name.append(row.name);
        add_test(name, [row] { check_boundary_fault(row); });
    }
}

void check_boundary_fault(planted_boundary_fault row)
{
    bool const is_index = row.file == planted_boundary_file::index;
    std::optional<std::string> const planted =
        replace_lines(is_index ? sample_boundary_index : sample_prepared_boundary, row.from, row.to);
    ASSERT_TRUE(planted.has_value()) << "the sample holds no one run of these lines";
    std::optional<skeleton_solver_oracle::read_failure> const found =
        is_index ? get_failure(skeleton_solver_oracle::read_boundary_index(*planted))
                 : get_failure(skeleton_solver_oracle::read_boundary_case(*planted));
    EXPECT_TRUE(has_fault(found, row.fault, row.line));
}
}
}
