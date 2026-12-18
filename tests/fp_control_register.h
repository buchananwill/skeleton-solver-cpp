#pragma once

#include <cstdint>

namespace skeleton_solver_tests
{
#if defined(__x86_64__) || defined(_M_X64)
inline constexpr std::uint64_t flush_results_bit = 0x8000;
inline constexpr std::uint64_t zero_subnormal_inputs_bit = 0x40;
inline constexpr std::uint64_t input_flush_fallback_bit = zero_subnormal_inputs_bit;
#elif defined(__aarch64__) || defined(_M_ARM64)
inline constexpr std::uint64_t flush_results_bit = std::uint64_t{1} << 24;
// FPCR.FIZ reads back only with FEAT_AFP; without it FZ, which flushes results too, is the one way to flush inputs.
inline constexpr std::uint64_t zero_subnormal_inputs_bit = 0x1;
inline constexpr std::uint64_t input_flush_fallback_bit = flush_results_bit;
#else
#error "skeleton_solver tests: the floating-point control register of this architecture is not known"
#endif
inline constexpr std::uint64_t flush_bits = flush_results_bit | zero_subnormal_inputs_bit;

[[nodiscard]] std::uint64_t read_control_register();
void write_control_register(std::uint64_t value);
}
