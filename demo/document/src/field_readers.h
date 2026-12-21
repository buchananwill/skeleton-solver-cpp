#pragma once

#include "input_failure.h"
#include "record_cursor.h"

#include <optional>
#include <string_view>
#include <type_traits>

namespace skeleton_solver
{
struct vector2;
}

namespace skeleton_solver_demo::detail
{
// Copies of the readers in the oracle reader's record_values.cpp and record_values.h, as this library links core alone,
// each reading the next values of the record last taken and failing the cursor where they are not of its kind.
[[nodiscard]] int read_count(record_cursor& cursor); // also a place
[[nodiscard]] double read_number(record_cursor& cursor);
[[nodiscard]] skeleton_solver::vector2 read_point(record_cursor& cursor);
[[nodiscard]] bool did_consume_dash(record_cursor& cursor);
void expect_word(record_cursor& cursor, std::string_view word);
void expect_place(record_cursor& cursor, int place); // the index a record names itself by

// The value, or an empty one and a failed cursor where the text gave none.
template <typename Value>
[[nodiscard]] Value require_parsed(record_cursor& cursor, std::optional<Value> parsed)
{
    if (!parsed)
    {
        cursor.fail(input_fault::invalid_value);
    }
    return parsed.value_or(Value{});
}

// `-`, or what `read` gives.
template <typename Read>
[[nodiscard]] auto read_optional(record_cursor& cursor, Read read)
    -> std::optional<std::invoke_result_t<Read&, record_cursor&>>
{
    if (did_consume_dash(cursor))
    {
        return std::nullopt;
    }
    return read(cursor);
}
}
