// skeleton_solver_parity: every single-loop case of the corpus and the families against upstream, by bits, sound or not
// (single-loop proof decisions 22 to 25).
#include "case_solve.h"
#include "corpus_read.h"
#include "expect_read.h"
#include "finding_lines.h"
#include "solve_case_list.h"
#include "solve_comparison.h"

#include <skeleton_solver/stepped_solve_result.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <iostream>
#include <iterator>
#include <optional>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/outcome_comparison.h>
#include <skeleton_solver_oracle/read_text.h>
#include <skeleton_solver_oracle/solve_index.h>
#include <skeleton_solver_oracle/trace.h>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
enum class exit_code { agreed = 0, disagreed = 1 };

enum class case_verdict {
    equal,
    excused,
    unexcused,
    awaiting, // holed, which node 8 solves
};

[[nodiscard]] exit_code check_parity();
[[nodiscard]] case_verdict check_case(listed_case const& listed,
                                      std::vector<skeleton_solver_oracle::solve_case_entry> const& families,
                                      std::string_view register_text);
[[nodiscard]] bool is_holed(case_shape shape);
[[nodiscard]] std::optional<skeleton_solver_oracle::deviation_name>
find_deviation(listed_case const& listed, std::vector<skeleton_solver_oracle::solve_case_entry> const& families);
[[nodiscard]] bool is_on_deviation_row(skeleton_solver_oracle::deviation_name const& deviation,
                                       std::string_view register_text);
[[nodiscard]] std::vector<std::string> find_case_differences(listed_case const& listed);
[[nodiscard]] std::vector<std::string> find_listed_trace_differences(listed_case const& listed,
                                                                     skeleton_solver_oracle::case_input const& input);
void print_summary(std::vector<case_verdict> const& verdicts);

exit_code check_parity()
{
    std::optional<std::vector<skeleton_solver_oracle::solve_case_entry>> const families =
        read_parsed("solve/index.txt", skeleton_solver_oracle::read_solve_index);
    std::optional<std::string> const register_text =
        expect_read(skeleton_solver_oracle::read_text(SKELETON_SOLVER_DIFFERENCE_REGISTER));
    if (!families || !register_text)
    {
        return exit_code::disagreed;
    }
    std::vector<case_verdict> verdicts;
    for (listed_case const& listed : list_solve_cases())
    {
        verdicts.push_back(check_case(listed, *families, *register_text));
    }
    print_summary(verdicts);
    // A file that could not be read is a test failure outside any test.
    bool const has_read_failure = testing::UnitTest::GetInstance()->ad_hoc_test_result().Failed();
    bool const has_difference = std::ranges::find(verdicts, case_verdict::unexcused) != verdicts.end();
    return has_read_failure || has_difference ? exit_code::disagreed : exit_code::agreed;
}

case_verdict check_case(listed_case const& listed,
                        std::vector<skeleton_solver_oracle::solve_case_entry> const& families,
                        std::string_view register_text)
{
    if (is_holed(listed.shape))
    {
        return case_verdict::awaiting;
    }
    std::optional<skeleton_solver_oracle::deviation_name> const deviation = find_deviation(listed, families);
    if (deviation && !is_on_deviation_row(*deviation, register_text))
    {
        std::cout << "unknown " << listed.id.value << ": " << deviation->value
                  << " is on no deviation row of the difference register\n";
        return case_verdict::unexcused;
    }
    std::vector<std::string> const differences = find_case_differences(listed);
    if (differences.empty())
    {
        return case_verdict::equal;
    }
    if (deviation)
    {
        std::cout << "excused " << listed.id.value << ' ' << deviation->value << '\n';
        return case_verdict::excused;
    }
    std::cout << "differs " << listed.id.value << ": " << differences.front() << " (" << differences.size()
              << " in all)\n";
    return case_verdict::unexcused;
}

bool is_holed(case_shape shape)
{
    switch (shape)
    {
    case case_shape::single_loop:
    case case_shape::unwound:
        return false;
    case case_shape::holed_roster:
    case case_shape::holed_sweep:
        return true;
    }
    return false;
}

std::optional<skeleton_solver_oracle::deviation_name>
find_deviation(listed_case const& listed, std::vector<skeleton_solver_oracle::solve_case_entry> const& families)
{
    auto const found = std::ranges::find_if(families, [&listed](skeleton_solver_oracle::solve_case_entry const& entry) {
        return skeleton_solver_oracle::make_solve_case_path(entry) == listed.record.value;
    });
    return found == families.end() ? std::nullopt : found->deviation;
}

bool is_on_deviation_row(skeleton_solver_oracle::deviation_name const& deviation, std::string_view register_text)
{
    // The index's `diff_67` is the register's `DIFF-67`; the reader holds the name to that form.
    constexpr std::string_view index_prefix = "diff_";
    std::string const opening = "\n| DIFF-" + deviation.value.substr(index_prefix.size()) + " |";
    std::size_t const start = register_text.find(opening);
    if (start == std::string_view::npos)
    {
        return false;
    }
    std::string_view const from_row = register_text.substr(start + 1);
    return from_row.substr(0, from_row.find('\n')).find("| deviation |") != std::string_view::npos;
}

std::vector<std::string> find_case_differences(listed_case const& listed)
{
    std::optional<skeleton_solver_oracle::case_record> const record = read_listed_case(listed);
    if (!record)
    {
        return {"no record could be read"};
    }
    skeleton_solver::stepped_solve_outcome const outcome = solve_case(record->input);
    std::vector<std::string> differences = skeleton_solver_oracle::find_outcome_differences(outcome, *record);
    // A refusal has no trace.
    if (std::holds_alternative<skeleton_solver::stepped_solve_result>(outcome))
    {
        append_findings(differences, find_listed_trace_differences(listed, record->input));
    }
    return differences;
}

std::vector<std::string> find_listed_trace_differences(listed_case const& listed,
                                                       skeleton_solver_oracle::case_input const& input)
{
    std::optional<skeleton_solver_oracle::trace> const trace =
        read_parsed(listed.trace.value, skeleton_solver_oracle::read_trace);
    if (!trace)
    {
        return {"no trace could be read"};
    }
    return find_trace_differences(input, *trace);
}

void print_summary(std::vector<case_verdict> const& verdicts)
{
    auto const awaiting = std::ranges::count(verdicts, case_verdict::awaiting);
    std::cout << "parity " << std::ssize(verdicts) - awaiting << " equal "
              << std::ranges::count(verdicts, case_verdict::equal) << " excused "
              << std::ranges::count(verdicts, case_verdict::excused) << " awaiting " << awaiting << '\n';
}
}

int main()
{
    // So that a file that cannot be read is printed with its fault.
    testing::InitGoogleTest();
    return static_cast<int>(skeleton_solver_tests::detail::check_parity());
}
