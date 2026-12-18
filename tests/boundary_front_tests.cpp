#include "boundary.h"
#include "boundary_checks.h"
#include "boundary_rows.h"
#include "fp_environment_scope.h"
#include "input_checks.h"
#include "refused_change.h"
#include "test_registry.h"

#include <skeleton_solver/canonicalise_for_solve.h>
#include <skeleton_solver/hole.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/solve_options.h>
#include <skeleton_solver/strong_value.h>
#include <skeleton_solver/vector2.h>
#include <skeleton_solver/winding_policy.h>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <vector>

// The rows of what is refused before any geometry is read: the size and the environment.
namespace skeleton_solver_tests::detail
{
using skeleton_solver::input_refusal;
using skeleton_solver::loop_index;
using skeleton_solver::refusal_kind;
using skeleton_solver::vector2;
using skeleton_solver::detail::boundary_outcome;
using skeleton_solver::detail::max_input_vertices;

using outline_size = skeleton_solver::strong_value<struct outline_size_tag, std::size_t>;
using hole_size = skeleton_solver::strong_value<struct hole_size_tag, std::size_t>;

void add_size_bound_rows();
void add_for_solve_size_rows();
void add_refused_environment_row(refused_change const& row);
void check_vertex_sum(outline_size outer, hole_size inner, input_refusal const& expected);
void check_loop_count(std::size_t hole_count, input_refusal const& expected);
void check_for_solve_size(std::size_t vertex_count, input_refusal const& expected);
void check_refused_environment(refused_change const& row);
[[nodiscard]] skeleton_solver::solve_options make_holed_options(std::span<skeleton_solver::hole const> holes);

inline constexpr std::array<vector2, 4> environment_square{
    {{.x = 0, .y = 0}, {.x = 0, .y = 1}, {.x = 1, .y = 1}, {.x = 1, .y = 0}}};

void add_front_rows()
{
    add_size_bound_rows();
    add_for_solve_size_rows();
    for (auto const& row : make_refused_changes())
    {
        add_refused_environment_row(row);
    }
}

// A case at the bound is refused by a later check, which shows that it passed the size.
void add_size_bound_rows()
{
    add_test("skeleton.boundary.diff_05.vertex_sum_at_bound", [] {
        check_vertex_sum(outline_size{max_input_vertices - 2}, hole_size{2},
                         make_expected_refusal(refusal_kind::too_few_vertices, loop_index{1}));
    });
    add_test("skeleton.boundary.diff_05.vertex_sum_over_bound", [] {
        check_vertex_sum(outline_size{max_input_vertices - 2}, hole_size{3},
                         make_expected_refusal(refusal_kind::input_too_large));
    });
    add_test("skeleton.boundary.diff_05.outline_over_bound", [] {
        check_vertex_sum(outline_size{max_input_vertices + 1}, hole_size{0},
                         make_expected_refusal(refusal_kind::input_too_large));
    });
    add_test("skeleton.boundary.diff_05.loop_count_at_bound", [] {
        check_loop_count(max_input_vertices - 1, make_expected_refusal(refusal_kind::too_few_vertices, loop_index{1}));
    });
    add_test("skeleton.boundary.diff_05.loop_count_over_bound",
             [] { check_loop_count(max_input_vertices, make_expected_refusal(refusal_kind::input_too_large)); });
}

void add_for_solve_size_rows()
{
    add_test("skeleton.boundary.diff_05.for_solve_at_bound", [] {
        check_for_solve_size(max_input_vertices, make_expected_refusal(refusal_kind::weight_count, loop_index{0}));
    });
    add_test("skeleton.boundary.diff_05.for_solve_over_bound", [] {
        check_for_solve_size(max_input_vertices + 1, make_expected_refusal(refusal_kind::input_too_large));
    });
}

void check_vertex_sum(outline_size outer, hole_size inner, input_refusal const& expected)
{
    std::vector<vector2> const outline(outer.value);
    std::vector<vector2> const vertices(inner.value);
    std::array<skeleton_solver::hole, 1> const holes{skeleton_solver::hole{.vertices = vertices, .weights = {}}};
    expect_refused_as(skeleton_solver::detail::prepare_boundary(outline, make_holed_options(holes)), expected);
}

void check_loop_count(std::size_t hole_count, input_refusal const& expected)
{
    std::vector<skeleton_solver::hole> const holes(hole_count);
    expect_refused_as(skeleton_solver::detail::prepare_boundary(environment_square, make_holed_options(holes)),
                      expected);
}

// One weight for many vertices, so that an input that passes the size is refused at once.
void check_for_solve_size(std::size_t vertex_count, input_refusal const& expected)
{
    std::vector<vector2> const vertices(vertex_count);
    std::array<double, 1> const weights{1};
    expect_refused_as(skeleton_solver::canonicalise_for_solve(vertices, weights), expected);
}

skeleton_solver::solve_options make_holed_options(std::span<skeleton_solver::hole const> holes)
{
    return skeleton_solver::solve_options{.weights = {},
                                          .holes = holes,
                                          .perceptual_floor = std::nullopt,
                                          .noise_floor = std::nullopt,
                                          .winding = skeleton_solver::winding_policy::normalise};
}

void add_refused_environment_row(refused_change const& row)
{
    add_test("skeleton.boundary.diff_06." + std::string{row.name}, [row] { check_refused_environment(row); });
}

void check_refused_environment(refused_change const& row)
{
    bool changed = false;
    std::optional<boundary_outcome> prepared;
    std::optional<skeleton_solver::canonicalise_outcome> alone;
    {
        fp_environment_scope const scope;
        changed = row.apply();
        prepared = skeleton_solver::detail::prepare_boundary(environment_square, {});
        alone = skeleton_solver::canonicalise_for_solve(environment_square);
    }
    EXPECT_TRUE(changed);
    ASSERT_TRUE(prepared && alone);
    input_refusal const expected = make_expected_refusal(refusal_kind::unsupported_floating_point_environment);
    expect_refused_as(*prepared, expected);
    expect_refused_as(*alone, expected);
}
}
