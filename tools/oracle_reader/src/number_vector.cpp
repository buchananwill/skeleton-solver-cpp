#include "record_reader.h"
#include "record_runs.h"
#include "record_values.h"

#include <cstdint>
#include <skeleton_solver_oracle/number_vector.h>
#include <skeleton_solver_oracle/parse_token.h>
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
[[nodiscard]] number_vector read_number_vector(record_reader& reader);
}

read_result<std::vector<number_vector>> read_numbers(std::string_view text)
{
    detail::record_reader reader{read_records(text, file_format{"skeleton_numbers 1"})};
    std::vector<number_vector> vectors = detail::take_while(reader, "number", detail::read_number_vector);
    return detail::finish_read(reader, std::move(vectors));
}

namespace detail
{
number_vector read_number_vector(record_reader& reader)
{
    std::string token{reader.read_word()};
    if (!parse_number(token))
    {
        reader.fail(read_fault::invalid_value);
    }
    std::uint64_t const bits = read_bits(reader);
    return number_vector{.token = std::move(token), .bits = bits};
}
}
}
