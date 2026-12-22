#include <optional>
#include <skeleton_solver_demo/live_solve.h>
#include <skeleton_solver_demo/panel_queries.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/solve_worker.h>
#include <skeleton_solver_demo/solved_outcome.h>
#include <skeleton_solver_oracle/outcome_comparison.h>
#include <string>
#include <utility>
#include <vector>

namespace skeleton_solver_demo
{
namespace detail
{
[[nodiscard]] bool has_current_outcome(session const& shown);
// Empty unless the current outcome is of an unedited opened case (demo 12).
[[nodiscard]] std::vector<std::string> find_record_differences(session const& shown);
}

void note_solve_request(session& changed, solve_generation generation)
{
    if (!changed.first)
    {
        changed.first = first_generation{generation};
    }
    changed.requested = requested_generation{generation};
}

void take_solved_outcome(session& changed, solved_outcome arrived)
{
    bool const is_of_session = changed.first && arrived.generation.value >= changed.first->value.value;
    if (!is_of_session)
    {
        return;
    }
    changed.solved = std::move(arrived);
    changed.differences = detail::find_record_differences(changed);
}

void update_solve(session& changed, solve_worker& worker)
{
    if (!changed.requested)
    {
        note_solve_request(changed, request_solve(worker, get_input(changed)));
    }
    std::optional<solved_outcome> arrived = poll_solve(worker);
    if (arrived)
    {
        take_solved_outcome(changed, std::move(*arrived));
    }
}

bool is_solving(session const& shown)
{
    return get_shown_origin(shown) == shown_origin::solved && !detail::has_current_outcome(shown);
}

namespace detail
{
bool has_current_outcome(session const& shown)
{
    return shown.requested && shown.solved && shown.solved->generation == shown.requested->value;
}

std::vector<std::string> find_record_differences(session const& shown)
{
    bool const is_comparable = is_unedited_case(shown) && has_current_outcome(shown);
    if (!shown.opened || !shown.solved || !is_comparable)
    {
        return {};
    }
    return skeleton_solver_oracle::find_outcome_differences(shown.solved->outcome, *shown.opened);
}
}
}
