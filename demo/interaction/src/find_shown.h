#pragma once

#include <functional>
#include <optional>
#include <skeleton_solver_demo/session.h>
#include <variant>

namespace skeleton_solver_demo::detail
{
// The shown outcome where it is of this kind, or nothing where it is of another and where there is none.
template <typename Alternative>
[[nodiscard]] std::optional<std::reference_wrapper<Alternative const>> find_shown(session const& shown)
{
    shown_outcome const outcome = get_shown_outcome(shown);
    if (!outcome || !std::holds_alternative<Alternative>(outcome->get()))
    {
        return std::nullopt;
    }
    return std::cref(std::get<Alternative>(outcome->get()));
}
}
