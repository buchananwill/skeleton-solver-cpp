#include "fp_environment_scope.h"

#include <gtest/gtest.h>

#include <cfenv>
#include <cstdint>
#include <memory>

#if defined(__x86_64__) || defined(_M_X64)
#include <xmmintrin.h>
#endif

namespace skeleton_solver_tests
{
namespace detail
{
struct environment_listener : testing::EmptyTestEventListener
{
    int rounding = std::fegetround();
    std::uint64_t control = read_control_register();

    void OnTestEnd(testing::TestInfo const& /*info*/) override
    {
        bool const has_leaked = std::fegetround() != rounding || read_control_register() != control;
        if (has_leaked)
        {
            std::fesetround(rounding);
            write_control_register(control);
            ADD_FAILURE() << "floating-point environment leaked";
        }
    }
};

std::uint64_t read_hardware_register();
void write_hardware_register(std::uint64_t value);

#if defined(__x86_64__) || defined(_M_X64)
inline constexpr std::uint64_t status_flag_bits = 0x3F;
inline constexpr std::uint64_t flush_bits = 0x8040;

std::uint64_t read_hardware_register()
{
    return _mm_getcsr();
}

void write_hardware_register(std::uint64_t value)
{
    _mm_setcsr(static_cast<unsigned int>(value));
}
#elif defined(__aarch64__) || defined(_M_ARM64)
inline constexpr std::uint64_t status_flag_bits = 0;
inline constexpr std::uint64_t flush_bits = std::uint64_t{1} << 24;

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
#else
#error "skeleton_solver tests: the floating-point control register of this architecture is not known"
#endif
}

fp_environment_scope::fp_environment_scope()
{
    std::fegetenv(&saved);
}

fp_environment_scope::~fp_environment_scope()
{
    std::fesetenv(&saved);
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

std::uint64_t flush_to_zero_bits()
{
    return detail::flush_bits;
}

void add_fp_environment_listener()
{
    auto listener = std::make_unique<detail::environment_listener>();
    testing::UnitTest::GetInstance()->listeners().Append(listener.release());
}
}
