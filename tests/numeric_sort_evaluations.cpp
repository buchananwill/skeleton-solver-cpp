#include "numeric_answers.h"
#include "numeric_evaluations.h"
#include "numeric_sorted_ids.h"
#include "token_reader.h"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace skeleton_solver_tests::detail
{
[[nodiscard]] answers answer_ids(std::span<std::size_t const> ids);
[[nodiscard]] answers sort_by_matrix(token_reader& inputs);
[[nodiscard]] answers sort_by_keys(token_reader& inputs);

evaluation_table make_sort_evaluations()
{
    return evaluation_table{{"sort_stably/short_answers", sort_by_matrix}, {"sort_stably/keys", sort_by_keys}};
}

answers answer_ids(std::span<std::size_t const> ids)
{
    if (ids.empty())
    {
        return answers{std::string{"-"}};
    }
    answers spelled;
    std::ranges::transform(ids, std::back_inserter(spelled), [](std::size_t id) { return answer{std::to_string(id)}; });
    return spelled;
}

answers sort_by_matrix(token_reader& inputs)
{
    std::size_t const count = read_size(inputs);
    std::string_view const matrix = read_token(inputs);
    bool const is_square = count == 0 ? matrix == "-" : matrix.size() == count * count;
    if (!is_square)
    {
        inputs.is_malformed = true;
        return {};
    }
    return answer_ids(sort_ids(count, [matrix, count](std::size_t first, std::size_t second) {
        return matrix[first * count + second] == '1';
    }));
}

answers sort_by_keys(token_reader& inputs)
{
    std::vector<double> const keys = read_counted(inputs, read_number);
    return answer_ids(sort_ids(
        keys.size(), [&keys](std::size_t first, std::size_t second) { return keys[first] - keys[second] < 0; }));
}
}
