#pragma once

#include "wavefront_member.h"

#include <cstddef>
#include <optional>
#include <set>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

// wavefront-links.ts orbit, read whole.
namespace skeleton_solver::detail
{
// A member's place in a set: an id and a token never share one.
[[nodiscard]] inline std::pair<std::size_t, int> make_orbit_key(wavefront_member member)
{
    return {member.index(), std::visit([](auto held) { return held.value; }, member)};
}

// The members after `start`, each the `next` of the one before; the walk ends before a member it has given, `start`
// included, and at an absent link, so it ends on any links, sound or broken.
template <typename Next>
    requires std::is_invocable_r_v<std::optional<wavefront_member>, Next const&, wavefront_member>
[[nodiscard]] std::vector<wavefront_member> find_orbit(Next const& next, wavefront_member start)
{
    std::vector<wavefront_member> orbit;
    std::set<std::pair<std::size_t, int>> seen{make_orbit_key(start)};
    for (std::optional<wavefront_member> link = next(start);
         link.has_value() && seen.insert(make_orbit_key(*link)).second; link = next(orbit.back()))
    {
        orbit.push_back(*link);
    }
    return orbit;
}
}
