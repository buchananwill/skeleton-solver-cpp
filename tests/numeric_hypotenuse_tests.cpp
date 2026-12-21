#include "hypotenuse.h"
#include "same_bits.h"
#include "suites.h"
#include "test_registry.h"

#include <skeleton_solver/strong_value.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <array>
#include <bit>
#include <cstdint>
#include <vector>

namespace skeleton_solver_tests
{
namespace detail
{
using skeleton_solver::vector2;

using expected_root = skeleton_solver::strong_value<struct expected_root_tag, double>;

void expect_root(vector2 operands, expected_root expected);
void check_exact_values();
void check_signed_zeros();
void check_agrees_with_slow_form();
void check_differs_from_slow_form();
}

// The fast form is the plain root, so its rows are its own: the oracle rows of `hypotenuse` run against the slow form.
// No row can violate the fast form's contract: Notes/core/ISSUE-fast-hypotenuse-contract-untested.md.
void add_numeric_hypotenuse_tests()
{
    add_test("skeleton.numeric.hypotenuse_fast.exact_values", detail::check_exact_values);
    add_test("skeleton.numeric.hypotenuse_fast.signed_zeros", detail::check_signed_zeros);
    add_test("skeleton.numeric.hypotenuse_fast.agrees_with_slow_form", detail::check_agrees_with_slow_form);
    add_test("skeleton.numeric.hypotenuse_fast.differs_from_slow_form", detail::check_differs_from_slow_form);
}

namespace detail
{
struct exact_case
{
    vector2 operands;
    expected_root expected;
};

void expect_root(vector2 operands, expected_root expected)
{
    EXPECT_TRUE(have_same_bits("the root", "the expectation",
                               skeleton_solver::detail::compute_hypotenuse(operands.x, operands.y), expected.value))
        << operands.x << ", " << operands.y;
}

void check_exact_values()
{
    std::vector<exact_case> const cases{
        {.operands = {.x = 3.0, .y = 4.0}, .expected = expected_root{5.0}},
        {.operands = {.x = 4.0, .y = 3.0}, .expected = expected_root{5.0}},
        {.operands = {.x = -3.0, .y = -4.0}, .expected = expected_root{5.0}},
        {.operands = {.x = 0.0, .y = 3.0}, .expected = expected_root{3.0}},
        {.operands = {.x = -3.0, .y = 0.0}, .expected = expected_root{3.0}},
        {.operands = {.x = 0.75, .y = 1.0}, .expected = expected_root{1.25}},
        {.operands = {.x = 1.5, .y = 2.0}, .expected = expected_root{2.5}},
        {.operands = {.x = 0.0, .y = 0.0}, .expected = expected_root{0.0}},
        {.operands = {.x = 0.5, .y = 1.5}, .expected = expected_root{0x1.94c583ada5b53p+0}},
        {.operands = {.x = 2.5, .y = 0.75}, .expected = expected_root{0x1.4e16fdacff937p+1}},
        {.operands = {.x = 1.0, .y = 1.0}, .expected = expected_root{0x1.6a09e667f3bcdp+0}},
        {.operands = {.x = 3.0, .y = 2.0}, .expected = expected_root{0x1.cd82b446159f3p+1}},
        {.operands = {.x = -1.25, .y = 0.5}, .expected = expected_root{0x1.58a68a4a8d9f3p+0}},
        {.operands = {.x = 0.0, .y = 3.5}, .expected = expected_root{0x1.cp+1}},
        {.operands = {.x = 1e-150, .y = 0.0}, .expected = expected_root{0x1.a2fe76a3f9475p-499}},
    };
    for (auto const& [operands, expected] : cases)
    {
        expect_root(operands, expected);
    }
}

void check_signed_zeros()
{
    std::array<double, 2> const zeros{0.0, -0.0};
    for (auto const& first : zeros)
    {
        for (auto const& second : zeros)
        {
            expect_root(vector2{.x = first, .y = second}, expected_root{0.0});
        }
        expect_root(vector2{.x = first, .y = -2.0}, expected_root{2.0});
    }
}

// Each larger magnitude is zero or a power of two, so the slow form is zero or divides exactly, and the two agree.
void check_agrees_with_slow_form()
{
    std::vector<vector2> const operands{{.x = 3.0, .y = 4.0}, {.x = 2.0, .y = 0.3},   {.x = 0.1, .y = 1.0},
                                        {.x = 1.0, .y = 0.7}, {.x = -0.25, .y = 0.1}, {.x = 2.0, .y = 2.0},
                                        {.x = 0.0, .y = 2.0}, {.x = -0.0, .y = 0.0},  {.x = 1.0, .y = -1.0},
                                        {.x = 4.0, .y = 1.5}, {.x = 0.5, .y = 0.5}};
    for (auto const& [x, y] : operands)
    {
        expect_root(vector2{.x = x, .y = y}, expected_root{skeleton_solver::detail::compute_hypotenuse_slow(x, y)});
    }
}

// Inside the contract, larger magnitudes that are no power of two make the slow form divide inexactly, so the two forms
// land an ulp apart on some pairs; a site may take the fast form only where its differential shows no such pair.
void check_differs_from_slow_form()
{
    vector2 const operands{.x = -0x1.2b2e5bf4efd00p-6, .y = -0x1.9dca35f32e428p-3};
    double const fast = skeleton_solver::detail::compute_hypotenuse(operands.x, operands.y);
    double const slow = skeleton_solver::detail::compute_hypotenuse_slow(operands.x, operands.y);
    EXPECT_TRUE(have_same_bits("the fast root", "its measured value", fast, 0x1.9f79f66f92840p-3));
    EXPECT_TRUE(have_same_bits("the slow root", "its measured value", slow, 0x1.9f79f66f92841p-3));
    auto const fast_bits = std::bit_cast<std::uint64_t>(fast);
    auto const slow_bits = std::bit_cast<std::uint64_t>(slow);
    EXPECT_EQ(slow_bits - fast_bits, std::uint64_t{1});
}
}
}
