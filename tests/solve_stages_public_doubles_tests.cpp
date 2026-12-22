#include "public_doubles.h"
#include "solve_stages_checks.h"
#include "solve_stages_rows.h"
#include "test_registry.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>

#include <gtest/gtest.h>

#include <array>
#include <cmath>
#include <optional>
#include <string_view>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::diagnostic;
using skeleton_solver::diagnostic_kind;
using skeleton_solver::graph;
using skeleton_solver::offset_time;

void check_settled_graph();
void check_settled_magnitudes();
void expect_bound(std::optional<offset_time> bound, double expected, std::string_view what);
void expect_magnitude(diagnostic const& report, double expected, std::string_view what);
[[nodiscard]] diagnostic make_direction_report(skeleton_solver::edge_id element, double magnitude);

void add_public_doubles_rows()
{
    add_test("skeleton.solve_stages.pipeline.public_doubles_of_a_graph", check_settled_graph);
    add_test("skeleton.solve_stages.pipeline.public_doubles_of_magnitudes", check_settled_magnitudes);
}

void check_settled_graph()
{
    graph solved = make_square_state_with_bisectors(4).graph;
    solved.nodes[0].position = point(-0.0, -0.0);
    solved.edges[4].basis = point(-0.0, -0.0);
    solved.interior_edges[0].length = skeleton_solver::length{-0.0};
    solved.interior_edges[0].max_offset = offset_time{-0.0};
    solved.interior_edges[1].max_offset = offset_time{positive_infinity};
    solved.interior_edges[2].max_offset = offset_time{not_a_number};
    solved.interior_edges[3].max_offset = offset_time{-1.5};
    skeleton_solver::detail::settle_public_doubles(solved);
    expect_same_vector(solved.nodes[0].position, point(0.0, 0.0), "a position");
    expect_same_vector(solved.edges[4].basis, point(0.0, 0.0), "a basis");
    expect_bits(solved.interior_edges[0].length.value, 0.0, "a length of -0");
    expect_bound(solved.interior_edges[0].max_offset, 0.0, "a bound of -0");
    EXPECT_FALSE(solved.interior_edges[1].max_offset.has_value());
    std::optional<offset_time> const unordered = solved.interior_edges[2].max_offset;
    EXPECT_TRUE(unordered && std::isnan(unordered->value));
    expect_bound(solved.interior_edges[3].max_offset, -1.5, "a negative bound");
}

void expect_bound(std::optional<offset_time> bound, double expected, std::string_view what)
{
    EXPECT_TRUE(bound.has_value()) << what;
    if (bound)
    {
        expect_bits(bound->value, expected, what);
    }
}

void expect_magnitude(diagnostic const& report, double expected, std::string_view what)
{
    EXPECT_TRUE(report.causality.has_value()) << what;
    if (report.causality)
    {
        expect_bits(report.causality->magnitude, expected, what);
    }
}

diagnostic make_direction_report(skeleton_solver::edge_id element, double magnitude)
{
    return diagnostic{
        .kind = diagnostic_kind::causality_violation,
        .detail = {},
        .causality = skeleton_solver::causality_detail{
            .oracle = skeleton_solver::causality_oracle::direction, .element_id = element, .magnitude = magnitude}};
}

void check_settled_magnitudes()
{
    std::array<diagnostic, 3> reports{
        make_direction_report(skeleton_solver::edge_id{4}, -0.0),
        make_direction_report(skeleton_solver::edge_id{5}, 0.25),
        diagnostic{.kind = diagnostic_kind::step_failure, .detail = {}, .causality = std::nullopt}};
    skeleton_solver::detail::settle_public_doubles(reports);
    expect_magnitude(reports[0], 0.0, "a magnitude of -0");
    expect_magnitude(reports[1], 0.25, "a positive magnitude");
    EXPECT_FALSE(reports[2].causality.has_value());
}
}
