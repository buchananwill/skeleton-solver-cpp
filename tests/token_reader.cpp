#include "token_reader.h"

#include "geometry_roles.h"
#include "ray.h"
#include "segment.h"

#include <skeleton_solver/vector2.h>

#include <cstddef>
#include <optional>
#include <skeleton_solver_oracle/parse_token.h>
#include <string_view>

namespace skeleton_solver_tests::detail
{
std::string_view read_token(token_reader& inputs)
{
    if (inputs.next.value >= inputs.tokens.size())
    {
        inputs.is_malformed = true;
        return {};
    }
    return inputs.tokens[inputs.next.value++];
}

double read_number(token_reader& inputs)
{
    std::optional<double> const number = skeleton_solver_oracle::parse_number(read_token(inputs));
    inputs.is_malformed = inputs.is_malformed || !number;
    return number.value_or(0);
}

int read_integer(token_reader& inputs)
{
    std::optional<int> const integer = skeleton_solver_oracle::parse_integer(read_token(inputs));
    inputs.is_malformed = inputs.is_malformed || !integer;
    return integer.value_or(0);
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

numeric::segment read_segment(token_reader& inputs)
{
    return numeric::segment{.start = numeric::segment_start{read_point(inputs)},
                            .end = numeric::segment_end{read_point(inputs)}};
}

numeric::ray read_ray(token_reader& inputs)
{
    return numeric::ray{.source = numeric::ray_source{read_point(inputs)},
                        .basis = numeric::ray_basis{read_point(inputs)}};
}
}
