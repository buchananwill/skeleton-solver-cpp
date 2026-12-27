#include "package_bits/package_input.h"

#include "double_bytes.h"

#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/vector2.h>
#include <skeleton_solver/winding_policy.h>

#include <cstddef>
#include <optional>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/parse_token.h>
#include <skeleton_solver_oracle/read_fault.h>
#include <skeleton_solver_oracle/read_result.h>
#include <skeleton_solver_oracle/text_record.h>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver_tests
{
namespace detail
{
using skeleton_solver_oracle::case_input;
using skeleton_solver_oracle::case_loop;
using skeleton_solver_oracle::read_failure;
using skeleton_solver_oracle::read_fault;
using skeleton_solver_oracle::text_record;

inline constexpr std::string_view package_input_format = "skeleton_solver_package_input 1";
inline constexpr std::string_view absent_option = "-";
inline constexpr std::string_view normalise_word = "normalise";
inline constexpr std::string_view as_given_word = "as_given";

// Walks the records in order; the first fault stops every later read, so a caller checks `failure` once at the end.
struct input_reading
{
    std::vector<text_record> records;
    std::size_t next{};
    int line{}; // the last record taken's
    std::optional<read_failure> failure;
};

template <typename Length>
[[nodiscard]] std::string make_option_digits(std::optional<Length> length)
{
    return length ? make_byte_digits(length->value) : std::string{absent_option};
}

template <typename Length>
[[nodiscard]] std::optional<Length> make_length(std::optional<double> value)
{
    return value ? std::optional{Length{*value}} : std::nullopt;
}

void add_loop_text(std::string& text, case_loop const& given);
[[nodiscard]] std::string_view spell_winding(skeleton_solver::winding_policy winding);
void fail_reading(input_reading& reading, read_fault fault);
// The record's values after its first word, or nothing and a fault where the next record is not `word` with that many.
[[nodiscard]] std::vector<std::string_view> take_record(input_reading& reading, std::string_view word,
                                                        std::size_t value_count);
[[nodiscard]] int read_count_token(input_reading& reading, std::string_view token);
[[nodiscard]] double read_number_token(input_reading& reading, std::string_view token);
[[nodiscard]] std::optional<double> read_option_token(input_reading& reading, std::string_view token);
[[nodiscard]] skeleton_solver::winding_policy read_winding_token(input_reading& reading, std::string_view token);
// At least one loop, the outline first.
[[nodiscard]] std::vector<case_loop> take_loops(input_reading& reading);
[[nodiscard]] case_loop take_loop(input_reading& reading);
[[nodiscard]] std::vector<double> take_numbers(input_reading& reading, std::string_view word, int count);
[[nodiscard]] std::optional<double> take_option(input_reading& reading, std::string_view word);
[[nodiscard]] skeleton_solver::winding_policy take_winding(input_reading& reading);
}

std::string make_package_input_text(skeleton_solver_oracle::case_input const& input)
{
    std::string text{detail::package_input_format};
    text += "\nloops " + std::to_string(input.loops.size()) + "\n";
    for (skeleton_solver_oracle::case_loop const& given : input.loops)
    {
        detail::add_loop_text(text, given);
    }
    text += "perceptual_floor " + detail::make_option_digits(input.perceptual_floor) + "\n";
    text += "noise_floor " + detail::make_option_digits(input.noise_floor) + "\n";
    text += "winding " + std::string{detail::spell_winding(input.winding)} + "\n";
    text += "end\n";
    return text;
}

skeleton_solver_oracle::read_result<skeleton_solver_oracle::case_input> read_package_input(std::string_view text)
{
    skeleton_solver_oracle::read_result<std::vector<skeleton_solver_oracle::text_record>> records =
        skeleton_solver_oracle::read_records(text, skeleton_solver_oracle::file_format{detail::package_input_format});
    if (std::holds_alternative<skeleton_solver_oracle::read_failure>(records))
    {
        return std::get<skeleton_solver_oracle::read_failure>(records);
    }
    detail::input_reading reading{.records =
                                      std::get<std::vector<skeleton_solver_oracle::text_record>>(std::move(records)),
                                  .next = 0,
                                  .line = 0,
                                  .failure = std::nullopt};
    std::vector<skeleton_solver_oracle::case_loop> loops = detail::take_loops(reading);
    std::optional<double> const perceptual_floor = detail::take_option(reading, "perceptual_floor");
    std::optional<double> const noise_floor = detail::take_option(reading, "noise_floor");
    skeleton_solver::winding_policy const winding = detail::take_winding(reading);
    if (!reading.failure && reading.next != reading.records.size())
    {
        reading.line = reading.records[reading.next].line;
        detail::fail_reading(reading, skeleton_solver_oracle::read_fault::unexpected_record);
    }
    if (reading.failure)
    {
        return *reading.failure;
    }
    return skeleton_solver_oracle::case_input{
        .loops = std::move(loops),
        .perceptual_floor = detail::make_length<skeleton_solver::perceptual_floor_length>(perceptual_floor),
        .noise_floor = detail::make_length<skeleton_solver::noise_floor_length>(noise_floor),
        .winding = winding};
}

namespace detail
{
void add_loop_text(std::string& text, case_loop const& given)
{
    std::size_t const weight_count = given.weights ? given.weights->size() : 0;
    text += "loop " + std::to_string(given.vertices.size()) + " " + std::to_string(weight_count) + "\n";
    for (skeleton_solver::vector2 const vertex : given.vertices)
    {
        text += "vertex " + make_byte_digits(vertex.x) + " " + make_byte_digits(vertex.y) + "\n";
    }
    if (!given.weights)
    {
        return;
    }
    for (double const weight : *given.weights)
    {
        text += "weight " + make_byte_digits(weight) + "\n";
    }
}

std::string_view spell_winding(skeleton_solver::winding_policy winding)
{
    switch (winding)
    {
    case skeleton_solver::winding_policy::normalise:
        return normalise_word;
    case skeleton_solver::winding_policy::as_given:
        return as_given_word;
    }
    return normalise_word;
}

void fail_reading(input_reading& reading, read_fault fault)
{
    if (!reading.failure)
    {
        reading.failure = read_failure{.fault = fault, .line = reading.line};
    }
}

std::vector<std::string_view> take_record(input_reading& reading, std::string_view word, std::size_t value_count)
{
    if (reading.failure)
    {
        return {};
    }
    if (reading.next == reading.records.size())
    {
        fail_reading(reading, read_fault::missing_end);
        return {};
    }
    text_record const& record = reading.records[reading.next];
    reading.line = record.line;
    ++reading.next;
    std::vector<std::string_view> tokens = skeleton_solver_oracle::split_tokens(record.text);
    if (tokens.front() != word)
    {
        fail_reading(reading, read_fault::unexpected_record);
        return {};
    }
    if (tokens.size() != value_count + 1)
    {
        fail_reading(reading, read_fault::wrong_value_count);
        return {};
    }
    tokens.erase(tokens.begin());
    return tokens;
}

int read_count_token(input_reading& reading, std::string_view token)
{
    std::optional<int> const count = skeleton_solver_oracle::parse_count(token);
    if (!count)
    {
        fail_reading(reading, read_fault::invalid_value);
        return 0;
    }
    return *count;
}

double read_number_token(input_reading& reading, std::string_view token)
{
    std::optional<double> const number = read_byte_digits(token);
    if (!number)
    {
        fail_reading(reading, read_fault::invalid_value);
        return 0;
    }
    return *number;
}

std::optional<double> read_option_token(input_reading& reading, std::string_view token)
{
    if (token == absent_option)
    {
        return std::nullopt;
    }
    return read_number_token(reading, token);
}

skeleton_solver::winding_policy read_winding_token(input_reading& reading, std::string_view token)
{
    if (token == as_given_word)
    {
        return skeleton_solver::winding_policy::as_given;
    }
    bool const is_default = token == normalise_word || token == absent_option;
    if (!is_default)
    {
        fail_reading(reading, read_fault::invalid_value);
    }
    return skeleton_solver::winding_policy::normalise;
}

std::vector<case_loop> take_loops(input_reading& reading)
{
    std::vector<std::string_view> const count = take_record(reading, "loops", 1);
    int const loop_count = count.empty() ? 0 : read_count_token(reading, count.front());
    if (loop_count == 0)
    {
        fail_reading(reading, read_fault::out_of_range);
    }
    std::vector<case_loop> loops;
    for (int at = 0; at < loop_count && !reading.failure; ++at)
    {
        loops.push_back(take_loop(reading));
    }
    return loops;
}

case_loop take_loop(input_reading& reading)
{
    std::vector<std::string_view> const counts = take_record(reading, "loop", 2);
    if (counts.empty())
    {
        return {};
    }
    int const vertex_count = read_count_token(reading, counts[0]);
    int const weight_count = read_count_token(reading, counts[1]);
    std::vector<skeleton_solver::vector2> vertices;
    for (int at = 0; at < vertex_count && !reading.failure; ++at)
    {
        std::vector<std::string_view> const vertex = take_record(reading, "vertex", 2);
        if (!vertex.empty())
        {
            vertices.push_back(skeleton_solver::vector2{.x = read_number_token(reading, vertex[0]),
                                                        .y = read_number_token(reading, vertex[1])});
        }
    }
    std::vector<double> weights = take_numbers(reading, "weight", weight_count);
    return case_loop{.vertices = std::move(vertices),
                     .weights = weight_count == 0 ? std::nullopt : std::optional{std::move(weights)}};
}

std::vector<double> take_numbers(input_reading& reading, std::string_view word, int count)
{
    std::vector<double> numbers;
    for (int at = 0; at < count && !reading.failure; ++at)
    {
        std::vector<std::string_view> const number = take_record(reading, word, 1);
        if (!number.empty())
        {
            numbers.push_back(read_number_token(reading, number.front()));
        }
    }
    return numbers;
}

std::optional<double> take_option(input_reading& reading, std::string_view word)
{
    std::vector<std::string_view> const value = take_record(reading, word, 1);
    return value.empty() ? std::nullopt : read_option_token(reading, value.front());
}

skeleton_solver::winding_policy take_winding(input_reading& reading)
{
    std::vector<std::string_view> const winding = take_record(reading, "winding", 1);
    return winding.empty() ? skeleton_solver::winding_policy::normalise : read_winding_token(reading, winding.front());
}
}
}
