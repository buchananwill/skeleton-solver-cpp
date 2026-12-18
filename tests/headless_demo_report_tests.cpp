#include "demo_scenes.h"
#include "picture_reading.h"
#include "suites.h"
#include "test_registry.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/input_refusal.h>

#include <gtest/gtest.h>

#include <array>
#include <limits>
#include <optional>
#include <skeleton_solver_demo/scene.h>
#include <skeleton_solver_demo/svg.h>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace skeleton_solver_tests
{
namespace detail
{
using skeleton_solver::causality_oracle;
using skeleton_solver::diagnostic_kind;
using skeleton_solver::refusal_kind;

void check_refusal_kinds();
void check_diagnostic_kinds();
void check_causality_oracles();
void check_magnitudes();
// The report of the square solved with these diagnostics, less its line for the outcome.
[[nodiscard]] std::vector<std::string> report_diagnostics(std::vector<skeleton_solver::diagnostic> diagnostics);

inline constexpr std::array<std::pair<refusal_kind, std::string_view>, 15> refusal_spellings{{
    {refusal_kind::too_few_vertices, "too_few_vertices"},
    {refusal_kind::non_finite_vertex, "non_finite_vertex"},
    {refusal_kind::weight_count, "weight_count"},
    {refusal_kind::weight_not_finite_positive, "weight_not_finite_positive"},
    {refusal_kind::weight_ratio, "weight_ratio"},
    {refusal_kind::weight_change_without_corner, "weight_change_without_corner"},
    {refusal_kind::mis_wound_loop, "mis_wound_loop"},
    {refusal_kind::loop_conflict, "loop_conflict"},
    {refusal_kind::self_intersecting, "self_intersecting"},
    {refusal_kind::outline_touches_itself, "outline_touches_itself"},
    {refusal_kind::outline_without_area, "outline_without_area"},
    {refusal_kind::invalid_option, "invalid_option"},
    {refusal_kind::input_too_large, "input_too_large"},
    {refusal_kind::unsupported_floating_point_environment, "unsupported_floating_point_environment"},
    {refusal_kind::extent_out_of_range, "extent_out_of_range"},
}};

inline constexpr std::array<std::pair<diagnostic_kind, std::string_view>, 13> diagnostic_spellings{{
    {diagnostic_kind::winding_normalised, "winding_normalised"},
    {diagnostic_kind::vertices_canonicalised, "vertices_canonicalised"},
    {diagnostic_kind::step_failure, "step_failure"},
    {diagnostic_kind::unresolved_edges, "unresolved_edges"},
    {diagnostic_kind::coaxial_completion, "coaxial_completion"},
    {diagnostic_kind::causality_violation, "causality_violation"},
    {diagnostic_kind::simultaneous_across_rings, "simultaneous_across_rings"},
    {diagnostic_kind::multi_ring_step_refused, "multi_ring_step_refused"},
    {diagnostic_kind::holed_topology_violation, "holed_topology_violation"},
    {diagnostic_kind::holed_equal_time_violation, "holed_equal_time_violation"},
    {diagnostic_kind::holed_time_order_violation, "holed_time_order_violation"},
    {diagnostic_kind::holed_planarity_violation, "holed_planarity_violation"},
    {diagnostic_kind::holed_unculled_self_loop, "holed_unculled_self_loop"},
}};

inline constexpr std::array<std::pair<causality_oracle, std::string_view>, 4> oracle_spellings{{
    {causality_oracle::offset, "offset"},
    {causality_oracle::clearance, "clearance"},
    {causality_oracle::direction, "direction"},
    {causality_oracle::rate, "rate"},
}};
}

void add_headless_demo_report_tests()
{
    add_test("skeleton.headless_demo.report.refusal_kinds", detail::check_refusal_kinds);
    add_test("skeleton.headless_demo.report.diagnostic_kinds", detail::check_diagnostic_kinds);
    add_test("skeleton.headless_demo.report.causality_oracles", detail::check_causality_oracles);
    add_test("skeleton.headless_demo.report.magnitudes", detail::check_magnitudes);
}

namespace detail
{
void check_refusal_kinds()
{
    for (auto const& [kind, spelling] : refusal_spellings)
    {
        drawn_page const page = parse_picture(
            skeleton_solver_demo::draw_svg(make_refused_scene({{{.x = 0, .y = 0}, {.x = 1, .y = 0}, {.x = 0, .y = 1}}},
                                                              {.kind = kind, .loop = {}, .index = {}, .detail = {}})));
        EXPECT_EQ(page.report, (std::vector<std::string>{"refused " + std::string{spelling}}));
    }
}

void check_diagnostic_kinds()
{
    std::vector<skeleton_solver::diagnostic> diagnostics;
    std::vector<std::string> expected;
    for (auto const& [kind, spelling] : diagnostic_spellings)
    {
        expected.push_back("diagnostic " + std::to_string(diagnostics.size()) + ": " + std::string{spelling});
        diagnostics.push_back({.kind = kind, .detail = {}, .causality = std::nullopt});
    }
    EXPECT_EQ(report_diagnostics(std::move(diagnostics)), expected);
}

void check_causality_oracles()
{
    std::vector<skeleton_solver::diagnostic> diagnostics;
    std::vector<std::string> expected;
    for (auto const& [oracle, spelling] : oracle_spellings)
    {
        std::string line = "diagnostic " + std::to_string(diagnostics.size()) + ": causality_violation, ";
        line.append(spelling).append(", edge 4, magnitude 2e+00");
        expected.push_back(line);
        diagnostics.push_back({.kind = diagnostic_kind::causality_violation,
                               .detail = {},
                               .causality = skeleton_solver::causality_detail{
                                   .oracle = oracle, .element_id = skeleton_solver::edge_id{4}, .magnitude = 2.0}});
    }
    EXPECT_EQ(report_diagnostics(std::move(diagnostics)), expected);
}

void check_magnitudes()
{
    constexpr double infinity = std::numeric_limits<double>::infinity();
    std::vector<std::pair<double, std::string_view>> const magnitudes{
        {std::numeric_limits<double>::quiet_NaN(), "nan"},
        {-std::numeric_limits<double>::quiet_NaN(), "nan"},
        {infinity, "inf"},
        {-infinity, "-inf"},
        {0.0, "0e+00"},
        {0.1, "1e-01"},
        {-1.25e-300, "-1.25e-300"},
    };
    for (auto const& [magnitude, spelling] : magnitudes)
    {
        std::vector<std::string> const report = report_diagnostics(
            {{.kind = diagnostic_kind::causality_violation,
              .detail = {},
              .causality = skeleton_solver::causality_detail{.oracle = causality_oracle::rate,
                                                             .element_id = skeleton_solver::edge_id{4},
                                                             .magnitude = magnitude}}});
        std::string expected = "diagnostic 0: causality_violation, rate, edge 4, magnitude ";
        expected.append(spelling);
        EXPECT_EQ(report, (std::vector<std::string>{expected}));
    }
}

std::vector<std::string> report_diagnostics(std::vector<skeleton_solver::diagnostic> diagnostics)
{
    skeleton_solver_demo::scene drawn = make_square_scene();
    get_stepped(drawn).result.diagnostics = std::move(diagnostics);
    std::vector<std::string> report = parse_picture(skeleton_solver_demo::draw_svg(drawn)).report;
    if (!report.empty())
    {
        report.erase(report.begin());
    }
    return report;
}
}
}
