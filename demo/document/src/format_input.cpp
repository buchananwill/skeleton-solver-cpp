#include <skeleton_solver/winding_policy.h>

#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/input_file.h>
#include <skeleton_solver_demo/number_field.h>
#include <skeleton_solver_demo/solve_input.h>
#include <string>
#include <string_view>
#include <vector>

namespace skeleton_solver_demo
{
namespace detail
{
void append_loop(std::string& text, std::size_t place, input_loop const& loop);
void append_weights(std::string& text, std::size_t place, std::vector<double> const& weights);
void append_options(std::string& text, solve_input const& input);
template <typename Floor>
void append_floor(std::string& text, std::string_view name, std::optional<Floor> const& floor);
}

std::string format_solve_input(solve_input const& input)
{
    std::string text = "skeleton_case 1\nloops " + std::to_string(input.loops.size()) + '\n';
    for (std::size_t place = 0; place < input.loops.size(); ++place)
    {
        detail::append_loop(text, place, input.loops[place]);
    }
    detail::append_options(text, input);
    text += "end\n";
    return text;
}

namespace detail
{
void append_loop(std::string& text, std::size_t place, input_loop const& loop)
{
    std::string const loop_place = std::to_string(place);
    text += "loop " + loop_place + ' ' + std::to_string(loop.vertices.size()) + '\n';
    for (std::size_t at = 0; at < loop.vertices.size(); ++at)
    {
        text += "vertex " + loop_place + ' ' + std::to_string(at) + ' ' + format_number(loop.vertices[at].x) + ' '
                + format_number(loop.vertices[at].y) + '\n';
    }
    append_weights(text, place, loop.weights);
}

// The empty array is written `-`, as the oracle writes an omitted one.
void append_weights(std::string& text, std::size_t place, std::vector<double> const& weights)
{
    text += "weights " + std::to_string(place);
    if (weights.empty())
    {
        text += " -\n";
        return;
    }
    text += ' ' + std::to_string(weights.size());
    for (double const weight : weights)
    {
        text += ' ' + format_number(weight);
    }
    text += '\n';
}

void append_options(std::string& text, solve_input const& input)
{
    append_floor(text, "perceptual_floor", input.perceptual_floor);
    append_floor(text, "noise_floor", input.noise_floor);
    bool const is_as_given = input.winding == skeleton_solver::winding_policy::as_given;
    text += is_as_given ? "option winding as_given\n" : "option winding normalise\n";
}

template <typename Floor>
void append_floor(std::string& text, std::string_view name, std::optional<Floor> const& floor)
{
    text += "option ";
    text += name;
    text += ' ' + (floor ? format_number(floor->value) : std::string{"-"}) + '\n';
}
}
}
