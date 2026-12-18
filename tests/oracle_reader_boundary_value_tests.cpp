#include "expect_read.h"
#include "oracle_reader_boundary_samples.h"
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

#include <optional>
#include <skeleton_solver_oracle/boundary_index.h>
#include <skeleton_solver_oracle/boundary_record.h>
#include <skeleton_solver_oracle/outline_predicate.h>
#include <variant>
#include <vector>

namespace skeleton_solver_tests
{
namespace detail
{
void check_prepared_boundary();
void check_prepared_outcome(skeleton_solver_oracle::boundary_result const& prepared);
void check_solved_polygon(skeleton_solver::canonical_polygon const& polygon);
void check_holed_refused_boundary();
void check_single_refused_boundary();
void check_boundary_index();
}

void add_oracle_reader_boundary_value_tests()
{
    add_test("skeleton.oracle_reader.boundary.prepared", detail::check_prepared_boundary);
    add_test("skeleton.oracle_reader.boundary.holed_refused", detail::check_holed_refused_boundary);
    add_test("skeleton.oracle_reader.boundary.single_refused", detail::check_single_refused_boundary);
    add_test("skeleton.oracle_reader.boundary.index", detail::check_boundary_index);
}

namespace detail
{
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
    EXPECT_EQ(prepared.loop_maps.front().vertex_to_node, nodes);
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
    EXPECT_EQ(polygon.index_remap, remap);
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
    EXPECT_EQ(refusal.loop, std::optional{skeleton_solver::loop_index{1}});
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
}
}
