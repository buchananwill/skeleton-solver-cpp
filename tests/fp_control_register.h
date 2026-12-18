#pragma once

#include <cstdint>

namespace skeleton_solver_tests
{
#if defined(__x86_64__) || defined(_M_X64)
inline constexpr std::uint64_t flush_results_bit = 0x8000;
inline constexpr std::uint64_t zero_subnormal_inputs_bit = 0x40;
#elif defined(__aarch64__) || defined(_M_ARM64)
inline constexpr std::uint64_t flush_results_bit = std::uint64_t{1} << 24;
inline constexpr std::uint64_t zero_subnormal_inputs_bit = 0x1;
#else
#error "skeleton_solver tests: the floating-point control register of this architecture is not known"
#endif
inline constexpr std::uint64_t flush_bits = flush_results_bit | zero_subnormal_inputs_bit;

[[nodiscard]] std::uint64_t read_control_register();
void write_control_register(std::uint64_t value);
// Both report whether the bits they set read back.
[[nodiscard]] bool set_control_bits(std::uint64_t bits);
[[nodiscard]] bool flush_subnormal_inputs();
}
