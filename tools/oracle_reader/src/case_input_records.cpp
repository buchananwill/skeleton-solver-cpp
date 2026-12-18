#include "case_input_records.h"

#include "record_reader.h"
#include "record_values.h"

#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/winding_policy.h>

#include <array>
#include <optional>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/read_fault.h>
#include <string_view>
#include <utility>

namespace skeleton_solver_oracle::detail
{
case_loop read_loop(record_reader& reader, int place);
std::optional<double> read_option(record_reader& reader, std::string_view name);

inline constexpr std::array<std::pair<std::string_view, skeleton_solver::winding_policy>, 2> winding_names{{
    {"normalise", skeleton_solver::winding_policy::normalise},
    {"as_given", skeleton_solver::winding_policy::as_given},
}};

case_input read_case_input(record_reader& reader)
{
    case_input input;
    reader.take("loops");
    int const count = read_count(reader);
    if (count == 0)
    {
        reader.fail(read_fault::inconsistent_count);
    }
    for (int place = 0; place < count && !reader.has_failed(); ++place)
    {
        input.loops.push_back(read_loop(reader, place));
    }
    if (std::optional<double> const floor = read_option(reader, "perceptual_floor"))
    {
        input.perceptual_floor = skeleton_solver::perceptual_floor_length{*floor};
    }
    if (std::optional<double> const floor = read_option(reader, "noise_floor"))
    {
        input.noise_floor = skeleton_solver::noise_floor_length{*floor};
    }
    reader.take("option");
    expect_word(reader, "winding");
    if (!is_absent(reader))
    {
        input.winding = read_named(reader, winding_names);
    }
    return input;
}

case_loop read_loop(record_reader& reader, int place)
{
    case_loop loop;
    reader.take("loop", read_fault::inconsistent_count);
    expect_place(reader, place);
    int const count = read_count(reader);
    for (int at = 0; at < count && !reader.has_failed(); ++at)
    {
        reader.take("vertex", read_fault::inconsistent_count);
        expect_place(reader, place);
        expect_place(reader, at);
        loop.vertices.push_back(read_point(reader));
    }
    reader.take("weights");
    expect_place(reader, place);
    if (!is_absent(reader))
    {
        loop.weights = read_number_list(reader);
    }
    return loop;
}

std::optional<double> read_option(record_reader& reader, std::string_view name)
{
    reader.take("option");
    expect_word(reader, name);
    if (is_absent(reader))
    {
        return std::nullopt;
    }
    return read_number(reader);
}
}
