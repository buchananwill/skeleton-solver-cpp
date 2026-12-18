#include "test_registry.h"

#include <gtest/gtest.h>

#include <array>
#include <bit>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <source_location>
#include <string>
#include <string_view>
#include <utility>

namespace skeleton_solver_tests
{
namespace detail
{
struct registered_test : testing::Test
{
    test_body body;

    explicit registered_test(test_body initial) : body(std::move(initial)) {}
    void TestBody() override
    {
        body();
    }
};

std::string decimal_text(double value);
std::string bits_text(std::uint64_t bits);
}

void add_test(std::string_view name, test_body body, std::source_location location)
{
    auto const suite_end = name.find('.', name.find('.') + 1);
    std::string const suite{name.substr(0, suite_end)};
    std::string const feature{name.substr(suite_end + 1)};
    testing::RegisterTest(suite.c_str(), feature.c_str(), nullptr, nullptr, location.file_name(),
                          static_cast<int>(location.line()), [kept = std::move(body)]() -> testing::Test* {
                              return std::make_unique<detail::registered_test>(kept).release();
                          });
}

testing::AssertionResult have_same_bits(std::string_view left_text, std::string_view right_text, double left,
                                        double right)
{
    auto const left_bits = std::bit_cast<std::uint64_t>(left);
    auto const right_bits = std::bit_cast<std::uint64_t>(right);
    if (left_bits == right_bits)
    {
        return testing::AssertionSuccess();
    }
    std::string const left_shown = detail::decimal_text(left) + " (" + detail::bits_text(left_bits) + ")";
    std::string const right_shown = detail::decimal_text(right) + " (" + detail::bits_text(right_bits) + ")";
    return testing::AssertionFailure() << left_text << " is " << left_shown << " and " << right_text << " is "
                                       << right_shown;
}

namespace detail
{
std::string decimal_text(double value)
{
    std::array<char, 64> buffer{};
    auto const converted =
        std::to_chars(buffer.data(), buffer.data() + buffer.size(), value, std::chars_format::general, 17);
    return std::string{buffer.data(), static_cast<std::size_t>(converted.ptr - buffer.data())};
}

std::string bits_text(std::uint64_t bits)
{
    constexpr std::size_t digit_count = 16;
    std::array<char, digit_count> buffer{};
    auto const converted = std::to_chars(buffer.data(), buffer.data() + buffer.size(), bits, 16);
    auto const written = static_cast<std::size_t>(converted.ptr - buffer.data());
    return "0x" + std::string(digit_count - written, '0') + std::string{buffer.data(), written};
}
}
}
