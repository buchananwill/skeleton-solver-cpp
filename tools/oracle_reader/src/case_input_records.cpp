#include "case_input_records.h"

#include "record_reader.h"
#include "record_values.h"

#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/vector2.h>
#include <skeleton_solver/winding_policy.h>

#include <array>
#include <optional>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/read_fault.h>
#include <string_view>
#include <utility>
#include <vector>

namespace skeleton_solver_oracle::detail
{
[[nodiscard]] std::vector<case_loop> read_loops(record_reader& reader);
[[nodiscard]] case_loop read_loop(record_reader& reader, int place);
[[nodiscard]] std::vector<skeleton_solver::vector2> read_vertices(record_reader& reader, int place);
[[nodiscard]] std::optional<std::vector<double>> read_weights(record_reader& reader, int place);
[[nodiscard]] skeleton_solver::winding_policy read_winding(record_reader& reader);
template <typename Floor>
[[nodiscard]] std::optional<Floor> read_floor(record_reader& reader, std::string_view name);

inline constexpr std::array<std::pair<std::string_view, skeleton_solver::winding_policy>, 2> winding_names{{
    {"normalise", skeleton_solver::winding_policy::normalise},
    {"as_given", skeleton_solver::winding_policy::as_given},
}};

case_input read_case_input(record_reader& reader)
{
    return case_input{.loops = read_loops(reader),
                      .perceptual_floor =
                          read_floor<skeleton_solver::perceptual_floor_length>(reader, "perceptual_floor"),
                      .noise_floor = read_floor<skeleton_solver::noise_floor_length>(reader, "noise_floor"),
                      .winding = read_winding(reader)};
}

std::vector<case_loop> read_loops(record_reader& reader)
{
    reader.take("loops");
    int const count = read_count(reader);
    if (count == 0)
    {
        reader.fail(read_fault::inconsistent_count);
    }
    std::vector<case_loop> loops;
    for (int place = 0; place < count && !reader.has_failed(); ++place)
    {
        loops.push_back(read_loop(reader, place));
    }
    return loops;
}

case_loop read_loop(record_reader& reader, int place)
{
    return case_loop{.vertices = read_vertices(reader, place), .weights = read_weights(reader, place)};
}

std::vector<skeleton_solver::vector2> read_vertices(record_reader& reader, int place)
{
    reader.take("loop", read_fault::inconsistent_count);
    expect_place(reader, place);
    int const count = read_count(reader);
    std::vector<skeleton_solver::vector2> vertices;
    for (int at = 0; at < count && !reader.has_failed(); ++at)
    {
        reader.take("vertex", read_fault::inconsistent_count);
        expect_place(reader, place);
        expect_place(reader, at);
        vertices.push_back(read_point(reader));
    }
    return vertices;
}

std::optional<std::vector<double>> read_weights(record_reader& reader, int place)
{
    reader.take("weights");
    expect_place(reader, place);
    return read_optional(reader, [](record_reader& from) { return read_list(from, read_number); });
}

template <typename Floor>
std::optional<Floor> read_floor(record_reader& reader, std::string_view name)
{
    reader.take("option");
    expect_word(reader, name);
    return read_optional(reader, [](record_reader& from) { return Floor{read_number(from)}; });
}

skeleton_solver::winding_policy read_winding(record_reader& reader)
{
    reader.take("option");
    expect_word(reader, "winding");
    return read_optional(reader, [](record_reader& from) { return read_named(from, winding_names); })
        .value_or(skeleton_solver::winding_policy::normalise);
}
}
