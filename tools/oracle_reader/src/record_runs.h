#pragma once

#include "located.h"
#include "record_reader.h"
#include "record_values.h"

#include <skeleton_solver/strong_value.h>

#include <skeleton_solver_oracle/read_fault.h>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace skeleton_solver_oracle::detail
{
using counted_kind = skeleton_solver::strong_value<struct counted_kind_tag, std::string_view>;
using run_kind = skeleton_solver::strong_value<struct run_kind_tag, std::string_view>;

// A word a consumer can join a path from: lower-case letters, digits and underscores.
[[nodiscard]] std::string read_path_word(record_reader& reader);

// `count` records of one kind, each naming its place, and what `read` gives of each.
template <typename Read>
[[nodiscard]] auto read_numbered(record_reader& reader, std::string_view kind, int count, Read read)
    -> std::vector<std::invoke_result_t<Read&, record_reader&>>
{
    std::vector<std::invoke_result_t<Read&, record_reader&>> values;
    for (int place = 0; place < count && !reader.has_failed(); ++place)
    {
        reader.take(kind, read_fault::inconsistent_count);
        expect_place(reader, place);
        values.push_back(read(reader));
    }
    return values;
}

// A record that counts, and the numbered records it counts.
template <typename Read>
[[nodiscard]] auto read_counted_run(record_reader& reader, counted_kind counted, run_kind each, Read read)
    -> std::vector<std::invoke_result_t<Read&, record_reader&>>
{
    reader.take(counted.value);
    int const count = read_count(reader);
    return read_numbered(reader, each.value, count, std::move(read));
}

// Every record of one kind that comes next, and what `read` gives of each.
template <typename Read>
[[nodiscard]] auto take_while(record_reader& reader, std::string_view kind, Read read)
    -> std::vector<std::invoke_result_t<Read&, record_reader&>>
{
    std::vector<std::invoke_result_t<Read&, record_reader&>> values;
    while (reader.next_is(kind))
    {
        reader.take(kind);
        values.push_back(read(reader));
    }
    return values;
}

// A record that counts, and the records of one kind it counts, which do not name their places.
template <typename Read>
[[nodiscard]] auto read_counted_records(record_reader& reader, counted_kind counted, run_kind each, Read read)
    -> std::vector<std::invoke_result_t<Read&, record_reader&>>
{
    reader.take(counted.value);
    int const count = read_count(reader);
    source_line const counted_at = reader.get_line();
    std::vector<std::invoke_result_t<Read&, record_reader&>> entries = take_while(reader, each.value, std::move(read));
    if (std::cmp_not_equal(entries.size(), count))
    {
        reader.fail(read_fault::inconsistent_count, counted_at);
    }
    return entries;
}
}
