#pragma once

#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/read_result.h>
#include <string>
#include <string_view>

// `<case id>.input`, the input of a case as the Godot package's transcripts read it (Godot package §1): every number
// as the 16 hex digits of its little-endian bytes, and `-` for an absent option.
namespace skeleton_solver_tests
{
[[nodiscard]] std::string make_package_input_text(skeleton_solver_oracle::case_input const& input);
// The input that text holds, at least its outline; a winding of `-` is the library's default.
[[nodiscard]] skeleton_solver_oracle::read_result<skeleton_solver_oracle::case_input>
read_package_input(std::string_view text);
}
