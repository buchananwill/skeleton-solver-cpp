#include "fp_control_register.h"

#include <cstdint>

#if defined(__x86_64__) || defined(_M_X64)
#include "fail_run.h"

#include <string>
#include <utility>
#include <xmmintrin.h>
#endif

namespace skeleton_solver_tests
{
namespace detail
{
std::uint64_t read_hardware_register();
void write_hardware_register(std::uint64_t value);

#if defined(__x86_64__) || defined(_M_X64)
inline constexpr std::uint64_t status_flag_bits = 0x3F;

std::uint64_t read_hardware_register()
{
    return _mm_getcsr();
}

void write_hardware_register(std::uint64_t value)
{
    if (!std::in_range<unsigned int>(value))
    {
        fail_run(std::to_string(value) + " is no MXCSR value");
    }
    _mm_setcsr(static_cast<unsigned int>(value));
}
#elif defined(__aarch64__) || defined(_M_ARM64)
inline constexpr std::uint64_t status_flag_bits = 0;

std::uint64_t read_hardware_register()
{
    std::uint64_t value = 0;
    __asm__ __volatile__("mrs %0, fpcr" : "=r"(value));
    return value;
}

void write_hardware_register(std::uint64_t value)
{
    __asm__ __volatile__("msr fpcr, %0" : : "r"(value));
}
#endif
}

std::uint64_t read_control_register()
{
    return detail::read_hardware_register() & ~detail::status_flag_bits;
}

void write_control_register(std::uint64_t value)
{
    std::uint64_t const status = detail::read_hardware_register() & detail::status_flag_bits;
    detail::write_hardware_register(status | (value & ~detail::status_flag_bits));
}

bool set_control_bits(std::uint64_t bits)
{
    write_control_register(read_control_register() | bits);
    return (read_control_register() & bits) == bits;
}

#if defined(__x86_64__) || defined(_M_X64)
bool flush_subnormal_inputs()
{
    return set_control_bits(zero_subnormal_inputs_bit);
}
#elif defined(__aarch64__) || defined(_M_ARM64)
bool flush_subnormal_inputs()
{
    // FPCR.FIZ reads back only with FEAT_AFP; without it FZ, which flushes results too, is the one way to flush inputs.
    return set_control_bits(zero_subnormal_inputs_bit) || set_control_bits(flush_results_bit);
}
#endif
}
