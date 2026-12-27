#include "parity/parity_verdict.h"
#include "single_loop_rows.h"
#include "solve_case_list.h"
#include "test_registry.h"

#include <gtest/gtest.h>

#include <array>
#include <optional>
#include <skeleton_solver_oracle/solve_index.h>
#include <string>
#include <string_view>
#include <vector>

namespace skeleton_solver_tests::detail
{
// The candidate row stands before a deviation row, so that a reading past its own line is seen.
inline constexpr std::string_view planted_register = "| Row | Behaviour | Class |\n"
                                                     "| DIFF-15 | Culling | candidate |\n"
                                                     "| DIFF-67 | A sort | deviation |\n";

enum class planted_outcome { agreeing, differing };

struct parity_row
{
    std::string_view name;
    std::string_view deviation; // empty: the index marks none
    planted_outcome outcome{};
    case_verdict expected{};
    case_shape shape = case_shape::single_loop;
};

inline constexpr std::array<parity_row, 9> parity_rows{{
    {.name = "equal", .deviation = "", .outcome = planted_outcome::agreeing, .expected = case_verdict::equal},
    {.name = "differs", .deviation = "", .outcome = planted_outcome::differing, .expected = case_verdict::differs},
    {.name = "excused",
     .deviation = "diff_67",
     .outcome = planted_outcome::differing,
     .expected = case_verdict::excused},
    {.name = "marked_equal",
     .deviation = "diff_67",
     .outcome = planted_outcome::agreeing,
     .expected = case_verdict::equal},
    {.name = "unknown_mark",
     .deviation = "diff_99",
     .outcome = planted_outcome::differing,
     .expected = case_verdict::unknown_mark},
    {.name = "candidate_row",
     .deviation = "diff_15",
     .outcome = planted_outcome::agreeing,
     .expected = case_verdict::unknown_mark},
    {.name = "shorter_number",
     .deviation = "diff_6",
     .outcome = planted_outcome::differing,
     .expected = case_verdict::unknown_mark},
    {.name = "holed_marked_differs",
     .deviation = "diff_67",
     .outcome = planted_outcome::differing,
     .expected = case_verdict::holed_mark,
     .shape = case_shape::holed_family},
    {.name = "holed_marked_equal",
     .deviation = "diff_67",
     .outcome = planted_outcome::agreeing,
     .expected = case_verdict::holed_mark,
     .shape = case_shape::holed_roster},
}};

void check_parity_row(parity_row const& row);

void add_parity_verdict_rows()
{
    for (parity_row const& row : parity_rows)
    {
        add_test("skeleton.single_loop.parity." + std::string{row.name}, [row] { check_parity_row(row); });
    }
}

void check_parity_row(parity_row const& row)
{
    std::optional<skeleton_solver_oracle::deviation_name> const deviation =
        row.deviation.empty() ? std::nullopt
                              : std::optional{skeleton_solver_oracle::deviation_name{std::string{row.deviation}}};
    std::vector<std::string> const differences = row.outcome == planted_outcome::differing
                                                     ? std::vector<std::string>{"a planted difference"}
                                                     : std::vector<std::string>{};
    listed_case const listed{.id = {},
                             .name = {},
                             .origin = case_origin::family,
                             .shape = row.shape,
                             .mark = index_mark::none,
                             .deviation = deviation,
                             .record = {},
                             .trace = {}};
    EXPECT_EQ(judge_listed_case(listed, planted_register, differences), row.expected);
}
}
