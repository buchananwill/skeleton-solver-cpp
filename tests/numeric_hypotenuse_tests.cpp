#include "hypotenuse.h"
#include "same_bits.h"
#include "suites.h"
#include "test_registry.h"

#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <array>
#include <cmath>
#include <vector>

namespace skeleton_solver_tests
{
namespace detail
{
using skeleton_solver::vector2;

void check_exact_values();
void check_signed_zeros();
void check_written_out_root();
void check_agrees_with_slow_form();
}

// The fast form is the plain root, so its rows are its own: the oracle rows of `hypotenuse` run against the slow form.
// An assert aborts, so no row can violate the fast form's contract (CT.R15 gap, named in hypotenuse.h).
void add_numeric_hypotenuse_tests()
{
    add_test("skeleton.numeric.hypotenuse_fast.exact_values", detail::check_exact_values);
    add_test("skeleton.numeric.hypotenuse_fast.signed_zeros", detail::check_signed_zeros);
    add_test("skeleton.numeric.hypotenuse_fast.written_out_root", detail::check_written_out_root);
    add_test("skeleton.numeric.hypotenuse_fast.agrees_with_slow_form", detail::check_agrees_with_slow_form);
}

namespace detail
{
struct exact_case
{
    vector2 operands;
    double expected{};
};

void check_exact_values()
{
    std::vector<exact_case> const cases{
        {.operands = {.x = 3.0, .y = 4.0}, .expected = 5.0},   {.operands = {.x = 4.0, .y = 3.0}, .expected = 5.0},
        {.operands = {.x = -3.0, .y = -4.0}, .expected = 5.0}, {.operands = {.x = 0.0, .y = 3.0}, .expected = 3.0},
        {.operands = {.x = -3.0, .y = 0.0}, .expected = 3.0},  {.operands = {.x = 0.75, .y = 1.0}, .expected = 1.25},
        {.operands = {.x = 1.5, .y = 2.0}, .expected = 2.5},   {.operands = {.x = 0.0, .y = 0.0}, .expected = 0.0},
    };
    for (auto const& [operands, expected] : cases)
    {
        EXPECT_TRUE(have_same_bits("the root", "the expectation",
                                   skeleton_solver::detail::compute_hypotenuse(operands.x, operands.y), expected))
            << operands.x << ", " << operands.y;
    }
}

void check_signed_zeros()
{
    std::array<double, 2> const zeros{0.0, -0.0};
    for (double const first : zeros)
    {
        for (double const second : zeros)
        {
            EXPECT_TRUE(have_same_bits("the root", "positive zero",
                                       skeleton_solver::detail::compute_hypotenuse(first, second), 0.0));
        }
        EXPECT_TRUE(have_same_bits("the root", "two", skeleton_solver::detail::compute_hypotenuse(first, -2.0), 2.0));
    }
}

// Every square here is exact, so the sum has one rounding and the root is the same whether or not a host fuses.
void check_written_out_root()
{
    std::vector<vector2> const operands{{.x = 0.5, .y = 1.5}, {.x = 2.5, .y = 0.75},  {.x = 1.0, .y = 1.0},
                                        {.x = 3.0, .y = 2.0}, {.x = -1.25, .y = 0.5}, {.x = 0.0, .y = 3.5}};
    for (auto const& [x, y] : operands)
    {
        double const written_out = std::sqrt(x * x + y * y);
        EXPECT_TRUE(have_same_bits("the root", "sqrt(x * x + y * y)", skeleton_solver::detail::compute_hypotenuse(x, y),
                                   written_out))
            << x << ", " << y;
    }
}

// The larger magnitude is a power of two here, so the slow form's shares are exact and both forms round alike.
void check_agrees_with_slow_form()
{
    std::vector<vector2> const operands{{.x = 3.0, .y = 4.0}, {.x = 2.0, .y = 0.3},   {.x = 0.1, .y = 1.0},
                                        {.x = 1.0, .y = 0.7}, {.x = -0.25, .y = 0.1}, {.x = 2.0, .y = 2.0},
                                        {.x = 0.0, .y = 2.0}, {.x = -0.0, .y = 0.0},  {.x = 1.0, .y = -1.0},
                                        {.x = 4.0, .y = 1.5}, {.x = 0.5, .y = 0.5}};
    for (auto const& [x, y] : operands)
    {
        EXPECT_TRUE(have_same_bits("the fast form", "the slow form", skeleton_solver::detail::compute_hypotenuse(x, y),
                                   skeleton_solver::detail::compute_hypotenuse_slow(x, y)))
            << x << ", " << y;
    }
}
}
}
