#include "numeric_sorted_ids.h"
#include "suites.h"
#include "test_registry.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <span>
#include <vector>

namespace skeleton_solver_tests
{
namespace detail
{
void check_reversal();
void check_cycle();
void check_scattered();
[[nodiscard]] bool precedes_in_cycle(std::size_t first, std::size_t second);
[[nodiscard]] std::uint64_t compute_fnv1a_digest(std::span<std::size_t const> ids);

inline constexpr std::uint64_t fnv1a_offset_basis = 0xcbf29ce484222325;
inline constexpr std::uint64_t fnv1a_prime = 0x100000001b3;
}

// DIFF-67: from 64 items any predicate ends, permutes and gives one permutation on every preset.
// The expected lists and digests come from a Python model of the top-down merge sort of numeric decision 25 run over
// each predicate here, a digest being 64-bit FNV-1a that takes one id per step in the sorted order.
void add_numeric_sort_tests()
{
    add_test("skeleton.numeric.sort_stably.diff_67", [] {
        detail::check_reversal();
        detail::check_cycle();
        detail::check_scattered();
    });
}

namespace detail
{
// Every item precedes every other, so each merge takes the whole later part first.
void check_reversal()
{
    for (auto const& count : std::array<std::size_t, 3>{64, 65, 200})
    {
        std::vector<std::size_t> reversed = make_ids(count);
        std::ranges::reverse(reversed);
        EXPECT_EQ(sort_ids(count, [](std::size_t, std::size_t) { return true; }), reversed) << count << " items";
    }
}

// A cycle of three, on which the rule for fewer than 64 items gives another order.
void check_cycle()
{
    std::vector<std::size_t> const merged{42, 10, 34, 40, 43, 46, 58, 2,  8,  11, 14, 26, 32, 35, 38, 41,
                                          44, 47, 50, 56, 59, 62, 0,  3,  6,  9,  12, 15, 18, 24, 27, 30,
                                          33, 36, 39, 45, 48, 51, 54, 57, 60, 63, 1,  4,  7,  13, 16, 19,
                                          22, 25, 28, 31, 37, 49, 52, 55, 61, 5,  17, 20, 23, 29, 53, 21};
    EXPECT_EQ(sort_ids(merged.size(), precedes_in_cycle), merged);
    // At 100 items a merge from the bottom up, or a split that rounds up, gives another order.
    EXPECT_EQ(compute_fnv1a_digest(sort_ids(100, precedes_in_cycle)), 0xf829f0ebbb2f0d17U);
}

void check_scattered()
{
    constexpr std::size_t count = 4096;
    constexpr std::uint64_t expected_digest = 0xdd674a28e74b75bf;
    std::vector<std::size_t> ids = sort_ids(count, [](std::size_t first, std::size_t second) {
        std::uint32_t const mixed = static_cast<std::uint32_t>(first * 1000003 + second) * 2654435761U;
        return (mixed >> 31) == 1;
    });
    EXPECT_EQ(compute_fnv1a_digest(ids), expected_digest);
    std::ranges::sort(ids);
    EXPECT_EQ(ids, make_ids(count)) << "not a permutation";
}

bool precedes_in_cycle(std::size_t first, std::size_t second)
{
    return (second + 3 - first % 3) % 3 == 1;
}

std::uint64_t compute_fnv1a_digest(std::span<std::size_t const> ids)
{
    return std::accumulate(ids.begin(), ids.end(), fnv1a_offset_basis,
                           [](std::uint64_t digest, std::size_t id) { return (digest ^ id) * fnv1a_prime; });
}
}
}
