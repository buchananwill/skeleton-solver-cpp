#include "demo_case_fixtures.h"

#include "planted_text.h"

#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/vector2.h>
#include <skeleton_solver/winding_policy.h>

#include <optional>
#include <skeleton_solver_demo/solve_input.h>
#include <string>
#include <utility>
#include <vector>

namespace skeleton_solver_tests::detail
{
[[nodiscard]] std::vector<skeleton_solver::vector2> make_base_vertices();

text_lines make_base_lines()
{
    return {"skeleton_case 1",      "loops 1",          "loop 0 3",    "vertex 0 0 0 0",
            "vertex 0 1 4 0",       "vertex 0 2 0 3",   "weights 0 -", "option perceptual_floor -",
            "option noise_floor -", "option winding -", "end"};
}

case_text join_lines(text_lines const& lines, line_ending ending)
{
    std::string const terminator = ending == line_ending::line_feed ? "\n" : "\r\n";
    std::string text;
    for (std::string const& line : lines)
    {
        text += line + terminator;
    }
    return case_text{text};
}

std::optional<case_text> plant_in_base(replaced_lines from, replacing_text to)
{
    std::optional<std::string> planted = replace_lines(join_lines(make_base_lines()).value, from, to);
    if (!planted)
    {
        return std::nullopt;
    }
    return case_text{*std::move(planted)};
}

testing::AssertionResult is_planted(std::optional<case_text> const& text)
{
    if (!text)
    {
        return testing::AssertionFailure() << "the plant found no line to replace";
    }
    return testing::AssertionSuccess();
}

std::vector<skeleton_solver::vector2> make_base_vertices()
{
    return {{.x = 0, .y = 0}, {.x = 4, .y = 0}, {.x = 0, .y = 3}};
}

skeleton_solver_demo::solve_input make_base_input()
{
    return {.loops = {{.vertices = make_base_vertices(), .weights = {}}},
            .perceptual_floor = std::nullopt,
            .noise_floor = std::nullopt,
            .winding = skeleton_solver::winding_policy::normalise};
}

skeleton_solver_demo::solve_input make_given_input()
{
    return {.loops = {{.vertices = make_base_vertices(), .weights = {1, 2, 1.5}}},
            .perceptual_floor = skeleton_solver::perceptual_floor_length{0.5},
            .noise_floor = skeleton_solver::noise_floor_length{1.5e-7},
            .winding = skeleton_solver::winding_policy::as_given};
}
}
