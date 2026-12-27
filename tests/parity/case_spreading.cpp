#include "parity/case_spreading.h"

#include "case_solve.h"
#include "finding_lines.h"
#include "listed_trace_comparison.h"
#include "solve_case_list.h"

#include <skeleton_solver/stepped_solve_result.h>

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <functional>
#include <optional>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/outcome_comparison.h>
#include <skeleton_solver_oracle/read_result.h>
#include <string>
#include <thread>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
// One slot per case, each written once by the worker that claims its index.
struct case_claims
{
    std::vector<std::optional<case_finding>> found;
    std::atomic<std::size_t> next{0};
};

// Returns once every worker it starts has joined.
void run_workers(std::vector<listed_case> const& cases, case_claims& claims);
[[nodiscard]] std::size_t count_workers(std::size_t cases);
void work_next_cases(std::vector<listed_case> const& cases, case_claims& claims);
[[nodiscard]] case_finding find_case_differences(listed_case const& listed);

std::vector<std::optional<case_finding>> find_spread_findings(std::vector<listed_case> const& cases)
{
    case_claims claims{.found = std::vector<std::optional<case_finding>>(cases.size())};
    run_workers(cases, claims);
    return std::move(claims.found);
}

void run_workers(std::vector<listed_case> const& cases, case_claims& claims)
{
    std::size_t const count = count_workers(cases.size());
    std::vector<std::jthread> workers;
    workers.reserve(count);
    for (std::size_t worker = 0; worker < count; ++worker)
    {
        workers.emplace_back(work_next_cases, std::cref(cases), std::ref(claims));
    }
}

std::size_t count_workers(std::size_t cases)
{
    // The hardware may report no count, and no more workers than cases are needed.
    std::size_t const hardware = std::thread::hardware_concurrency();
    return std::clamp(hardware, std::size_t{1}, (std::max)(cases, std::size_t{1}));
}

void work_next_cases(std::vector<listed_case> const& cases, case_claims& claims)
{
    // Each solve checks the floating-point environment on this thread as its first act, as it does on the main thread,
    // and nothing here sets or repairs it (interactive demo worker decisions 24 to 26).
    for (std::size_t index = claims.next.fetch_add(1); index < cases.size(); index = claims.next.fetch_add(1))
    {
        claims.found[index] = find_case_differences(cases[index]);
    }
}

case_finding find_case_differences(listed_case const& listed)
{
    skeleton_solver_oracle::read_result<skeleton_solver_oracle::case_record> const record =
        read_listed_case_result(listed);
    if (std::holds_alternative<skeleton_solver_oracle::read_failure>(record))
    {
        return std::get<skeleton_solver_oracle::read_failure>(record);
    }
    auto const& read = std::get<skeleton_solver_oracle::case_record>(record);
    skeleton_solver::stepped_solve_outcome const outcome = solve_case(read.input);
    std::vector<std::string> differences = skeleton_solver_oracle::find_outcome_differences(outcome, read);
    // A refusal has no trace.
    if (!std::holds_alternative<skeleton_solver::stepped_solve_result>(outcome))
    {
        return differences;
    }
    case_finding traced = find_listed_trace_result(listed, read.input);
    if (std::holds_alternative<skeleton_solver_oracle::read_failure>(traced))
    {
        return traced;
    }
    append_findings(differences, std::get<std::vector<std::string>>(std::move(traced)));
    return differences;
}
}
