#pragma once

#include "record_reader.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <skeleton_solver_oracle/read_fault.h>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver_oracle::detail
{
// Each reads the next values of the record last taken, and fails the reader where they are not of its kind.
[[nodiscard]] int read_count(record_reader& reader); // also an id
[[nodiscard]] double read_number(record_reader& reader);
[[nodiscard]] std::uint64_t read_bits(record_reader& reader);
[[nodiscard]] bool read_flag(record_reader& reader);
[[nodiscard]] skeleton_solver::vector2 read_point(record_reader& reader);
[[nodiscard]] skeleton_solver::node_id read_node_id(record_reader& reader);
[[nodiscard]] skeleton_solver::edge_id read_edge_id(record_reader& reader);
[[nodiscard]] std::optional<skeleton_solver::node_id> read_optional_node(record_reader& reader);
[[nodiscard]] std::optional<skeleton_solver::offset_time> read_offset(record_reader& reader);
[[nodiscard]] bool did_consume_dash(record_reader& reader);
// A word a consumer can join a path from: lower-case letters, digits and underscores.
[[nodiscard]] std::string read_path_word(record_reader& reader);
void expect_word(record_reader& reader, std::string_view word);
void expect_place(record_reader& reader, int place); // the index a record names itself by

// `-`, or what `read` gives.
template <typename Read>
[[nodiscard]] auto read_optional(record_reader& reader, Read read)
    -> std::optional<std::invoke_result_t<Read&, record_reader&>>
{
    if (did_consume_dash(reader))
    {
        return std::nullopt;
    }
    return read(reader);
}

// A count, and that many of what `read` gives.
template <typename Read>
[[nodiscard]] auto read_list(record_reader& reader, Read read)
    -> std::vector<std::invoke_result_t<Read&, record_reader&>>
{
    int const count = read_count(reader);
    std::vector<std::invoke_result_t<Read&, record_reader&>> values;
    for (int at = 0; at < count && !reader.has_failed(); ++at)
    {
        values.push_back(read(reader));
    }
    return values;
}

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

template <typename Value, std::size_t Count>
[[nodiscard]] Value read_named(record_reader& reader,
                               std::array<std::pair<std::string_view, Value>, Count> const& names)
{
    std::string_view const word = reader.read_word();
    typename std::array<std::pair<std::string_view, Value>, Count>::const_iterator const found =
        std::ranges::find(names, word, &std::pair<std::string_view, Value>::first);
    if (found == names.end())
    {
        reader.fail(read_fault::invalid_value);
        return names.front().second;
    }
    return found->second;
}

// The number of whichever kind of id is held.
template <typename... Ids>
[[nodiscard]] int get_value(std::variant<Ids...> const& named)
{
    return std::visit([](auto const& id) { return id.value; }, named);
}
}
