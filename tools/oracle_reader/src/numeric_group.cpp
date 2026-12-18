#include "record_reader.h"
#include "record_runs.h"

#include <algorithm>
#include <skeleton_solver_oracle/numeric_group.h>
#include <skeleton_solver_oracle/read_fault.h>
#include <skeleton_solver_oracle/read_result.h>
#include <skeleton_solver_oracle/text_record.h>
#include <span>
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
    std::vector<numeric_vector> vectors = detail::read_counted_run(
        reader, detail::counted_kind{"vectors"}, detail::run_kind{"vector"}, detail::read_vector_values);
    return detail::finish_read(reader, numeric_group{.primitive = primitive_name{std::move(primitive)},
                                                     .group = group_name{std::move(group)},
                                                     .vectors = std::move(vectors)});
}

namespace detail
{
numeric_vector read_vector_values(record_reader& reader)
{
    std::span<std::string_view const> const words = reader.read_remaining_words();
    bool const has_empty_word = std::ranges::find(words, std::string_view{}) != words.end();
    if (has_empty_word)
    {
        reader.fail(read_fault::invalid_value);
        return {};
    }
    std::span<std::string_view const>::iterator const equals = std::ranges::find(words, std::string_view{"="});
    bool const lacks_results = equals == words.end() || equals + 1 == words.end();
    if (lacks_results)
    {
        reader.fail(read_fault::wrong_value_count);
        return {};
    }
    bool const has_second_equals = std::ranges::find(equals + 1, words.end(), std::string_view{"="}) != words.end();
    if (has_second_equals)
    {
        reader.fail(read_fault::invalid_value);
        return {};
    }
    return numeric_vector{.inputs = input_tokens{std::vector<std::string>(words.begin(), equals)},
                          .results = result_tokens{std::vector<std::string>(equals + 1, words.end())}};
}
}
}
