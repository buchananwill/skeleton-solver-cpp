#pragma once

#include <cstdint>
#include <skeleton_solver_oracle/read_result.h>
#include <string>
#include <string_view>
#include <vector>

namespace skeleton_solver_oracle
{
struct number_vector
{
    std::string token;
    std::uint64_t bits{};
};

[[nodiscard]] read_result<std::vector<number_vector>> read_numbers(std::string_view text);
}
