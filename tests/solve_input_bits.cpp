#include "solve_input_bits.h"

#include "same_bits.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/solve_input.h>
#include <string>
#include <vector>

namespace skeleton_solver_tests
{
namespace detail
{
[[nodiscard]] testing::AssertionResult have_same_loop(std::size_t place, skeleton_solver_demo::input_loop const& actual,
                                                      skeleton_solver_demo::input_loop const& expected);
[[nodiscard]] testing::AssertionResult have_same_numbers(std::string const& name, std::vector<double> const& actual,
                                                         std::vector<double> const& expected);
[[nodiscard]] testing::AssertionResult have_same_floor(std::string const& name, std::optional<double> actual,
                                                       std::optional<double> expected);
}

testing::AssertionResult have_same_input(skeleton_solver_demo::solve_input const& actual,
                                         skeleton_solver_demo::solve_input const& expected)
{
    if (actual.loops.size() != expected.loops.size())
    {
        return testing::AssertionFailure() << "loop count " << actual.loops.size() << " and " << expected.loops.size();
    }
    for (std::size_t place = 0; place < actual.loops.size(); ++place)
    {
        testing::AssertionResult const same_loop =
            detail::have_same_loop(place, actual.loops[place], expected.loops[place]);
        if (!same_loop)
        {
            return same_loop;
        }
    }
    testing::AssertionResult const same_perceptual = detail::have_same_floor(
        "perceptual_floor", actual.perceptual_floor ? std::optional{actual.perceptual_floor->value} : std::nullopt,
        expected.perceptual_floor ? std::optional{expected.perceptual_floor->value} : std::nullopt);
    if (!same_perceptual)
    {
        return same_perceptual;
    }
    testing::AssertionResult const same_noise = detail::have_same_floor(
        "noise_floor", actual.noise_floor ? std::optional{actual.noise_floor->value} : std::nullopt,
        expected.noise_floor ? std::optional{expected.noise_floor->value} : std::nullopt);
    if (!same_noise)
    {
        return same_noise;
    }
    if (actual.winding != expected.winding)
    {
        return testing::AssertionFailure() << "winding differs";
    }
    return testing::AssertionSuccess();
}

namespace detail
{
testing::AssertionResult have_same_loop(std::size_t place, skeleton_solver_demo::input_loop const& actual,
                                        skeleton_solver_demo::input_loop const& expected)
{
    std::string const loop = "loop " + std::to_string(place);
    if (actual.vertices.size() != expected.vertices.size())
    {
        return testing::AssertionFailure()
               << loop << " vertex count " << actual.vertices.size() << " and " << expected.vertices.size();
    }
    for (std::size_t at = 0; at < actual.vertices.size(); ++at)
    {
        std::string const vertex = loop + " vertex " + std::to_string(at);
        testing::AssertionResult const same_x =
            have_same_number(vertex + " x", "expected x", actual.vertices[at].x, expected.vertices[at].x);
        if (!same_x)
        {
            return same_x;
        }
        testing::AssertionResult const same_y =
            have_same_number(vertex + " y", "expected y", actual.vertices[at].y, expected.vertices[at].y);
        if (!same_y)
        {
            return same_y;
        }
    }
    return have_same_numbers(loop + " weights", actual.weights, expected.weights);
}

testing::AssertionResult have_same_numbers(std::string const& name, std::vector<double> const& actual,
                                           std::vector<double> const& expected)
{
    if (actual.size() != expected.size())
    {
        return testing::AssertionFailure() << name << " count " << actual.size() << " and " << expected.size();
    }
    for (std::size_t at = 0; at < actual.size(); ++at)
    {
        testing::AssertionResult const same =
            have_same_number(name + " " + std::to_string(at), "expected", actual[at], expected[at]);
        if (!same)
        {
            return same;
        }
    }
    return testing::AssertionSuccess();
}

testing::AssertionResult have_same_floor(std::string const& name, std::optional<double> actual,
                                         std::optional<double> expected)
{
    if (actual.has_value() != expected.has_value())
    {
        return testing::AssertionFailure() << name << " is set in one and not in the other";
    }
    if (!actual)
    {
        return testing::AssertionSuccess();
    }
    return have_same_number(name, "expected " + name, *actual, *expected);
}
}
}
