#pragma once

#include "ray.h"
#include "segment.h"
#include "tolerances.h"

#include <skeleton_solver/vector2.h>

#include <array>
#include <cstddef>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace skeleton_solver_tests::detail
{
// Walks a vector's input tokens in order; a token of the wrong kind, or one too few, marks the reader.
struct token_reader
{
    std::span<std::string const> tokens;
    std::size_t next{};
    bool is_malformed{};
};

[[nodiscard]] std::string_view read_token(token_reader& inputs);
[[nodiscard]] double read_number(token_reader& inputs);
[[nodiscard]] int read_integer(token_reader& inputs);
[[nodiscard]] std::size_t read_size(token_reader& inputs);
[[nodiscard]] skeleton_solver::vector2 read_point(token_reader& inputs);
[[nodiscard]] skeleton_solver::detail::segment read_segment(token_reader& inputs);
[[nodiscard]] skeleton_solver::detail::ray read_ray(token_reader& inputs);
[[nodiscard]] skeleton_solver::detail::matrix3_row read_row(token_reader& inputs);
[[nodiscard]] std::vector<skeleton_solver::vector2> read_ring(token_reader& inputs);
[[nodiscard]] std::vector<double> read_list(token_reader& inputs);

template <std::size_t Count>
[[nodiscard]] std::array<double, Count> read_numbers(token_reader& inputs)
{
    std::array<double, Count> numbers{};
    for (auto& number : numbers)
    {
        number = read_number(inputs);
    }
    return numbers;
}

template <std::size_t Count>
[[nodiscard]] std::array<skeleton_solver::vector2, Count> read_points(token_reader& inputs)
{
    std::array<skeleton_solver::vector2, Count> points{};
    for (auto& point : points)
    {
        point = read_point(inputs);
    }
    return points;
}
}
