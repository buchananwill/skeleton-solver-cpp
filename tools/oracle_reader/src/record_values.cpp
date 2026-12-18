#include "record_values.h"

#include "record_reader.h"

#include <skeleton_solver/vector2.h>

#include <cstdint>
#include <optional>
#include <skeleton_solver_oracle/parse_token.h>
#include <skeleton_solver_oracle/read_fault.h>
#include <string_view>
#include <vector>

namespace skeleton_solver_oracle::detail
{
template <typename Value>
Value require_parsed(record_reader& reader, std::optional<Value> parsed);

int read_count(record_reader& reader)
{
    return require_parsed(reader, parse_count(reader.word()));
}

double read_number(record_reader& reader)
{
    return require_parsed(reader, parse_number(reader.word()));
}

std::uint64_t read_bits(record_reader& reader)
{
    return require_parsed(reader, parse_bits(reader.word()));
}

bool is_flag_set(record_reader& reader)
{
    std::string_view const word = reader.word();
    if (word != "0" && word != "1")
    {
        reader.fail(read_fault::invalid_value);
    }
    return word == "1";
}

skeleton_solver::vector2 read_point(record_reader& reader)
{
    double const x = read_number(reader);
    double const y = read_number(reader);
    return skeleton_solver::vector2{.x = x, .y = y};
}

std::vector<int> read_id_list(record_reader& reader)
{
    int const count = read_count(reader);
    std::vector<int> ids;
    for (int at = 0; at < count && !reader.has_failed(); ++at)
    {
        ids.push_back(read_count(reader));
    }
    return ids;
}

std::vector<double> read_number_list(record_reader& reader)
{
    int const count = read_count(reader);
    std::vector<double> numbers;
    for (int at = 0; at < count && !reader.has_failed(); ++at)
    {
        numbers.push_back(read_number(reader));
    }
    return numbers;
}

bool is_absent(record_reader& reader)
{
    if (!reader.next_word_is("-"))
    {
        return false;
    }
    return reader.word() == "-";
}

void expect_word(record_reader& reader, std::string_view word)
{
    if (reader.word() != word)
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
