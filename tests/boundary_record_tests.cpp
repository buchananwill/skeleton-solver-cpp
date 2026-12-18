#include "boundary.h"
#include "boundary_checks.h"
#include "boundary_rows.h"
#include "read_parsed.h"
#include "same_bits.h"
#include "test_registry.h"

#include <skeleton_solver/canonical_polygon.h>
#include <skeleton_solver/canonicalise_for_solve.h>
#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <optional>
#include <skeleton_solver_oracle/boundary_index.h>
#include <skeleton_solver_oracle/boundary_record.h>
#include <skeleton_solver_oracle/case_record.h>
#include <span>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::detail::boundary_outcome;
using skeleton_solver::detail::prepared_boundary;
using skeleton_solver_oracle::boundary_case_entry;
using skeleton_solver_oracle::boundary_record;
using skeleton_solver_oracle::boundary_result;
using skeleton_solver_oracle::case_input;

[[nodiscard]] std::optional<boundary_record> read_record(boundary_case_entry const& entry);
void add_record_rows(boundary_case_entry const& entry);
[[nodiscard]] std::optional<deviation> place_record(boundary_record const& record);
[[nodiscard]] bool has_refused_perceptual_floor(case_input const& input);
[[nodiscard]] bool has_refused_noise_floor(case_input const& input);
[[nodiscard]] deviation refuse_everywhere(std::string group, skeleton_solver::refusal_kind kind);
void check_oracle_record(boundary_case_entry const& entry);
void check_oracle_result(prepared_boundary const& prepared, boundary_result const& expected);
void check_deviating_record(boundary_case_entry const& entry, skeleton_solver::input_refusal const& expected);
void check_for_solve(boundary_case_entry const& entry);
void expect_same_canonicalisation(skeleton_solver::canonicalise_outcome const& actual,
                                  skeleton_solver::canonicalise_outcome const& expected);
void expect_same_polygon(skeleton_solver::canonical_polygon const& actual,
                         skeleton_solver::canonical_polygon const& expected);

void add_boundary_record_rows()
{
    std::optional<skeleton_solver_oracle::boundary_index> const index =
        read_parsed("boundary/index.txt", skeleton_solver_oracle::read_boundary_index);
    if (!index)
    {
        return;
    }
    for (auto const& entry : index->cases)
    {
        add_record_rows(entry);
    }
}

std::optional<boundary_record> read_record(boundary_case_entry const& entry)
{
    return read_parsed(skeleton_solver_oracle::make_boundary_case_path(entry),
                       skeleton_solver_oracle::read_boundary_case);
}

// A record that cannot be read gives no row, and the manifest's names then go missing.
void add_record_rows(boundary_case_entry const& entry)
{
    std::optional<boundary_record> const record = read_record(entry);
    if (!record)
    {
        return;
    }
    std::string const id = entry.family.value + "_" + entry.name.value;
    std::optional<deviation> const moved = place_record(*record);
    if (moved)
    {
        add_test("skeleton.boundary." + moved->group + "." + id,
                 [entry, expected = moved->refusal] { check_deviating_record(entry, expected); });
    }
    else
    {
        add_test("skeleton.boundary.oracle." + id, [entry] { check_oracle_record(entry); });
    }
    if (record->for_solve)
    {
        add_test("skeleton.boundary.for_solve." + id, [entry] { check_for_solve(entry); });
    }
}

// Placed by the record's options, its extent refusal and its outline predicates, never by what this library answers.
std::optional<deviation> place_record(boundary_record const& record)
{
    if (has_refused_perceptual_floor(record.input) || has_refused_noise_floor(record.input))
    {
        return refuse_everywhere("diff_04", skeleton_solver::refusal_kind::invalid_option);
    }
    if (std::holds_alternative<skeleton_solver::input_refusal>(record.outcome))
    {
        bool const is_extent = std::get<skeleton_solver::input_refusal>(record.outcome).kind
                               == skeleton_solver::refusal_kind::extent_out_of_range;
        return is_extent
                   ? std::optional{refuse_everywhere("diff_68", skeleton_solver::refusal_kind::extent_out_of_range)}
                   : std::nullopt;
    }
    boundary_result const& result = std::get<boundary_result>(record.outcome);
    return result.outline.empty() ? std::nullopt : std::optional{place_outline(result.outline)};
}

bool has_refused_perceptual_floor(case_input const& input)
{
    return input.perceptual_floor
           && !(std::isfinite(input.perceptual_floor->value) && input.perceptual_floor->value > 0);
}

bool has_refused_noise_floor(case_input const& input)
{
    return input.noise_floor && !(std::isfinite(input.noise_floor->value) && input.noise_floor->value >= 0);
}

deviation refuse_everywhere(std::string group, skeleton_solver::refusal_kind kind)
{
    return deviation{.group = std::move(group),
                     .refusal = {.kind = kind, .loop = std::nullopt, .index = std::nullopt, .detail = {}}};
}

void check_oracle_record(boundary_case_entry const& entry)
{
    std::optional<boundary_record> const record = read_record(entry);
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
    check_oracle_result(std::get<prepared_boundary>(outcome), std::get<boundary_result>(record->outcome));
}

void check_oracle_result(prepared_boundary const& prepared, boundary_result const& expected)
{
    expect_same_normalisation(prepared.normalisation, expected.normalisation);
    expect_same_table(prepared.loops, expected.loops);
    expect_same_maps(prepared.loop_maps, expected.loop_maps);
    expect_same_vertices(prepared.vertices, expected.unit_vertices);
    expect_same_numbers(prepared.weights, expected.weights);
    std::vector<skeleton_solver::diagnostic_kind> kinds;
    std::ranges::transform(prepared.diagnostics, std::back_inserter(kinds), &skeleton_solver::diagnostic::kind);
    EXPECT_EQ(kinds, expected.diagnostics);
}

void check_deviating_record(boundary_case_entry const& entry, skeleton_solver::input_refusal const& expected)
{
    std::optional<boundary_record> const record = read_record(entry);
    if (!record)
    {
        return;
    }
    boundary_outcome const outcome = prepare_case(record->input);
    ASSERT_TRUE(std::holds_alternative<skeleton_solver::input_refusal>(outcome));
    expect_same_refusal(std::get<skeleton_solver::input_refusal>(outcome), expected);
}

void check_for_solve(boundary_case_entry const& entry)
{
    std::optional<boundary_record> const record = read_record(entry);
    if (!record || !record->for_solve)
    {
        return;
    }
    skeleton_solver_oracle::case_loop const& outline = record->input.loops.front();
    std::span<double const> const weights =
        outline.weights ? std::span<double const>{*outline.weights} : std::span<double const>{};
    skeleton_solver::canonicalise_outcome const actual =
        skeleton_solver::canonicalise_for_solve(outline.vertices, weights, record->input.perceptual_floor);
    // The noise floor is no argument of this entry, so only the perceptual floor can deviate here.
    skeleton_solver::canonicalise_outcome const expected =
        has_refused_perceptual_floor(record->input)
            ? skeleton_solver::canonicalise_outcome{refuse_everywhere("diff_04",
                                                                      skeleton_solver::refusal_kind::invalid_option)
                                                        .refusal}
            : *record->for_solve;
    expect_same_canonicalisation(actual, expected);
}

void expect_same_canonicalisation(skeleton_solver::canonicalise_outcome const& actual,
                                  skeleton_solver::canonicalise_outcome const& expected)
{
    ASSERT_EQ(actual.index(), expected.index());
    if (std::holds_alternative<skeleton_solver::input_refusal>(expected))
    {
        expect_same_refusal(std::get<skeleton_solver::input_refusal>(actual),
                            std::get<skeleton_solver::input_refusal>(expected));
        return;
    }
    expect_same_polygon(std::get<skeleton_solver::canonical_polygon>(actual),
                        std::get<skeleton_solver::canonical_polygon>(expected));
}

void expect_same_polygon(skeleton_solver::canonical_polygon const& actual,
                         skeleton_solver::canonical_polygon const& expected)
{
    expect_same_vertices(actual.vertices, expected.vertices);
    EXPECT_EQ(actual.removed.value, expected.removed.value);
    EXPECT_TRUE(have_same_number("actual.max_deviation", "expected.max_deviation", actual.max_deviation,
                                 expected.max_deviation));
    EXPECT_EQ(actual.index_remap, expected.index_remap);
    EXPECT_EQ(actual.pinned.value, expected.pinned.value);
    EXPECT_EQ(actual.pinned_under_floor.value, expected.pinned_under_floor.value);
}
}
