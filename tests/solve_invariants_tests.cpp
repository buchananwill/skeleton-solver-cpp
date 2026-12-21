#include "corpus_read.h"
#include "solve_invariants.h"
#include "solve_invariants_rows.h"
#include "suites.h"
#include "test_registry.h"

#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/stepped_solve_result.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <optional>
#include <skeleton_solver_oracle/case_record.h>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_tests
{
namespace detail
{
inline constexpr skeleton_solver::perceptual_floor_length default_floor{1e-6};

[[nodiscard]] std::optional<skeleton_solver::solve_result> read_solved_pentagon_house();
[[nodiscard]] std::string join_findings(std::vector<std::string> const& found);
void check_sound_result();
void check_unsound_row(unsound_row const& row);
}

void add_solve_invariants_tests()
{
    add_test("skeleton.solve_invariants.sound_result_has_no_finding", detail::check_sound_result);
    for (detail::unsound_row const& row : detail::make_unsound_rows())
    {
        add_test("skeleton.solve_invariants.unsound_" + row.name, [row] { detail::check_unsound_row(row); });
    }
}

namespace detail
{
std::optional<skeleton_solver::solve_result> read_solved_pentagon_house()
{
    std::optional<skeleton_solver_oracle::case_record> const record =
        read_parsed("cases/single/pentagon_house.case", skeleton_solver_oracle::read_case);
    if (!record)
    {
        return std::nullopt;
    }
    if (!std::holds_alternative<skeleton_solver::stepped_solve_result>(record->outcome))
    {
        ADD_FAILURE() << "pentagon_house is recorded as refused";
        return std::nullopt;
    }
    return std::get<skeleton_solver::stepped_solve_result>(record->outcome).result;
}

std::string join_findings(std::vector<std::string> const& found)
{
    std::string joined;
    for (std::string const& finding : found)
    {
        joined += "\n  " + finding;
    }
    return joined;
}

void check_sound_result()
{
    std::optional<skeleton_solver::solve_result> const base = read_solved_pentagon_house();
    if (base)
    {
        std::vector<std::string> const found = find_unsoundness(*base, default_floor);
        EXPECT_TRUE(found.empty()) << join_findings(found);
    }
}

void check_unsound_row(unsound_row const& row)
{
    std::optional<skeleton_solver::solve_result> base = read_solved_pentagon_house();
    if (!base)
    {
        return;
    }
    std::vector<std::string> const expected = row.make_unsound(*base);
    ASSERT_FALSE(expected.empty()) << "the plant found nothing to change";
    std::vector<std::string> const found = find_unsoundness(*base, default_floor);
    for (std::string const& start : expected)
    {
        auto const is_start = [&start](std::string const& finding) { return finding.starts_with(start); };
        EXPECT_TRUE(std::ranges::any_of(found, is_start))
            << "no finding starts with: " << start << join_findings(found);
    }
}
}
}
