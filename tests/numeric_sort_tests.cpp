#include "numeric_evaluations.h"
#include "numeric_tokens.h"
#include "stable_sort.h"
#include "suites.h"
#include "test_registry.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace skeleton_solver_tests
{
namespace detail
{
[[nodiscard]] std::vector<std::size_t> make_ids(std::size_t count);
[[nodiscard]] answers answer_ids(std::span<std::size_t const> ids);
[[nodiscard]] answers sort_by_matrix(token_reader& inputs);
[[nodiscard]] answers sort_by_keys(token_reader& inputs);
void check_reversal();
void check_cycle();
void check_scattered();
[[nodiscard]] std::uint64_t digest_ids(std::span<std::size_t const> ids);

evaluation_table make_sort_evaluations()
{
    return evaluation_table{{"sort_stably/short_answers", sort_by_matrix}, {"sort_stably/keys", sort_by_keys}};
}
}

// DIFF-67: from 64 items any predicate ends, permutes and gives one permutation on every preset. The expectations are
// those of a textbook top-down merge sort, derived outside this build.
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
std::vector<std::size_t> make_ids(std::size_t count)
{
    std::vector<std::size_t> ids(count);
    std::iota(ids.begin(), ids.end(), std::size_t{0});
    return ids;
}

answers answer_ids(std::span<std::size_t const> ids)
{
    if (ids.empty())
    {
        return answers{std::string{"-"}};
    }
    answers spelled;
    for (std::size_t const id : ids)
    {
        spelled.emplace_back(std::to_string(id));
    }
    return spelled;
}

answers sort_by_matrix(token_reader& inputs)
{
    std::size_t const count = read_size(inputs);
    std::string_view const matrix = read_token(inputs);
    bool const is_square = count == 0 ? matrix == "-" : matrix.size() == count * count;
    if (!is_square)
    {
        inputs.is_malformed = true;
        return {};
    }
    std::vector<std::size_t> ids = make_ids(count);
    skeleton_solver::detail::sort_stably(
        std::span<std::size_t>{ids},
        [matrix, count](std::size_t first, std::size_t second) { return matrix[first * count + second] == '1'; });
    return answer_ids(ids);
}

answers sort_by_keys(token_reader& inputs)
{
    std::vector<double> const keys = read_list(inputs);
    std::vector<std::size_t> ids = make_ids(keys.size());
    skeleton_solver::detail::sort_stably(std::span<std::size_t>{ids}, [&keys](std::size_t first, std::size_t second) {
        return keys[first] - keys[second] < 0;
    });
    return answer_ids(ids);
}

// Every item precedes every other, so each merge takes the whole later part first.
void check_reversal()
{
    for (std::size_t const count : {64U, 65U, 200U})
    {
        std::vector<std::size_t> ids = make_ids(count);
        skeleton_solver::detail::sort_stably(std::span<std::size_t>{ids},
                                             [](std::size_t, std::size_t) { return true; });
        std::vector<std::size_t> reversed = make_ids(count);
        std::ranges::reverse(reversed);
        EXPECT_EQ(ids, reversed) << count << " items";
    }
}

// A cycle of three, on which the rule for fewer than 64 items gives another order.
void check_cycle()
{
    std::vector<std::size_t> const merged{42, 10, 34, 40, 43, 46, 58, 2,  8,  11, 14, 26, 32, 35, 38, 41,
                                          44, 47, 50, 56, 59, 62, 0,  3,  6,  9,  12, 15, 18, 24, 27, 30,
                                          33, 36, 39, 45, 48, 51, 54, 57, 60, 63, 1,  4,  7,  13, 16, 19,
                                          22, 25, 28, 31, 37, 49, 52, 55, 61, 5,  17, 20, 23, 29, 53, 21};
    std::vector<std::size_t> ids = make_ids(merged.size());
    skeleton_solver::detail::sort_stably(std::span<std::size_t>{ids}, [](std::size_t first, std::size_t second) {
        return (second + 3 - first % 3) % 3 == 1;
    });
    EXPECT_EQ(ids, merged);
}

void check_scattered()
{
    std::vector<std::size_t> ids = make_ids(4096);
    skeleton_solver::detail::sort_stably(std::span<std::size_t>{ids}, [](std::size_t first, std::size_t second) {
        std::uint32_t const mixed = static_cast<std::uint32_t>(first * 1000003 + second) * 2654435761U;
        return (mixed >> 31) == 1;
    });
    EXPECT_EQ(digest_ids(ids), 0xdd674a28e74b75bfU);
    std::ranges::sort(ids);
    EXPECT_EQ(ids, make_ids(4096)) << "not a permutation";
}

std::uint64_t digest_ids(std::span<std::size_t const> ids)
{
    std::uint64_t digest = 0xcbf29ce484222325;
    for (std::size_t const id : ids)
    {
        digest = (digest ^ id) * 0x100000001b3;
    }
    return digest;
}
}
}
