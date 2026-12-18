#pragma once

#include <cstdint>
#include <optional>
#include <string_view>

namespace skeleton_solver_oracle
{
[[nodiscard]] std::optional<double> parse_number(std::string_view token);
[[nodiscard]] std::optional<int> parse_count(std::string_view token);          // also an id
[[nodiscard]] std::optional<int> parse_integer(std::string_view token);        // signed
[[nodiscard]] std::optional<std::uint64_t> parse_bits(std::string_view token); // 16 lower-case hexadecimal digits
}
