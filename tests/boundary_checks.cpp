#include "boundary_checks.h"

#include "boundary.h"
#include "same_bits.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/hole.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/loop_map.h>
#include <skeleton_solver/normalisation.h>
#include <skeleton_solver/solve_options.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <optional>
#include <set>
#include <skeleton_solver_oracle/boundary_record.h>
#include <skeleton_solver_oracle/case_record.h>
#include <span>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::detail::boundary_outcome;
using skeleton_solver::detail::prepared_boundary;

// canonicalisation.ts SKELETON_NOISE_FLOOR, stated here so that the library's default is not its own expectation.
inline constexpr double upstream_default_floor = 1e-6;

[[nodiscard]] boundary_outcome prepare_once(skeleton_solver_oracle::case_input const& input);
void expect_same_preparation(boundary_outcome const& actual, boundary_outcome const& expected);
[[nodiscard]] skeleton_solver_oracle::boundary_result view_result(prepared_boundary const& prepared);
void check_floor(prepared_boundary const& prepared, skeleton_solver_oracle::case_input const& input);
void check_invariants(prepared_boundary const& prepared);
void check_table_tiles(prepared_boundary const& prepared);
void check_map_in_span(skeleton_solver::loop_map const& map, skeleton_solver::loop span);
void check_weights(std::span<double const> weights);

boundary_outcome prepare_case(skeleton_solver_oracle::case_input const& input)
{
    boundary_outcome first = prepare_once(input);
    expect_same_preparation(prepare_once(input), first);
    if (std::holds_alternative<prepared_boundary>(first))
    {
        check_invariants(std::get<prepared_boundary>(first));
        check_floor(std::get<prepared_boundary>(first), input);
    }
    return first;
}

boundary_outcome prepare_once(skeleton_solver_oracle::case_input const& input)
{
    std::vector<skeleton_solver::hole> holes;
    for (std::size_t at = 1; at < input.loops.size(); ++at)
    {
        holes.push_back({.vertices = input.loops[at].vertices, .weights = view_weights(input.loops[at])});
    }
    skeleton_solver::solve_options const options{.weights = view_weights(input.loops.front()),
                                                 .holes = holes,
                                                 .perceptual_floor = input.perceptual_floor,
                                                 .noise_floor = input.noise_floor,
                                                 .winding = input.winding};
    return skeleton_solver::detail::prepare_boundary(input.loops.front().vertices, options);
}

std::span<double const> view_weights(skeleton_solver_oracle::case_loop const& given)
{
    return given.weights ? std::span<double const>{*given.weights} : std::span<double const>{};
}

void expect_same_preparation(boundary_outcome const& actual, boundary_outcome const& expected)
{
    ASSERT_EQ(actual.index(), expected.index());
    if (std::holds_alternative<skeleton_solver::input_refusal>(expected))
    {
        expect_same_refusal(std::get<skeleton_solver::input_refusal>(actual),
                            std::get<skeleton_solver::input_refusal>(expected));
        return;
    }
    auto const& left = std::get<prepared_boundary>(actual);
    auto const& right = std::get<prepared_boundary>(expected);
    expect_same_result(left, view_result(right));
    EXPECT_TRUE(have_same_number("actual.perceptual_floor", "expected.perceptual_floor", left.perceptual_floor.value,
                                 right.perceptual_floor.value));
}

skeleton_solver_oracle::boundary_result view_result(prepared_boundary const& prepared)
{
    std::vector<skeleton_solver::diagnostic_kind> kinds;
    std::ranges::transform(prepared.diagnostics, std::back_inserter(kinds), &skeleton_solver::diagnostic::kind);
    return skeleton_solver_oracle::boundary_result{.normalisation = prepared.normalisation,
                                                   .loops = prepared.loops,
                                                   .loop_maps = prepared.loop_maps,
                                                   .unit_vertices = prepared.vertices,
                                                   .weights = prepared.weights,
                                                   .diagnostics = std::move(kinds),
                                                   .outline = {}};
}

void expect_same_result(prepared_boundary const& actual, skeleton_solver_oracle::boundary_result const& expected)
{
    expect_same_normalisation(actual.normalisation, expected.normalisation);
    expect_same_table(actual.loops, expected.loops);
    expect_same_maps(actual.loop_maps, expected.loop_maps);
    expect_same_vertices(actual.vertices, expected.unit_vertices);
    expect_same_numbers(actual.weights, expected.weights);
    std::vector<skeleton_solver::diagnostic_kind> const kinds = view_result(actual).diagnostics;
    EXPECT_EQ(kinds, expected.diagnostics);
}

void check_floor(prepared_boundary const& prepared, skeleton_solver_oracle::case_input const& input)
{
    double const expected = input.perceptual_floor ? input.perceptual_floor->value : upstream_default_floor;
    EXPECT_TRUE(have_same_number("actual.perceptual_floor", "expected.perceptual_floor",
                                 prepared.perceptual_floor.value, expected));
}

void check_invariants(prepared_boundary const& prepared)
{
    check_table_tiles(prepared);
    ASSERT_EQ(prepared.loop_maps.size(), prepared.loops.size());
    for (std::size_t at = 0; at < prepared.loops.size(); ++at)
    {
        check_map_in_span(prepared.loop_maps[at], prepared.loops[at]);
    }
    check_weights(prepared.weights);
}

void check_table_tiles(prepared_boundary const& prepared)
{
    int next = 0;
    for (auto const& span : prepared.loops)
    {
        EXPECT_EQ(span.start.value, next);
        EXPECT_GE(span.count, 3);
        next += span.count;
    }
    EXPECT_EQ(prepared.vertices.size(), static_cast<std::size_t>(next));
    EXPECT_EQ(prepared.weights.size(), static_cast<std::size_t>(next));
}

void check_map_in_span(skeleton_solver::loop_map const& map, skeleton_solver::loop span)
{
    int const end = span.start.value + span.count;
    std::set<int> nodes;
    for (auto const& node : map.vertex_to_node)
    {
        if (!node)
        {
            continue;
        }
        EXPECT_GE(node->value, span.start.value);
        EXPECT_LT(node->value, end);
        EXPECT_TRUE(nodes.insert(node->value).second) << "two caller vertices share node " << node->value;
    }
    for (auto const& edge : map.edge_to_edge)
    {
        EXPECT_GE(edge.value, span.start.value);
        EXPECT_LT(edge.value, end);
    }
}

void check_weights(std::span<double const> weights)
{
    ASSERT_FALSE(weights.empty());
    for (auto const& weight : weights)
    {
        EXPECT_TRUE(std::isfinite(weight) && weight >= 1) << weight;
    }
    EXPECT_EQ(*std::ranges::min_element(weights), 1.0);
}

skeleton_solver::input_refusal make_expected_refusal(skeleton_solver::refusal_kind kind,
                                                     std::optional<skeleton_solver::loop_index> loop)
{
    return skeleton_solver::input_refusal{.kind = kind, .loop = loop, .index = std::nullopt, .detail = {}};
}

void expect_same_refusal(skeleton_solver::input_refusal const& actual, skeleton_solver::input_refusal const& expected)
{
    EXPECT_EQ(actual.kind, expected.kind);
    EXPECT_EQ(actual.loop, expected.loop);
    EXPECT_EQ(actual.index, expected.index);
}

void expect_same_vertices(std::span<skeleton_solver::vector2 const> actual,
                          std::span<skeleton_solver::vector2 const> expected)
{
    ASSERT_EQ(actual.size(), expected.size());
    for (std::size_t at = 0; at < expected.size(); ++at)
    {
        EXPECT_TRUE(have_same_number("actual.x", "expected.x", actual[at].x, expected[at].x)) << "vertex " << at;
        EXPECT_TRUE(have_same_number("actual.y", "expected.y", actual[at].y, expected[at].y)) << "vertex " << at;
    }
}

void expect_same_numbers(std::span<double const> actual, std::span<double const> expected)
{
    ASSERT_EQ(actual.size(), expected.size());
    for (std::size_t at = 0; at < expected.size(); ++at)
    {
        EXPECT_TRUE(have_same_number("actual", "expected", actual[at], expected[at])) << "number " << at;
    }
}

void expect_same_normalisation(skeleton_solver::normalisation actual, skeleton_solver::normalisation expected)
{
    expect_same_vertices(std::array{actual.centre}, std::array{expected.centre});
    EXPECT_TRUE(have_same_number("actual.to_unit_scale", "expected.to_unit_scale", actual.to_unit_scale.value,
                                 expected.to_unit_scale.value));
    EXPECT_TRUE(have_same_number("actual.from_unit_scale", "expected.from_unit_scale", actual.from_unit_scale.value,
                                 expected.from_unit_scale.value));
    EXPECT_EQ(actual.degenerate_extent, expected.degenerate_extent);
}

void expect_same_table(std::span<skeleton_solver::loop const> actual, std::span<skeleton_solver::loop const> expected)
{
    ASSERT_EQ(actual.size(), expected.size());
    for (std::size_t at = 0; at < expected.size(); ++at)
    {
        EXPECT_EQ(actual[at].start.value, expected[at].start.value) << "loop " << at;
        EXPECT_EQ(actual[at].count, expected[at].count) << "loop " << at;
    }
}

void expect_same_maps(std::span<skeleton_solver::loop_map const> actual,
                      std::span<skeleton_solver::loop_map const> expected)
{
    ASSERT_EQ(actual.size(), expected.size());
    for (std::size_t at = 0; at < expected.size(); ++at)
    {
        EXPECT_EQ(actual[at].vertex_to_node, expected[at].vertex_to_node) << "loop " << at;
        EXPECT_EQ(actual[at].edge_to_edge, expected[at].edge_to_edge) << "loop " << at;
        EXPECT_EQ(actual[at].reversed, expected[at].reversed) << "loop " << at;
    }
}
}
