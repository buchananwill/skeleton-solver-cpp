#pragma once

#include <skeleton_solver/winding_policy.h>

#include <optional>
#include <string_view>

namespace skeleton_solver_demo::detail
{
// The words a case file's records are made of, which the reader and the writer of the input take alike.
inline constexpr std::string_view format_line = "skeleton_case 1";
inline constexpr std::string_view loops_word = "loops";
inline constexpr std::string_view loop_word = "loop";
inline constexpr std::string_view vertex_word = "vertex";
inline constexpr std::string_view weights_word = "weights";
inline constexpr std::string_view option_word = "option";
inline constexpr std::string_view perceptual_floor_word = "perceptual_floor";
inline constexpr std::string_view noise_floor_word = "noise_floor";
inline constexpr std::string_view winding_word = "winding";
inline constexpr std::string_view outcome_word = "outcome";
inline constexpr std::string_view end_word = "end";
inline constexpr std::string_view absent_word = "-";

[[nodiscard]] std::string_view spell_winding(skeleton_solver::winding_policy policy);
[[nodiscard]] std::optional<skeleton_solver::winding_policy> find_winding(std::string_view word);
}
