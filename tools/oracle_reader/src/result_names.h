#pragma once

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/input_refusal.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <string_view>
#include <utility>

namespace skeleton_solver_oracle::detail
{
inline constexpr std::array<std::pair<std::string_view, skeleton_solver::refusal_kind>, 15> refusal_names{{
    {"too_few_vertices", skeleton_solver::refusal_kind::too_few_vertices},
    {"non_finite_vertex", skeleton_solver::refusal_kind::non_finite_vertex},
    {"weight_count", skeleton_solver::refusal_kind::weight_count},
    {"weight_not_finite_positive", skeleton_solver::refusal_kind::weight_not_finite_positive},
    {"weight_ratio", skeleton_solver::refusal_kind::weight_ratio},
    {"weight_change_without_corner", skeleton_solver::refusal_kind::weight_change_without_corner},
    {"mis_wound_loop", skeleton_solver::refusal_kind::mis_wound_loop},
    {"loop_conflict", skeleton_solver::refusal_kind::loop_conflict},
    {"self_intersecting", skeleton_solver::refusal_kind::self_intersecting},
    {"outline_touches_itself", skeleton_solver::refusal_kind::outline_touches_itself},
    {"outline_without_area", skeleton_solver::refusal_kind::outline_without_area},
    {"invalid_option", skeleton_solver::refusal_kind::invalid_option},
    {"input_too_large", skeleton_solver::refusal_kind::input_too_large},
    {"unsupported_floating_point_environment", skeleton_solver::refusal_kind::unsupported_floating_point_environment},
    {"extent_out_of_range", skeleton_solver::refusal_kind::extent_out_of_range},
}};

inline constexpr std::array<std::pair<std::string_view, skeleton_solver::causality_oracle>, 4> oracle_names{{
    {"offset", skeleton_solver::causality_oracle::offset},
    {"clearance", skeleton_solver::causality_oracle::clearance},
    {"direction", skeleton_solver::causality_oracle::direction},
    {"rate", skeleton_solver::causality_oracle::rate},
}};

// The word the files spell a value with, and nothing for a value they do not name.
template <typename Value, std::size_t Count>
[[nodiscard]] std::string_view spell_named(std::array<std::pair<std::string_view, Value>, Count> const& names,
                                           Value value)
{
    typename std::array<std::pair<std::string_view, Value>, Count>::const_iterator const found =
        std::ranges::find(names, value, &std::pair<std::string_view, Value>::second);
    return found == names.end() ? std::string_view{} : found->first;
}
}
