#include "boundary.h"
#include "boundary_checks.h"
#include "boundary_rows.h"
#include "read_parsed.h"
#include "test_registry.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/normalisation_conversions.h>
#include <skeleton_solver/skeleton_hole_count.h>
#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <optional>
#include <skeleton_solver_oracle/boundary_index.h>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/index_entry.h>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::detail::boundary_outcome;
using skeleton_solver::detail::prepared_boundary;
using skeleton_solver_oracle::index_entry;

void add_corpus_row(index_entry const& entry, std::vector<skeleton_solver_oracle::corpus_outline_entry> const& changed);
void check_prepared_corpus_case(index_entry const& entry);
void check_changed_corpus_case(index_entry const& entry, skeleton_solver::input_refusal const& expected);
void check_solved_case(prepared_boundary const& prepared, skeleton_solver::solve_result const& solved);
void check_unit_vertices(prepared_boundary const& prepared, skeleton_solver::graph const& solved);
void check_leading_diagnostics(prepared_boundary const& prepared,
                               std::vector<skeleton_solver::diagnostic> const& solved);

void add_stage_corpus_rows()
{
    // With no index there is no row, and the manifest's names then go missing.
    std::optional<std::vector<index_entry>> const entries =
        read_parsed("index.txt", skeleton_solver_oracle::read_index);
    std::optional<skeleton_solver_oracle::boundary_index> const boundary =
        read_parsed("boundary/index.txt", skeleton_solver_oracle::read_boundary_index);
    if (!entries || !boundary)
    {
        return;
    }
    for (auto const& entry : *entries)
    {
        add_corpus_row(entry, boundary->corpus_outlines);
    }
}

// A corpus case that a deviation changes is named for it (boundary decision 57).
void add_corpus_row(index_entry const& entry, std::vector<skeleton_solver_oracle::corpus_outline_entry> const& changed)
{
    std::string const id = skeleton_solver_oracle::make_case_id(entry);
    auto const found = std::ranges::find(changed, id, &skeleton_solver_oracle::corpus_outline_entry::case_id);
    if (found == changed.end())
    {
        add_test("skeleton.boundary.corpus." + id, [entry] { check_prepared_corpus_case(entry); });
        return;
    }
    deviation const moved = place_outline(found->holding);
    add_test("skeleton.boundary." + moved.group + "." + id,
             [entry, expected = moved.refusal] { check_changed_corpus_case(entry, expected); });
}

void check_prepared_corpus_case(index_entry const& entry)
{
    std::optional<skeleton_solver_oracle::case_record> const record =
        read_parsed(skeleton_solver_oracle::make_case_path(entry), skeleton_solver_oracle::read_case);
    if (!record)
    {
        return;
    }
    boundary_outcome const outcome = prepare_case(record->input);
    if (std::holds_alternative<skeleton_solver::input_refusal>(record->outcome))
    {
        ASSERT_TRUE(std::holds_alternative<skeleton_solver::input_refusal>(outcome));
        expect_same_refusal(std::get<skeleton_solver::input_refusal>(outcome),
                            std::get<skeleton_solver::input_refusal>(record->outcome));
        return;
    }
    ASSERT_TRUE(std::holds_alternative<prepared_boundary>(outcome));
    check_solved_case(std::get<prepared_boundary>(outcome),
                      std::get<skeleton_solver::stepped_solve_result>(record->outcome).result);
}

void check_changed_corpus_case(index_entry const& entry, skeleton_solver::input_refusal const& expected)
{
    std::optional<skeleton_solver_oracle::case_record> const record =
        read_parsed(skeleton_solver_oracle::make_case_path(entry), skeleton_solver_oracle::read_case);
    if (!record)
    {
        return;
    }
    boundary_outcome const outcome = prepare_case(record->input);
    ASSERT_TRUE(std::holds_alternative<skeleton_solver::input_refusal>(outcome));
    expect_same_refusal(std::get<skeleton_solver::input_refusal>(outcome), expected);
}

void check_solved_case(prepared_boundary const& prepared, skeleton_solver::solve_result const& solved)
{
    expect_same_normalisation(prepared.normalisation, solved.normalisation);
    expect_same_table(prepared.loops, solved.graph.loops);
    expect_same_maps(prepared.loop_maps, solved.loop_maps);
    expect_same_numbers(prepared.weights, solved.graph.exterior_weights);
    EXPECT_EQ(skeleton_solver::count_skeleton_holes(solved.graph) + 1, prepared.loops.size());
    check_unit_vertices(prepared, solved.graph);
    check_leading_diagnostics(prepared, solved.diagnostics);
}

void check_unit_vertices(prepared_boundary const& prepared, skeleton_solver::graph const& solved)
{
    ASSERT_GE(solved.nodes.size(), prepared.vertices.size());
    std::vector<skeleton_solver::vector2> carried_back;
    std::vector<skeleton_solver::vector2> exterior;
    for (std::size_t id = 0; id < prepared.vertices.size(); ++id)
    {
        carried_back.push_back(skeleton_solver::denormalise_position(prepared.normalisation, prepared.vertices[id]));
        exterior.push_back(solved.nodes[id].position);
    }
    expect_same_vertices(carried_back, exterior);
}

void check_leading_diagnostics(prepared_boundary const& prepared,
                               std::vector<skeleton_solver::diagnostic> const& solved)
{
    ASSERT_GE(solved.size(), prepared.diagnostics.size());
    for (std::size_t at = 0; at < solved.size(); ++at)
    {
        if (at < prepared.diagnostics.size())
        {
            EXPECT_EQ(prepared.diagnostics[at].kind, solved[at].kind) << "diagnostic " << at;
            continue;
        }
        EXPECT_NE(solved[at].kind, skeleton_solver::diagnostic_kind::winding_normalised) << "diagnostic " << at;
        EXPECT_NE(solved[at].kind, skeleton_solver::diagnostic_kind::vertices_canonicalised) << "diagnostic " << at;
    }
}
}
