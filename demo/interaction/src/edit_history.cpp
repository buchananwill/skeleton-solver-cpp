#include <cstddef>
#include <iterator>
#include <optional>
#include <skeleton_solver_demo/edit.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/solve_input.h>
#include <utility>

namespace skeleton_solver_demo
{
edit_history::edit_history(solve_input const& first) : states_{first} {}

solve_input const& edit_history::get_current() const
{
    return states_[current_];
}

bool edit_history::is_at_first_state() const
{
    return current_ == 0;
}

bool edit_history::is_at_last_state() const
{
    return current_ == edits_.size();
}

void edit_history::commit(solve_input state, edit made)
{
    auto const kept_edits = static_cast<std::ptrdiff_t>(current_);
    states_.erase(std::next(states_.begin(), kept_edits + 1), states_.end());
    edits_.erase(std::next(edits_.begin(), kept_edits), edits_.end());
    states_.push_back(std::move(state));
    edits_.push_back(made);
    ++current_;
}

std::optional<edit> edit_history::undo()
{
    if (current_ == 0)
    {
        return std::nullopt;
    }
    --current_;
    return edits_[current_];
}

std::optional<edit> edit_history::redo()
{
    if (current_ == edits_.size())
    {
        return std::nullopt;
    }
    ++current_;
    return edits_[current_ - 1];
}
}
