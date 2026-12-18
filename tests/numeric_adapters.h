#pragma once

#include "numeric_answers.h"
#include "numeric_evaluations.h"
#include "token_reader.h"

#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/vector2.h>

// An evaluation of a primitive, by the form of its inputs.
namespace skeleton_solver_tests::detail
{
template <typename Primitive>
[[nodiscard]] evaluation of_number(Primitive primitive)
{
    return [primitive](token_reader& inputs) { return answer_result(primitive(read_number(inputs))); };
}

template <typename Primitive>
[[nodiscard]] evaluation of_two_numbers(Primitive primitive)
{
    return [primitive](token_reader& inputs) {
        auto const [first, second] = read_fixed<2>(inputs, read_number);
        return answer_result(primitive(first, second));
    };
}

template <typename Primitive>
[[nodiscard]] evaluation of_list(Primitive primitive)
{
    return [primitive](token_reader& inputs) { return answer_result(primitive(read_counted(inputs, read_number))); };
}

template <typename Primitive>
[[nodiscard]] evaluation of_floor(Primitive primitive)
{
    return [primitive](token_reader& inputs) {
        return answer_result(primitive(skeleton_solver::perceptual_floor_length{read_number(inputs)}));
    };
}

template <typename Primitive>
[[nodiscard]] evaluation of_point(Primitive primitive)
{
    return [primitive](token_reader& inputs) { return answer_result(primitive(read_point(inputs))); };
}

template <typename Primitive>
[[nodiscard]] evaluation of_two_points(Primitive primitive)
{
    return [primitive](token_reader& inputs) {
        auto const [first, second] = read_fixed<2>(inputs, read_point);
        return answer_result(primitive(first, second));
    };
}

// Two points, and the bar they are judged by.
template <typename Bar, typename Primitive>
[[nodiscard]] evaluation of_two_points_and_bar(Primitive primitive)
{
    return [primitive](token_reader& inputs) {
        auto const [first, second] = read_fixed<2>(inputs, read_point);
        Bar const bar{read_number(inputs)};
        return answer_result(primitive(first, second, bar));
    };
}

template <typename Primitive>
[[nodiscard]] evaluation of_ring(Primitive primitive)
{
    return [primitive](token_reader& inputs) { return answer_result(primitive(read_counted(inputs, read_point))); };
}
}
