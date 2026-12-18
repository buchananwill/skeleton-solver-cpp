#pragma once

#include "record_reader.h"

#include <skeleton_solver/vector2.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <skeleton_solver_oracle/read_fault.h>
#include <string_view>
#include <utility>
#include <vector>

namespace skeleton_solver_oracle::detail
{
// Each reads the next values of the record last taken, and fails the reader where they are not of its kind.
[[nodiscard]] int read_count(record_reader& reader); // also an id
[[nodiscard]] double read_number(record_reader& reader);
[[nodiscard]] std::uint64_t read_bits(record_reader& reader);
[[nodiscard]] bool is_flag_set(record_reader& reader);
[[nodiscard]] skeleton_solver::vector2 read_point(record_reader& reader);
[[nodiscard]] std::vector<int> read_id_list(record_reader& reader);
[[nodiscard]] std::vector<double> read_number_list(record_reader& reader);
[[nodiscard]] bool is_absent(record_reader& reader); // consumes the `-` it finds
void expect_word(record_reader& reader, std::string_view word);
void expect_place(record_reader& reader, int place); // the index a record names itself by

template <typename Value, std::size_t Count>
[[nodiscard]] Value read_named(record_reader& reader,
                               std::array<std::pair<std::string_view, Value>, Count> const& names)
{
    std::string_view const word = reader.word();
    for (auto const& [name, value] : names)
    {
        if (name == word)
        {
            return value;
        }
    }
    reader.fail(read_fault::invalid_value);
    return names.front().second;
}
}
