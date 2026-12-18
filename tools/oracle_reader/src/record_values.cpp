#include "record_values.h"

#include "record_reader.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/vector2.h>

#include <cstdint>
#include <initializer_list>
#include <optional>
#include <skeleton_solver_oracle/parse_token.h>
#include <skeleton_solver_oracle/read_fault.h>
#include <string>
#include <string_view>

namespace skeleton_solver_oracle::detail
{
template <typename Value>
[[nodiscard]] Value require_parsed(record_reader& reader, std::optional<Value> parsed);
void skip_words(record_reader& reader, std::initializer_list<std::string_view> named);

int read_count(record_reader& reader)
{
    return require_parsed(reader, parse_count(reader.read_word()));
}

double read_number(record_reader& reader)
{
    return require_parsed(reader, parse_number(reader.read_word()));
}

std::uint64_t read_bits(record_reader& reader)
{
    return require_parsed(reader, parse_bits(reader.read_word()));
}

bool read_flag(record_reader& reader)
{
    std::string_view const word = reader.read_word();
    bool const is_flag = word == "0" || word == "1";
    if (!is_flag)
    {
        reader.fail(read_fault::invalid_value);
    }
    return word == "1";
}

skeleton_solver::vector2 read_point(record_reader& reader)
{
    return skeleton_solver::vector2{.x = read_number(reader), .y = read_number(reader)};
}

skeleton_solver::node_id read_node_id(record_reader& reader)
{
    return skeleton_solver::node_id{read_count(reader)};
}

skeleton_solver::edge_id read_edge_id(record_reader& reader)
{
    return skeleton_solver::edge_id{read_count(reader)};
}

std::optional<skeleton_solver::node_id> read_optional_node(record_reader& reader)
{
    return read_optional(reader, read_node_id);
}

std::optional<skeleton_solver::offset_time> read_offset(record_reader& reader)
{
    return read_optional(reader, [](record_reader& from) { return skeleton_solver::offset_time{read_number(from)}; });
}

bool did_consume_dash(record_reader& reader)
{
    if (!reader.next_word_is("-"))
    {
        return false;
    }
    static_cast<void>(reader.read_word());
    return true;
}

void expect_word(record_reader& reader, std::string_view word)
{
    if (reader.read_word() != word)
    {
        reader.fail(read_fault::unexpected_record);
    }
}

void expect_place(record_reader& reader, int place)
{
    if (read_count(reader) != place)
    {
        reader.fail(read_fault::unexpected_record);
    }
}

void read_provenance(record_reader& reader)
{
    reader.take("upstream");
    skip_words(reader, {"commit"});
    reader.take("runtime");
    expect_word(reader, "node");
    skip_words(reader, {"node version"});
    expect_word(reader, "v8");
    skip_words(reader, {"v8 version", "platform", "architecture"});
    reader.take("compiler");
    expect_word(reader, "typescript");
    skip_words(reader, {"typescript version", "options digest"});
}

std::string read_path_word(record_reader& reader)
{
    std::string_view const word = reader.read_word();
    if (word.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_") != std::string_view::npos)
    {
        reader.fail(read_fault::invalid_value);
    }
    return std::string{word};
}

void skip_words(record_reader& reader, std::initializer_list<std::string_view> named)
{
    for ([[maybe_unused]] auto const& name : named)
    {
        static_cast<void>(reader.read_word());
    }
}

template <typename Value>
Value require_parsed(record_reader& reader, std::optional<Value> parsed)
{
    if (!parsed)
    {
        reader.fail(read_fault::invalid_value);
    }
    return parsed.value_or(Value{});
}
}
