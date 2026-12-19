#include "record_words.h"

#include <skeleton_solver/winding_policy.h>

#include <algorithm>
#include <array>
#include <optional>
#include <string_view>
#include <utility>

namespace skeleton_solver_demo::detail
{
using winding_name = std::pair<std::string_view, skeleton_solver::winding_policy>;

inline constexpr std::array<winding_name, 2> winding_names{{
    {"normalise", skeleton_solver::winding_policy::normalise},
    {"as_given", skeleton_solver::winding_policy::as_given},
}};

std::string_view spell_winding(skeleton_solver::winding_policy policy)
{
    std::array<winding_name, 2>::const_iterator const found =
        std::ranges::find(winding_names, policy, &winding_name::second);
    return found == winding_names.end() ? winding_names.front().first : found->first;
}

std::optional<skeleton_solver::winding_policy> find_winding(std::string_view word)
{
    std::array<winding_name, 2>::const_iterator const found =
        std::ranges::find(winding_names, word, &winding_name::first);
    if (found == winding_names.end())
    {
        return std::nullopt;
    }
    return found->second;
}
}
