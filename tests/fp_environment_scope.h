#pragma once

#include <cfenv>
#include <cstdint>

namespace skeleton_solver_tests
{
struct fp_environment_scope
{
    std::fenv_t saved{};

    fp_environment_scope();
    fp_environment_scope(fp_environment_scope const&) = delete;
    fp_environment_scope& operator=(fp_environment_scope const&) = delete;
    ~fp_environment_scope();
};

[[nodiscard]] std::uint64_t read_control_register();
void write_control_register(std::uint64_t value);
[[nodiscard]] std::uint64_t flush_to_zero_bits();

void add_fp_environment_listener();
}
