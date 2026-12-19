#pragma once

#include "record_cursor.h"

#include <skeleton_solver/vector2.h>

#include <optional>
#include <string_view>
#include <type_traits>

namespace skeleton_solver_demo::detail
{
// Each reads the next values of the record last taken, and fails the cursor where they are not of its kind.
[[nodiscard]] int read_count(record_cursor& cursor); // also a place
[[nodiscard]] double read_number(record_cursor& cursor);
[[nodiscard]] skeleton_solver::vector2 read_point(record_cursor& cursor);
[[nodiscard]] bool did_consume_dash(record_cursor& cursor);
void expect_word(record_cursor& cursor, std::string_view word);
void expect_place(record_cursor& cursor, int place); // the index a record names itself by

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
