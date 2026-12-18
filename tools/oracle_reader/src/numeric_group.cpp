#include "located.h"
#include "record_reader.h"
#include "record_runs.h"
#include "record_values.h"

#include <algorithm>
#include <skeleton_solver_oracle/numeric_group.h>
#include <skeleton_solver_oracle/numeric_index.h>
#include <skeleton_solver_oracle/read_fault.h>
#include <skeleton_solver_oracle/read_result.h>
#include <skeleton_solver_oracle/text_record.h>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace skeleton_solver_oracle
{
namespace detail
{
// What follows `vector <i>`: the inputs, one `=` and at least one result.
[[nodiscard]] numeric_vector read_vector_values(record_reader& reader);
}

read_result<numeric_group> read_numeric_group(std::string_view text)
{
    detail::record_reader reader{read_records(text, file_format{"skeleton_numeric 1"})};
    reader.take("primitive");
    std::string primitive = detail::read_path_word(reader);
    reader.take("group");
    std::string group = detail::read_path_word(reader);
    reader.take("vectors");
    int const count = detail::read_count(reader);
    detail::source_line const counted_at = reader.get_line();
    std::vector<numeric_vector> vectors;
    while (reader.next_is("vector"))
    {
        reader.take("vector");
        detail::expect_place(reader, static_cast<int>(vectors.size()));
        vectors.push_back(detail::read_vector_values(reader));
    }
    if (std::cmp_not_equal(vectors.size(), count))
    {
        reader.fail(read_fault::inconsistent_count, counted_at);
    }
    return detail::finish_read(reader, numeric_group{.primitive = primitive_name{std::move(primitive)},
                                                     .group = group_name{std::move(group)},
                                                     .vectors = std::move(vectors)});
}

namespace detail
{
numeric_vector read_vector_values(record_reader& reader)
{
    std::vector<std::string_view> const tokens = split_tokens(reader.read_rest());
    auto const equals = std::ranges::find(tokens, std::string_view{"="});
    if (equals == tokens.end() || equals + 1 == tokens.end())
    {
        reader.fail(read_fault::wrong_value_count);
        return {};
    }
    bool const has_empty_token = std::ranges::find(tokens, std::string_view{}) != tokens.end();
    bool const has_second_equals = std::ranges::find(equals + 1, tokens.end(), std::string_view{"="}) != tokens.end();
    if (has_empty_token || has_second_equals)
    {
        reader.fail(read_fault::invalid_value);
        return {};
    }
    return numeric_vector{.inputs = input_tokens{std::vector<std::string>(tokens.begin(), equals)},
                          .results = result_tokens{std::vector<std::string>(equals + 1, tokens.end())}};
}
}
}
