#include "boundary.h"
#include "boundary_checks.h"
#include "boundary_rows.h"
#include "fp_environment_scope.h"
#include "read_parsed.h"
#include "refused_change.h"
#include "test_registry.h"

#include <skeleton_solver/canonicalise_for_solve.h>
#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/diagnostic_blocking.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/hole.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/normalisation.h>
#include <skeleton_solver/normalisation_conversions.h>
#include <skeleton_solver/skeleton_hole_count.h>
#include <skeleton_solver/solve_options.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <optional>
#include <skeleton_solver_oracle/boundary_index.h>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::refusal_kind;
using skeleton_solver::vector2;
using skeleton_solver::detail::boundary_outcome;
using skeleton_solver::detail::max_input_vertices;

[[nodiscard]] std::string_view name_diagnostic_kind(skeleton_solver::diagnostic_kind kind);
void add_blocking_rows();
void add_size_bound_rows();
void add_refused_environment_row(refused_change const& row);
void add_conversion_rows();
void expect_refused(boundary_outcome const& outcome, refusal_kind kind, std::optional<int> loop);
void check_vertex_sum(std::size_t outline_size, std::size_t hole_size, refusal_kind kind, std::optional<int> loop);
void check_loop_count(std::size_t hole_count, refusal_kind kind, std::optional<int> loop);

inline constexpr std::array<vector2, 4> unit_square{
    {{.x = 0, .y = 0}, {.x = 0, .y = 1}, {.x = 1, .y = 1}, {.x = 1, .y = 0}}};

// Its centre is off the origin, so that a length or an area that was translated shows.
inline constexpr skeleton_solver::vector2 conversion_centre{.x = 3, .y = 5};

void add_boundary_public_rows()
{
    add_blocking_rows();
    add_size_bound_rows();
    for (auto const& row : make_refused_changes())
    {
        add_refused_environment_row(row);
    }
    add_conversion_rows();
    add_test("skeleton.boundary.hole_count.empty_graph",
             [] { EXPECT_EQ(skeleton_solver::count_skeleton_holes(skeleton_solver::graph{}), std::size_t{0}); });
}

void add_blocking_rows()
{
    std::optional<skeleton_solver_oracle::boundary_index> const index =
        read_parsed("boundary/index.txt", skeleton_solver_oracle::read_boundary_index);
    if (!index)
    {
        return;
    }
    for (auto const& entry : index->blocking)
    {
        add_test("skeleton.boundary.blocking." + std::string{name_diagnostic_kind(entry.kind)},
                 [entry] { EXPECT_EQ(skeleton_solver::is_blocking(entry.kind), entry.blocking); });
    }
}

std::string_view name_diagnostic_kind(skeleton_solver::diagnostic_kind kind)
{
    using skeleton_solver::diagnostic_kind;
    switch (kind)
    {
    case diagnostic_kind::winding_normalised:
        return "winding_normalised";
    case diagnostic_kind::vertices_canonicalised:
        return "vertices_canonicalised";
    case diagnostic_kind::step_failure:
        return "step_failure";
    case diagnostic_kind::unresolved_edges:
        return "unresolved_edges";
    case diagnostic_kind::coaxial_completion:
        return "coaxial_completion";
    case diagnostic_kind::causality_violation:
        return "causality_violation";
    case diagnostic_kind::simultaneous_across_rings:
        return "simultaneous_across_rings";
    case diagnostic_kind::multi_ring_step_refused:
        return "multi_ring_step_refused";
    case diagnostic_kind::holed_topology_violation:
        return "holed_topology_violation";
    case diagnostic_kind::holed_equal_time_violation:
        return "holed_equal_time_violation";
    case diagnostic_kind::holed_time_order_violation:
        return "holed_time_order_violation";
    case diagnostic_kind::holed_planarity_violation:
        return "holed_planarity_violation";
    case diagnostic_kind::holed_unculled_self_loop:
        return "holed_unculled_self_loop";
    }
    return "unnamed";
}

// A case at the bound is refused by a later check, which shows that it passed the size.
void add_size_bound_rows()
{
    add_test("skeleton.boundary.diff_05.vertex_sum_at_bound",
             [] { check_vertex_sum(max_input_vertices - 2, 2, refusal_kind::too_few_vertices, 1); });
    add_test("skeleton.boundary.diff_05.vertex_sum_over_bound",
             [] { check_vertex_sum(max_input_vertices - 2, 3, refusal_kind::input_too_large, std::nullopt); });
    add_test("skeleton.boundary.diff_05.outline_over_bound",
             [] { check_vertex_sum(max_input_vertices + 1, 0, refusal_kind::input_too_large, std::nullopt); });
    add_test("skeleton.boundary.diff_05.loop_count_at_bound",
             [] { check_loop_count(max_input_vertices - 1, refusal_kind::too_few_vertices, 1); });
    add_test("skeleton.boundary.diff_05.loop_count_over_bound",
             [] { check_loop_count(max_input_vertices, refusal_kind::input_too_large, std::nullopt); });
}

void check_vertex_sum(std::size_t outline_size, std::size_t hole_size, refusal_kind kind, std::optional<int> loop)
{
    std::vector<vector2> const outline(outline_size);
    std::vector<vector2> const inner(hole_size);
    std::array<skeleton_solver::hole, 1> const holes{skeleton_solver::hole{.vertices = inner, .weights = {}}};
    skeleton_solver::solve_options options;
    options.holes = holes;
    expect_refused(skeleton_solver::detail::prepare_boundary(outline, options), kind, loop);
}

void check_loop_count(std::size_t hole_count, refusal_kind kind, std::optional<int> loop)
{
    std::vector<skeleton_solver::hole> const holes(hole_count);
    skeleton_solver::solve_options options;
    options.holes = holes;
    expect_refused(skeleton_solver::detail::prepare_boundary(unit_square, options), kind, loop);
}

void expect_refused(boundary_outcome const& outcome, refusal_kind kind, std::optional<int> loop)
{
    ASSERT_TRUE(std::holds_alternative<skeleton_solver::input_refusal>(outcome));
    skeleton_solver::input_refusal const& refusal = std::get<skeleton_solver::input_refusal>(outcome);
    EXPECT_EQ(refusal.kind, kind);
    EXPECT_EQ(refusal.loop.has_value(), loop.has_value());
    if (refusal.loop && loop)
    {
        EXPECT_EQ(refusal.loop->value, *loop);
    }
    EXPECT_FALSE(refusal.index.has_value());
}

void add_refused_environment_row(refused_change const& row)
{
    add_test("skeleton.boundary.diff_06." + std::string{row.name}, [apply = row.apply] {
        bool changed = false;
        std::optional<boundary_outcome> prepared;
        std::optional<skeleton_solver::canonicalise_outcome> alone;
        {
            fp_environment_scope const scope;
            changed = apply();
            prepared = skeleton_solver::detail::prepare_boundary(unit_square, {});
            alone = skeleton_solver::canonicalise_for_solve(unit_square);
        }
        EXPECT_TRUE(changed);
        ASSERT_TRUE(prepared && alone);
        expect_refused(*prepared, refusal_kind::unsupported_floating_point_environment, std::nullopt);
        ASSERT_TRUE(std::holds_alternative<skeleton_solver::input_refusal>(*alone));
        EXPECT_EQ(std::get<skeleton_solver::input_refusal>(*alone).kind,
                  refusal_kind::unsupported_floating_point_environment);
    });
}

// Power-of-two scales, whose results are exact.
void add_conversion_rows()
{
    skeleton_solver::normalisation const across{.centre = conversion_centre,
                                                .to_unit_scale = skeleton_solver::to_unit_factor{0.25},
                                                .from_unit_scale = skeleton_solver::from_unit_factor{4},
                                                .degenerate_extent = false};
    add_test("skeleton.boundary.conversions.positions", [across] {
        std::array<vector2, 2> const actual{
            skeleton_solver::normalise_position(across, {.x = 11, .y = 1}),
            skeleton_solver::denormalise_position(across, {.x = 2, .y = -1}),
        };
        std::array<vector2, 2> const expected{{{.x = 2, .y = -1}, {.x = 11, .y = 1}}};
        expect_same_vertices(actual, expected);
    });
    add_test("skeleton.boundary.conversions.lengths", [across] {
        std::array<double, 2> const actual{skeleton_solver::normalise_length(across, 8),
                                           skeleton_solver::denormalise_length(across, 2)};
        std::array<double, 2> const expected{2, 8};
        expect_same_numbers(actual, expected);
    });
    add_test("skeleton.boundary.conversions.areas", [across] {
        std::array<double, 2> const actual{skeleton_solver::normalise_area(across, 32),
                                           skeleton_solver::denormalise_area(across, 2)};
        std::array<double, 2> const expected{2, 32};
        expect_same_numbers(actual, expected);
    });
}
}
