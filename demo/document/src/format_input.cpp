#include "record_words.h"

#include <skeleton_solver/strong_value.h>

#include <algorithm>
#include <cstddef>
#include <iterator>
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
using option_name = skeleton_solver::strong_value<struct option_name_tag, std::string_view>;

void append_record(std::string& text, std::vector<std::string_view> const& fields);
void append_loop(std::string& text, std::size_t place, input_loop const& loop);
void append_weights(std::string& text, std::size_t place, std::vector<double> const& weights);
void append_options(std::string& text, solve_input const& input);
template <typename Floor>
void append_floor(std::string& text, option_name name, std::optional<Floor> floor);
}

std::string format_solve_input(solve_input const& input)
{
    std::string text;
    detail::append_record(text, {detail::format_line});
    detail::append_record(text, {detail::loops_word, std::to_string(input.loops.size())});
    for (std::size_t place = 0; place < input.loops.size(); ++place)
    {
        detail::append_loop(text, place, input.loops[place]);
    }
    detail::append_options(text, input);
    detail::append_record(text, {detail::end_word});
    return text;
}

namespace detail
{
void append_record(std::string& text, std::vector<std::string_view> const& fields)
{
    std::string_view separator;
    for (std::string_view const field : fields)
    {
        text += separator;
        text += field;
        separator = " ";
    }
    text += '\n';
}

void append_loop(std::string& text, std::size_t place, input_loop const& loop)
{
    std::string const loop_place = std::to_string(place);
    append_record(text, {loop_word, loop_place, std::to_string(loop.vertices.size())});
    for (std::size_t at = 0; at < loop.vertices.size(); ++at)
    {
        append_record(text, {vertex_word, loop_place, std::to_string(at), format_number(loop.vertices[at].x),
                             format_number(loop.vertices[at].y)});
    }
    append_weights(text, place, loop.weights);
}

// The empty array is written `-`, as the oracle writes an omitted one.
void append_weights(std::string& text, std::size_t place, std::vector<double> const& weights)
{
    std::string const weights_place = std::to_string(place);
    if (weights.empty())
    {
        append_record(text, {weights_word, weights_place, absent_word});
        return;
    }
    std::vector<std::string> numbers;
    std::ranges::transform(weights, std::back_inserter(numbers), format_number);
    std::string const count = std::to_string(weights.size());
    std::vector<std::string_view> fields{weights_word, weights_place, count};
    fields.insert(fields.end(), numbers.begin(), numbers.end());
    append_record(text, fields);
}

void append_options(std::string& text, solve_input const& input)
{
    append_floor(text, option_name{perceptual_floor_word}, input.perceptual_floor);
    append_floor(text, option_name{noise_floor_word}, input.noise_floor);
    append_record(text, {option_word, winding_word, spell_winding(input.winding)});
}

template <typename Floor>
void append_floor(std::string& text, option_name name, std::optional<Floor> floor)
{
    std::string const spelled = floor ? format_number(floor->value) : std::string{absent_word};
    append_record(text, {option_word, name.value, spelled});
}
}
}
