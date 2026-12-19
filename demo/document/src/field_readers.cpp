#include "field_readers.h"

#include "count_field.h"
#include "input_failure.h"
#include "record_cursor.h"
#include "record_words.h"

#include <skeleton_solver/vector2.h>

#include <optional>
#include <skeleton_solver_demo/number_field.h>
#include <string_view>

namespace skeleton_solver_demo::detail
{
int read_count(record_cursor& cursor)
{
    std::optional<int> const parsed = parse_count(cursor.read_word());
    if (!parsed)
    {
        cursor.fail(input_fault::invalid_value);
    }
    return parsed.value_or(0);
}

double read_number(record_cursor& cursor)
{
    std::optional<double> const parsed = parse_number(cursor.read_word());
    if (!parsed)
    {
        cursor.fail(input_fault::invalid_value);
    }
    return parsed.value_or(0.0);
}

skeleton_solver::vector2 read_point(record_cursor& cursor)
{
    return skeleton_solver::vector2{.x = read_number(cursor), .y = read_number(cursor)};
}

bool did_consume_dash(record_cursor& cursor)
{
    if (!cursor.next_word_is(absent_word))
    {
        return false;
    }
    static_cast<void>(cursor.read_word());
    return true;
}

void expect_word(record_cursor& cursor, std::string_view word)
{
    if (cursor.read_word() != word)
    {
        cursor.fail(input_fault::unexpected_record);
    }
}

void expect_place(record_cursor& cursor, int place)
{
    if (read_count(cursor) != place)
    {
        cursor.fail(input_fault::unexpected_record);
    }
}
}
