#pragma once

#include <skeleton_solver/strong_value.h>

#include <cstddef>
#include <string>
#include <variant>

namespace skeleton_solver_demo
{
using diagnostic_place = skeleton_solver::strong_value<struct diagnostic_place_tag, std::size_t>;

struct refusal_place
{
    friend bool operator==(refusal_place const&, refusal_place const&) = default;
};

// What a press on a line selects: nothing, a diagnostic by `select_diagnostic`, or the refusal by `select_refusal`.
using report_target = std::variant<std::monostate, diagnostic_place, refusal_place>;

struct report_line
{
    std::string text;
    report_target selects;

    friend bool operator==(report_line const&, report_line const&) = default;
};
}
