#include "boundary_checks.h"
#include "boundary_rows.h"
#include "test_registry.h"

#include <skeleton_solver/diagnostic_blocking.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/normalisation.h>
#include <skeleton_solver/normalisation_conversions.h>
#include <skeleton_solver/skeleton_hole_count.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <skeleton_solver_oracle/boundary_index.h>
#include <skeleton_solver_oracle/diagnostic_names.h>
#include <string>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::vector2;

void add_blocking_rows(skeleton_solver_oracle::boundary_index const& index);
void add_conversion_rows();
void check_position_conversions(skeleton_solver::normalisation across);
void check_length_conversions(skeleton_solver::normalisation across);
void check_area_conversions(skeleton_solver::normalisation across);

// Its centre is off the origin, so that a length or an area that was translated shows.
inline constexpr vector2 conversion_centre{.x = 3, .y = 5};

void add_public_rows(skeleton_solver_oracle::boundary_index const& index)
{
    add_blocking_rows(index);
    add_conversion_rows();
    add_test("skeleton.boundary.hole_count.empty_graph",
             [] { EXPECT_EQ(skeleton_solver::count_skeleton_holes(skeleton_solver::graph{}), std::size_t{0}); });
}

void add_blocking_rows(skeleton_solver_oracle::boundary_index const& index)
{
    for (auto const& entry : index.blocking)
    {
        add_test("skeleton.boundary.blocking." + std::string{skeleton_solver_oracle::spell(entry.kind)},
                 [entry] { EXPECT_EQ(skeleton_solver::is_blocking(entry.kind), entry.blocking); });
    }
}

// Power-of-two scales, whose results are exact.
void add_conversion_rows()
{
    skeleton_solver::normalisation const across{.centre = conversion_centre,
                                                .to_unit_scale = skeleton_solver::to_unit_factor{0.25},
                                                .from_unit_scale = skeleton_solver::from_unit_factor{4},
                                                .degenerate_extent = false};
    add_test("skeleton.boundary.conversions.positions", [across] { check_position_conversions(across); });
    add_test("skeleton.boundary.conversions.lengths", [across] { check_length_conversions(across); });
    add_test("skeleton.boundary.conversions.areas", [across] { check_area_conversions(across); });
}

void check_position_conversions(skeleton_solver::normalisation across)
{
    std::array<vector2, 2> const actual{
        skeleton_solver::normalise_position(across, {.x = 11, .y = 1}),
        skeleton_solver::denormalise_position(across, {.x = 2, .y = -1}),
    };
    std::array<vector2, 2> const expected{{{.x = 2, .y = -1}, {.x = 11, .y = 1}}};
    expect_same_vertices(actual, expected);
}

void check_length_conversions(skeleton_solver::normalisation across)
{
    std::array<double, 2> const actual{skeleton_solver::normalise_length(across, 8),
                                       skeleton_solver::denormalise_length(across, 2)};
    std::array<double, 2> const expected{2, 8};
    expect_same_numbers(actual, expected);
}

void check_area_conversions(skeleton_solver::normalisation across)
{
    std::array<double, 2> const actual{skeleton_solver::normalise_area(across, 32),
                                       skeleton_solver::denormalise_area(across, 2)};
    std::array<double, 2> const expected{2, 32};
    expect_same_numbers(actual, expected);
}
}
