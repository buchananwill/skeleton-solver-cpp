// skeleton_solver_parity: every case of the corpus and the families against upstream, by bits, sound or not
// (single-loop proof decisions 22, 23 and 25, holed solver proof decisions 20 and 21), its cases spread across the
// hardware threads and printed in case order (SSC.D651).
#include "case_solve.h"
#include "corpus_path.h"
#include "corpus_read.h"
#include "expect_read.h"
#include "finding_lines.h"
#include "parity/parity_verdict.h"
#include "solve_case_list.h"
#include "solve_comparison.h"

#include <skeleton_solver/stepped_solve_result.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <iostream>
#include <iterator>
#include <memory>
#include <optional>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/outcome_comparison.h>
#include <skeleton_solver_oracle/read_result.h>
#include <skeleton_solver_oracle/read_text.h>
#include <skeleton_solver_oracle/trace.h>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
enum class parity_exit { agreed = 0, unread_input = 1, disagreed = 2 };

// How a file that cannot be read is reported: as a test failure on the main thread, and not at all on a worker, whose
// unread case the main thread checks again in case order.
enum class read_report { test_failure, none };

// The cases, and what the workers found of each at the case's index: its differences, or nothing where a file could
// not be read. A worker writes each slot once, and the main thread reads them only once every worker has joined.
struct parity_work
{
    std::vector<listed_case> cases;
    std::vector<std::optional<std::vector<std::string>>> found;
    std::atomic<std::size_t> next{0};
};

[[nodiscard]] parity_exit check_parity();
// Every case worked across the hardware threads, every worker joined.
[[nodiscard]] std::shared_ptr<parity_work const> work_cases(std::vector<listed_case> cases);
// Returns once every worker it starts has joined.
void run_workers(std::shared_ptr<parity_work> const& work);
[[nodiscard]] std::size_t count_workers(std::size_t cases);
void work_next_cases(std::shared_ptr<parity_work> work);
[[nodiscard]] case_verdict check_worked_case(listed_case const& listed, std::string_view register_text,
                                             std::optional<std::vector<std::string>> const& found);
[[nodiscard]] case_verdict check_case(listed_case const& listed, std::string_view register_text);
[[nodiscard]] case_verdict judge_and_print_case(listed_case const& listed, std::string_view register_text,
                                                std::optional<std::vector<std::string>> const& differences);
// Nothing where the case's record or trace cannot be read, reported as `report` says.
[[nodiscard]] std::optional<std::vector<std::string>> find_case_differences(listed_case const& listed,
                                                                            read_report report);
// What `parse` makes of the oracle's file, or nothing where it cannot be read, reported as `report` says.
template <typename Parse>
[[nodiscard]] auto read_case_file(std::string_view relative, Parse parse, read_report report)
    -> decltype(expect_read(parse(relative)));
// `read_parsed` without the test failure.
template <typename Parse>
[[nodiscard]] auto read_quietly(std::string_view relative, Parse parse) -> decltype(expect_read(parse(relative)));
// `expect_read` without the test failure.
template <typename Value>
[[nodiscard]] std::optional<Value> take_read(skeleton_solver_oracle::read_result<Value> result);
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
    std::shared_ptr<parity_work const> const work = work_cases(list_solve_cases());
    std::vector<case_verdict> verdicts;
    for (std::size_t index = 0; index < work->cases.size(); ++index)
    {
        verdicts.push_back(check_worked_case(work->cases[index], *register_text, work->found[index]));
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

std::shared_ptr<parity_work const> work_cases(std::vector<listed_case> cases)
{
    std::size_t const count = cases.size();
    auto const work =
        std::make_shared<parity_work>(std::move(cases), std::vector<std::optional<std::vector<std::string>>>(count));
    run_workers(work);
    return work;
}

void run_workers(std::shared_ptr<parity_work> const& work)
{
    std::size_t const count = count_workers(work->cases.size());
    std::vector<std::jthread> workers;
    workers.reserve(count);
    for (std::size_t worker = 0; worker < count; ++worker)
    {
        workers.emplace_back(work_next_cases, work);
    }
}

std::size_t count_workers(std::size_t cases)
{
    // The hardware may report no count, and no more workers than cases are needed.
    std::size_t const hardware = std::thread::hardware_concurrency();
    return std::clamp(hardware, std::size_t{1}, (std::max)(cases, std::size_t{1}));
}

void work_next_cases(std::shared_ptr<parity_work> work)
{
    // Each solve checks the floating-point environment on this thread as its first act, as it does on the main thread,
    // and nothing here sets or repairs it (interactive demo worker decisions 24 to 26).
    for (std::size_t index = work->next.fetch_add(1); index < work->cases.size(); index = work->next.fetch_add(1))
    {
        work->found[index] = find_case_differences(work->cases[index], read_report::none);
    }
}

case_verdict check_worked_case(listed_case const& listed, std::string_view register_text,
                               std::optional<std::vector<std::string>> const& found)
{
    if (!found)
    {
        return check_case(listed, register_text);
    }
    return judge_and_print_case(listed, register_text, found);
}

case_verdict check_case(listed_case const& listed, std::string_view register_text)
{
    return judge_and_print_case(listed, register_text, find_case_differences(listed, read_report::test_failure));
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

std::optional<std::vector<std::string>> find_case_differences(listed_case const& listed, read_report report)
{
    std::optional<skeleton_solver_oracle::case_record> const record =
        read_case_file(listed.record.value, skeleton_solver_oracle::read_case, report);
    if (!record)
    {
        return std::nullopt;
    }
    skeleton_solver::stepped_solve_outcome const outcome = solve_case(record->input);
    std::vector<std::string> differences = skeleton_solver_oracle::find_outcome_differences(outcome, *record);
    // A refusal has no trace.
    if (std::holds_alternative<skeleton_solver::stepped_solve_result>(outcome))
    {
        std::optional<skeleton_solver_oracle::trace> const trace =
            read_case_file(listed.trace.value, skeleton_solver_oracle::read_trace, report);
        if (!trace)
        {
            return std::nullopt;
        }
        append_findings(differences, find_trace_differences(record->input, *trace));
    }
    return differences;
}

template <typename Parse>
auto read_case_file(std::string_view relative, Parse parse, read_report report)
    -> decltype(expect_read(parse(relative)))
{
    switch (report)
    {
    case read_report::test_failure:
        return read_parsed(relative, parse);
    case read_report::none:
        return read_quietly(relative, parse);
    }
    return std::nullopt;
}

template <typename Parse>
auto read_quietly(std::string_view relative, Parse parse) -> decltype(expect_read(parse(relative)))
{
    std::optional<std::string> const text = take_read(skeleton_solver_oracle::read_text(make_corpus_path(relative)));
    if (!text)
    {
        return std::nullopt;
    }
    return take_read(parse(*text));
}

template <typename Value>
std::optional<Value> take_read(skeleton_solver_oracle::read_result<Value> result)
{
    if (std::holds_alternative<skeleton_solver_oracle::read_failure>(result))
    {
        return std::nullopt;
    }
    return std::get<Value>(std::move(result));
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
