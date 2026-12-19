#pragma once

#include <optional>
#include <skeleton_solver_demo/solve_input.h>
#include <skeleton_solver_demo/source_failure.h>
#include <string>
#include <string_view>
#include <variant>

namespace skeleton_solver_demo
{
enum class case_ending { input_only, recorded_outcome }; // `end`, or an `outcome` record

struct parsed_case
{
    solve_input input;
    case_ending ending{};
};

// A failure's message is `<line>: <fault>`, line 0 being the file as a whole.
[[nodiscard]] std::variant<parsed_case, source_failure> parse_case(std::string_view text);
[[nodiscard]] std::string format_solve_input(solve_input const& input);
// A failure's message is `<path>:<line>: <fault>`.
[[nodiscard]] std::variant<parsed_case, source_failure> read_case_file(std::string const& path);
// Replaces only a file that itself parses as `input_only`, and creates a file that does not exist. The text goes to
// `<path>.saving` first and is renamed over the path, so a write that fails leaves the path as it was.
[[nodiscard]] std::optional<source_failure> write_solve_input(std::string const& path, solve_input const& input);
}
