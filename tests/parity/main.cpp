// skeleton_solver_parity: every case of the corpus and the families against upstream, by bits, sound or not
// (single-loop proof decisions 22, 23 and 25, holed solver proof decisions 20 and 21).
#include "case_solve.h"
#include "expect_read.h"
#include "finding_lines.h"
#include "listed_trace_comparison.h"
#include "parity/parity_verdict.h"
#include "solve_case_list.h"

#include <skeleton_solver/stepped_solve_result.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <iostream>
#include <iterator>
#include <optional>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/outcome_comparison.h>
#include <skeleton_solver_oracle/read_text.h>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
enum class parity_exit { agreed = 0, unread_input = 1, disagreed = 2 };

[[nodiscard]] parity_exit check_parity();
[[nodiscard]] case_verdict check_case(listed_case const& listed, std::string_view register_text);
// Nothing and a test failure where the case's record or trace cannot be read.
[[nodiscard]] std::optional<std::vector<std::string>> find_case_differences(listed_case const& listed);
void print_case(listed_case const& listed, case_verdict verdict, std::vector<std::string> const& differences);
void print_summary(std::vector<case_verdict> const& verdicts);

parity_exit check_parity()
{
    std::optional<std::string> const register_text =
        expect_read(skeleton_solver_oracle::read_text(SKELETON_SOLVER_DIFFERENCE_REGISTER));
    if (!register_text)
    {
        return parity_exit::unread_input;
    }
    std::vector<case_verdict> verdicts;
    for (listed_case const& listed : list_solve_cases())
    {
        verdicts.push_back(check_case(listed, *register_text));
    }
    print_summary(verdicts);
    // A file that could not be read is a test failure outside any test.
    if (testing::UnitTest::GetInstance()->ad_hoc_test_result().Failed())
    {
        return parity_exit::unread_input;
    }
    bool const has_failure = std::ranges::any_of(verdicts, [](case_verdict verdict) {
        return verdict == case_verdict::differs || verdict == case_verdict::unknown_mark
               || verdict == case_verdict::holed_mark;
    });
    return has_failure ? parity_exit::disagreed : parity_exit::agreed;
}

case_verdict check_case(listed_case const& listed, std::string_view register_text)
{
    std::optional<std::vector<std::string>> const differences = find_case_differences(listed);
    if (!differences)
    {
        print_case(listed, case_verdict::unread, {});
        return case_verdict::unread;
    }
    case_verdict const verdict = judge_listed_case(listed, register_text, *differences);
    print_case(listed, verdict, *differences);
    return verdict;
}

std::optional<std::vector<std::string>> find_case_differences(listed_case const& listed)
{
    std::optional<skeleton_solver_oracle::case_record> const record = read_listed_case(listed);
    if (!record)
    {
        return std::nullopt;
    }
    skeleton_solver::stepped_solve_outcome const outcome = solve_case(record->input);
    std::vector<std::string> differences = skeleton_solver_oracle::find_outcome_differences(outcome, *record);
    // A refusal has no trace.
    if (std::holds_alternative<skeleton_solver::stepped_solve_result>(outcome))
    {
        std::optional<std::vector<std::string>> traced = find_listed_trace_differences(listed, record->input);
        if (!traced)
        {
            return std::nullopt;
        }
        append_findings(differences, std::move(*traced));
    }
    return differences;
}

void print_case(listed_case const& listed, case_verdict verdict, std::vector<std::string> const& differences)
{
    std::string const deviation = listed.deviation ? listed.deviation->value : std::string{};
    switch (verdict)
    {
    case case_verdict::equal:
        break;
    case case_verdict::excused:
        std::cout << "excused " << listed.id.value << ' ' << deviation << '\n';
        break;
    case case_verdict::differs:
        std::cout << "differs " << listed.id.value << ": " << differences.front() << " (" << differences.size()
                  << " in all)\n";
        break;
    case case_verdict::unknown_mark:
        std::cout << "unknown " << listed.id.value << ": " << deviation
                  << " is on no deviation row of the difference register\n";
        break;
    case case_verdict::holed_mark:
        std::cout << "marked " << listed.id.value << ": " << deviation
                  << " marks a holed case, which no deviation excuses\n";
        break;
    case case_verdict::unread:
        std::cout << "unread " << listed.id.value << '\n';
        break;
    }
}

void print_summary(std::vector<case_verdict> const& verdicts)
{
    std::ptrdiff_t const compared = std::ssize(verdicts) - std::ranges::count(verdicts, case_verdict::unread);
    std::cout << "parity " << compared << " equal " << std::ranges::count(verdicts, case_verdict::equal) << " excused "
              << std::ranges::count(verdicts, case_verdict::excused) << '\n';
}
}

int main()
{
    // So that a file that cannot be read is printed with its fault.
    testing::InitGoogleTest();
    return static_cast<int>(skeleton_solver_tests::detail::check_parity());
}
