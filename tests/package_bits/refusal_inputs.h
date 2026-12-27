#pragma once

#include <skeleton_solver/input_refusal.h>

#include <span>
#include <string>
#include <string_view>

namespace skeleton_solver_tests
{
// A hand-written input of tests/package_bits/refusals, which the library refuses with `kind`.
struct refusal_input
{
    skeleton_solver::refusal_kind kind{};
    std::string_view name; // the file's stem, the kind's enumerator
};

// One for each refusal kind that a small finite input reaches (Godot package decision 55), so none for a non-finite
// vertex, an input too large or an unsupported floating-point environment.
[[nodiscard]] std::span<refusal_input const> list_refusal_inputs();
[[nodiscard]] std::string make_refusal_input_path(refusal_input input);
// `refusal_<name>`, beside the roster's `<suite>_<name>`.
[[nodiscard]] std::string make_refusal_case_id(refusal_input input);
}
