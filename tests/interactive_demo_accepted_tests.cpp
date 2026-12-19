#include "demo_case_fixtures.h"
#include "interactive_demo_rows.h"
#include "planted_text.h"
#include "solve_input_bits.h"
#include "source_failure_message.h"
#include "test_registry.h"

#include <skeleton_solver/winding_policy.h>

#include <gtest/gtest.h>

#include <limits>
#include <optional>
#include <skeleton_solver_demo/input_file.h>
#include <skeleton_solver_demo/solve_input.h>
#include <skeleton_solver_demo/source_failure.h>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
struct accepted_row
{
    std::string name;
    std::optional<case_text> text; // nothing where the plant found no line to replace
    skeleton_solver_demo::case_ending ending{};
    skeleton_solver_demo::solve_input input;
};

[[nodiscard]] std::vector<accepted_row> make_accepted_rows();
[[nodiscard]] skeleton_solver_demo::solve_input make_special_input();
void check_accepted(accepted_row const& row);
void check_starting_input();

void add_input_accepted_rows()
{
    for (auto const& row : make_accepted_rows())
    {
        add_test("skeleton.interactive_demo.input_accepted." + row.name, [row] { check_accepted(row); });
    }
    add_test("skeleton.interactive_demo.starting_input.the_l", check_starting_input);
}

skeleton_solver_demo::solve_input make_special_input()
{
    return {.loops = {{.vertices = {{.x = -0.0, .y = std::numeric_limits<double>::quiet_NaN()},
                                    {.x = std::numeric_limits<double>::infinity(),
                                     .y = -std::numeric_limits<double>::infinity()},
                                    {.x = 5e-324, .y = 1.7976931348623157e308}},
                       .weights = {}}},
            .perceptual_floor = std::nullopt,
            .noise_floor = std::nullopt,
            .winding = skeleton_solver::winding_policy::normalise};
}

std::vector<accepted_row> make_accepted_rows()
{
    case_text const plain = join_lines(make_base_lines());
    return {
        {.name = "plain",
         .text = plain,
         .ending = skeleton_solver_demo::case_ending::input_only,
         .input = make_base_input()},
        {.name = "crlf",
         .text = join_lines(make_base_lines(), line_ending::carriage_return_line_feed),
         .ending = skeleton_solver_demo::case_ending::input_only,
         .input = make_base_input()},
        {.name = "last_line_unterminated",
         .text = case_text{plain.value.substr(0, plain.value.size() - 1)},
         .ending = skeleton_solver_demo::case_ending::input_only,
         .input = make_base_input()},
        {.name = "outcome_stops_the_reading",
         .text = plant_in_base(replaced_lines{"end"},
                               replacing_text{"outcome solved\ncomplete 1\nnothing this reader knows"}),
         .ending = skeleton_solver_demo::case_ending::recorded_outcome,
         .input = make_base_input()},
        {.name = "weights_of_none",
         .text = plant_in_base(replaced_lines{"weights 0 -"}, replacing_text{"weights 0 0"}),
         .ending = skeleton_solver_demo::case_ending::input_only,
         .input = make_base_input()},
        {.name = "every_option_given",
         .text = plant_in_base(
             replaced_lines{"weights 0 -\noption perceptual_floor -\noption noise_floor -\noption winding -"},
             replacing_text{"weights 0 3 1 2 1.5\noption perceptual_floor 0.5\noption noise_floor 1.5e-7\n"
                            "option winding as_given"}),
         .ending = skeleton_solver_demo::case_ending::input_only,
         .input = make_given_input()},
        {.name = "special_numbers",
         .text = plant_in_base(
             replaced_lines{"vertex 0 0 0 0\nvertex 0 1 4 0\nvertex 0 2 0 3"},
             replacing_text{"vertex 0 0 -0 nan\nvertex 0 1 inf -inf\nvertex 0 2 5e-324 1.7976931348623157e+308"}),
         .ending = skeleton_solver_demo::case_ending::input_only,
         .input = make_special_input()},
    };
}

void check_accepted(accepted_row const& row)
{
    ASSERT_TRUE(row.text.has_value()) << "the plant found no line to replace";
    std::variant<skeleton_solver_demo::parsed_case, skeleton_solver_demo::source_failure> const parsed =
        skeleton_solver_demo::parse_case(row.text->value);
    ASSERT_TRUE(std::holds_alternative<skeleton_solver_demo::parsed_case>(parsed))
        << std::get<skeleton_solver_demo::source_failure>(parsed).message;
    auto const& read = std::get<skeleton_solver_demo::parsed_case>(parsed);
    EXPECT_EQ(read.ending, row.ending);
    EXPECT_TRUE(have_same_input(read.input, row.input));
}

// SSC.D201's L, in screen-pixel units, clockwise with y up.
void check_starting_input()
{
    skeleton_solver_demo::solve_input const expected{.loops = {{.vertices = {{.x = 0, .y = 0},
                                                                             {.x = 0, .y = 800},
                                                                             {.x = 400, .y = 800},
                                                                             {.x = 400, .y = 400},
                                                                             {.x = 800, .y = 400},
                                                                             {.x = 800, .y = 0}},
                                                                .weights = {}}},
                                                     .perceptual_floor = std::nullopt,
                                                     .noise_floor = std::nullopt,
                                                     .winding = skeleton_solver::winding_policy::normalise};
    EXPECT_TRUE(have_same_input(skeleton_solver_demo::make_starting_input(), expected));
}
}
