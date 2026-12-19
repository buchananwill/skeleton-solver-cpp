#include "geometry_checks.h"
#include "geometry_error_text.h"
#include "geometry_rows.h"
#include "geometry_scenes.h"
#include "test_registry.h"

#include <skeleton_solver/geometry_error.h>
#include <skeleton_solver/graph.h>

#include <gtest/gtest.h>

#include <array>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::geometry_error;
using skeleton_solver::geometry_error_kind;

struct offset_check_row
{
    std::string_view name;
    double value;
    std::optional<geometry_error_kind> expected;
};

[[nodiscard]] std::vector<offset_check_row> make_offset_check_rows();
void add_offset_check_row(offset_check_row row);
void check_projectable_accepts_a_complete_result();
void check_projectable_refuses_an_incomplete_result();
void check_each_kind_has_its_own_sentence();

void add_check_rows()
{
    for (auto const& row : make_offset_check_rows())
    {
        add_offset_check_row(row);
    }
    add_test(std::string{check_row_prefix} + "projectable.complete_accepted",
             check_projectable_accepts_a_complete_result);
    add_test(std::string{check_row_prefix} + "projectable.incomplete", check_projectable_refuses_an_incomplete_result);
    add_test(std::string{check_row_prefix} + "error_sentences.one_per_kind", check_each_kind_has_its_own_sentence);
}

std::vector<offset_check_row> make_offset_check_rows()
{
    constexpr double quiet_nan = std::numeric_limits<double>::quiet_NaN();
    constexpr double infinity = std::numeric_limits<double>::infinity();
    return {
        {.name = "minus_one", .value = -1.0, .expected = geometry_error_kind::invalid_offset},
        {.name = "negative_tiny", .value = -1e-300, .expected = geometry_error_kind::invalid_offset},
        {.name = "negative_infinity", .value = -infinity, .expected = geometry_error_kind::invalid_offset},
        {.name = "not_a_number_nan", .value = quiet_nan, .expected = geometry_error_kind::invalid_offset},
        {.name = "negative_zero_signed_zero", .value = -0.0, .expected = std::nullopt},
        {.name = "zero", .value = 0.0, .expected = std::nullopt},
        {.name = "small_positive", .value = 1e-300, .expected = std::nullopt},
        {.name = "positive_infinity", .value = infinity, .expected = std::nullopt},
    };
}

void add_offset_check_row(offset_check_row row)
{
    add_test(std::string{check_row_prefix} + "offset." + std::string{row.name}, [row] {
        expect_geometry_outcome(skeleton_solver::detail::check_offset(skeleton_solver::offset_time{row.value}),
                                row.expected);
    });
}

void check_projectable_accepts_a_complete_result()
{
    auto const solved = make_result(make_exterior_square_graph(), completeness::complete);
    expect_geometry_outcome(skeleton_solver::detail::check_projectable(solved), std::nullopt);
}

void check_projectable_refuses_an_incomplete_result()
{
    auto const solved = make_result(make_exterior_square_graph(), completeness::incomplete);
    expect_geometry_outcome(skeleton_solver::detail::check_projectable(solved), geometry_error_kind::incomplete_result);
}

void check_each_kind_has_its_own_sentence()
{
    constexpr std::array kinds{geometry_error_kind::incomplete_result,
                               geometry_error_kind::invalid_offset,
                               geometry_error_kind::invalid_min_edge_length,
                               geometry_error_kind::invalid_mitre_tolerance,
                               geometry_error_kind::untraceable_face,
                               geometry_error_kind::malformed_result,
                               geometry_error_kind::unsupported_floating_point_environment};
    for (geometry_error_kind const kind : kinds)
    {
        geometry_error const made = skeleton_solver::detail::make_geometry_error(kind);
        EXPECT_EQ(static_cast<int>(made.kind), static_cast<int>(kind));
        EXPECT_EQ(made.detail, std::string{expected_sentence(kind)})
            << "the sentence of kind " << static_cast<int>(kind);
    }
}
}
