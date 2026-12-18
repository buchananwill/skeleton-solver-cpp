#include "numeric_tokens.h"

#include "geometry_roles.h"
#include "ray.h"
#include "segment.h"
#include "tolerances.h"

#include <skeleton_solver/vector2.h>

#include <charconv>
#include <cstddef>
#include <optional>
#include <skeleton_solver_oracle/parse_token.h>
#include <string_view>
#include <system_error>
#include <vector>

namespace skeleton_solver_tests::detail
{
std::string_view read_token(token_reader& inputs)
{
    if (inputs.next >= inputs.tokens.size())
    {
        inputs.is_malformed = true;
        return {};
    }
    return inputs.tokens[inputs.next++];
}

double read_number(token_reader& inputs)
{
    std::optional<double> const number = skeleton_solver_oracle::parse_number(read_token(inputs));
    inputs.is_malformed = inputs.is_malformed || !number;
    return number.value_or(0);
}

int read_integer(token_reader& inputs)
{
    std::string_view const token = read_token(inputs);
    int integer = 0;
    std::from_chars_result const result = std::from_chars(token.data(), token.data() + token.size(), integer);
    bool const is_whole = result.ec == std::errc{} && result.ptr == token.data() + token.size();
    inputs.is_malformed = inputs.is_malformed || !is_whole;
    return integer;
}

std::size_t read_size(token_reader& inputs)
{
    std::optional<int> const size = skeleton_solver_oracle::parse_count(read_token(inputs));
    inputs.is_malformed = inputs.is_malformed || !size;
    return static_cast<std::size_t>(size.value_or(0));
}

skeleton_solver::vector2 read_point(token_reader& inputs)
{
    return skeleton_solver::vector2{.x = read_number(inputs), .y = read_number(inputs)};
}

skeleton_solver::detail::segment read_segment(token_reader& inputs)
{
    return skeleton_solver::detail::segment{.start = skeleton_solver::detail::segment_start{read_point(inputs)},
                                            .end = skeleton_solver::detail::segment_end{read_point(inputs)}};
}

skeleton_solver::detail::ray read_ray(token_reader& inputs)
{
    return skeleton_solver::detail::ray{.source = skeleton_solver::detail::ray_source{read_point(inputs)},
                                        .basis = skeleton_solver::detail::ray_basis{read_point(inputs)}};
}

skeleton_solver::detail::matrix3_row read_row(token_reader& inputs)
{
    return read_numbers<3>(inputs);
}

std::vector<skeleton_solver::vector2> read_ring(token_reader& inputs)
{
    std::size_t const count = read_size(inputs);
    std::vector<skeleton_solver::vector2> ring;
    for (std::size_t at = 0; at < count && !inputs.is_malformed; ++at)
    {
        ring.push_back(read_point(inputs));
    }
    return ring;
}

std::vector<double> read_list(token_reader& inputs)
{
    std::size_t const count = read_size(inputs);
    std::vector<double> numbers;
    for (std::size_t at = 0; at < count && !inputs.is_malformed; ++at)
    {
        numbers.push_back(read_number(inputs));
    }
    return numbers;
}
}
