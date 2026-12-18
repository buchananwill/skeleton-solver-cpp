#pragma once

#include <skeleton_solver/strong_value.h>
#include <skeleton_solver/vector2.h>

#include <array>
#include <cstddef>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

namespace skeleton_solver::detail
{
struct ray;
struct segment;
}

namespace skeleton_solver_tests::detail
{
namespace numeric = skeleton_solver::detail;

using token_cursor = skeleton_solver::strong_value<struct token_cursor_tag, std::size_t>;

// Walks a vector's input tokens in order; a token of the wrong kind, or one too few, marks the reader.
struct token_reader
{
    std::span<std::string const> tokens;
    token_cursor next{};
    bool is_malformed{};
};

[[nodiscard]] std::string_view read_token(token_reader& inputs);
[[nodiscard]] double read_number(token_reader& inputs);
[[nodiscard]] int read_integer(token_reader& inputs);
[[nodiscard]] std::size_t read_size(token_reader& inputs);
[[nodiscard]] skeleton_solver::vector2 read_point(token_reader& inputs);
[[nodiscard]] numeric::segment read_segment(token_reader& inputs);
[[nodiscard]] numeric::ray read_ray(token_reader& inputs);

// That many of what `read` gives.
template <std::size_t Count, typename Read>
[[nodiscard]] auto read_fixed(token_reader& inputs, Read read)
    -> std::array<std::invoke_result_t<Read&, token_reader&>, Count>
{
    std::array<std::invoke_result_t<Read&, token_reader&>, Count> values{};
    for (auto& value : values)
    {
        value = read(inputs);
    }
    return values;
}

// A count, and that many of what `read` gives.
template <typename Read>
[[nodiscard]] auto read_counted(token_reader& inputs, Read read)
    -> std::vector<std::invoke_result_t<Read&, token_reader&>>
{
    std::size_t const count = read_size(inputs);
    std::vector<std::invoke_result_t<Read&, token_reader&>> values;
    for (std::size_t at = 0; at < count && !inputs.is_malformed; ++at)
    {
        values.push_back(read(inputs));
    }
    return values;
}
}
