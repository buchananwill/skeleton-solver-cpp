#include "input_records.h"

#include "field_readers.h"
#include "input_failure.h"
#include "record_cursor.h"
#include "record_words.h"

#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/vector2.h>
#include <skeleton_solver/winding_policy.h>

#include <optional>
#include <skeleton_solver_demo/solve_input.h>
#include <string_view>
#include <vector>

namespace skeleton_solver_demo::detail
{
[[nodiscard]] std::vector<input_loop> read_loops(record_cursor& cursor);
[[nodiscard]] input_loop read_loop(record_cursor& cursor, int place);
[[nodiscard]] std::vector<skeleton_solver::vector2> read_vertices(record_cursor& cursor, int place);
[[nodiscard]] std::vector<double> read_weights(record_cursor& cursor, int place);
[[nodiscard]] std::vector<double> read_weight_list(record_cursor& cursor);
[[nodiscard]] skeleton_solver::winding_policy read_winding(record_cursor& cursor);
[[nodiscard]] skeleton_solver::winding_policy read_winding_name(record_cursor& cursor);
template <typename Floor>
[[nodiscard]] std::optional<Floor> read_floor(record_cursor& cursor, std::string_view name);

// A copy of the oracle reader's case_input_records.cpp, as this library links core alone.
solve_input read_solve_input(record_cursor& cursor)
{
    return solve_input{.loops = read_loops(cursor),
                       .perceptual_floor =
                           read_floor<skeleton_solver::perceptual_floor_length>(cursor, perceptual_floor_word),
                       .noise_floor = read_floor<skeleton_solver::noise_floor_length>(cursor, noise_floor_word),
                       .winding = read_winding(cursor)};
}

// No count sizes storage before the records it counts have been read: each loop ends at the first fault.
std::vector<input_loop> read_loops(record_cursor& cursor)
{
    cursor.take(loops_word);
    int const count = read_count(cursor);
    if (count == 0)
    {
        cursor.fail(input_fault::inconsistent_count);
    }
    std::vector<input_loop> loops;
    for (int place = 0; place < count && !cursor.has_failed(); ++place)
    {
        loops.push_back(read_loop(cursor, place));
    }
    return loops;
}

input_loop read_loop(record_cursor& cursor, int place)
{
    return input_loop{.vertices = read_vertices(cursor, place), .weights = read_weights(cursor, place)};
}

std::vector<skeleton_solver::vector2> read_vertices(record_cursor& cursor, int place)
{
    cursor.take(loop_word, input_fault::inconsistent_count);
    expect_place(cursor, place);
    int const count = read_count(cursor);
    std::vector<skeleton_solver::vector2> vertices;
    for (int at = 0; at < count && !cursor.has_failed(); ++at)
    {
        cursor.take(vertex_word, input_fault::inconsistent_count);
        expect_place(cursor, place);
        expect_place(cursor, at);
        vertices.push_back(read_point(cursor));
    }
    return vertices;
}

// `-` and a count of none both give the empty array, which is all ones.
std::vector<double> read_weights(record_cursor& cursor, int place)
{
    cursor.take(weights_word);
    expect_place(cursor, place);
    return read_optional(cursor, read_weight_list).value_or(std::vector<double>{});
}

std::vector<double> read_weight_list(record_cursor& cursor)
{
    int const count = read_count(cursor);
    std::vector<double> weights;
    for (int at = 0; at < count && !cursor.has_failed(); ++at)
    {
        weights.push_back(read_number(cursor));
    }
    return weights;
}

template <typename Floor>
std::optional<Floor> read_floor(record_cursor& cursor, std::string_view name)
{
    cursor.take(option_word);
    expect_word(cursor, name);
    return read_optional(cursor, [](record_cursor& from) { return Floor{read_number(from)}; });
}

skeleton_solver::winding_policy read_winding(record_cursor& cursor)
{
    cursor.take(option_word);
    expect_word(cursor, winding_word);
    return read_optional(cursor, read_winding_name).value_or(skeleton_solver::winding_policy::normalise);
}

skeleton_solver::winding_policy read_winding_name(record_cursor& cursor)
{
    std::optional<skeleton_solver::winding_policy> const found = find_winding(cursor.read_word());
    if (!found)
    {
        cursor.fail(input_fault::invalid_value);
    }
    return found.value_or(skeleton_solver::winding_policy::normalise);
}
}
