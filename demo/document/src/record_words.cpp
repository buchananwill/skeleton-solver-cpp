#include "record_words.h"

#include <skeleton_solver/winding_policy.h>

#include <algorithm>
#include <array>
#include <optional>
#include <ranges>
#include <string_view>

namespace skeleton_solver_demo::detail
{
inline constexpr std::array<skeleton_solver::winding_policy, 2> winding_policies{
    skeleton_solver::winding_policy::normalise, skeleton_solver::winding_policy::as_given};

// The words of winding_names in the oracle reader's case_input_records.cpp, as this library links core alone.
std::string_view spell_winding(skeleton_solver::winding_policy policy)
{
    switch (policy)
    {
    case skeleton_solver::winding_policy::normalise:
        return "normalise";
    case skeleton_solver::winding_policy::as_given:
        return "as_given";
    }
    return "unknown";
}

std::optional<skeleton_solver::winding_policy> find_winding(std::string_view word)
{
    std::ranges::iterator_t<decltype(winding_policies)> const found =
        std::ranges::find(winding_policies, word, spell_winding);
    if (found == winding_policies.end())
    {
        return std::nullopt;
    }
    return *found;
}
}
