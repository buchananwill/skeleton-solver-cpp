// skeleton_solver_parity: every case of the corpus and the families against upstream, by bits, sound or not
// (single-loop proof decisions 22, 23 and 25, holed solver proof decisions 20 and 21), its cases spread across the
// hardware threads and printed in case order (SSC.D651).
#include "expect_read.h"
#include "parity/case_spreading.h"
#include "parity/parity_verdict.h"
#include "solve_case_list.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <iostream>
#include <iterator>
#include <optional>
#include <skeleton_solver_oracle/read_text.h>
#include <string>
#include <string_view>
#include <vector>

namespace skeleton_solver_tests::detail
{
enum class parity_exit { agreed = 0, unread_input = 1, disagreed = 2 };

[[nodiscard]] parity_exit check_parity();
// Reports the case's read failure, or its empty slot, as a test failure on this thread, in case order.
[[nodiscard]] case_verdict check_found_case(listed_case const& listed, std::string_view register_text,
                                            std::optional<case_finding> const& found);
[[nodiscard]] case_verdict judge_and_print_case(listed_case const& listed, std::string_view register_text,
                                                std::optional<std::vector<std::string>> const& differences);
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
    std::vector<listed_case> const cases = list_solve_cases();
    std::vector<std::optional<case_finding>> const found = find_spread_findings(cases);
    std::vector<case_verdict> verdicts;
    for (std::size_t index = 0; index < cases.size(); ++index)
    {
        verdicts.push_back(check_found_case(cases[index], *register_text, found[index]));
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

case_verdict check_found_case(listed_case const& listed, std::string_view register_text,
                              std::optional<case_finding> const& found)
{
    if (!found)
    {
        ADD_FAILURE() << "no worker checked " << listed.id.value;
        return judge_and_print_case(listed, register_text, std::nullopt);
    }
    return judge_and_print_case(listed, register_text, expect_read(*found));
}

case_verdict judge_and_print_case(listed_case const& listed, std::string_view register_text,
                                  std::optional<std::vector<std::string>> const& differences)
{
    if (!differences)
    {
        print_case(listed, case_verdict::unread, {});
        return case_verdict::unread;
    }
    case_verdict const verdict = judge_listed_case(listed, register_text, *differences);
    print_case(listed, verdict, *differences);
    return verdict;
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
