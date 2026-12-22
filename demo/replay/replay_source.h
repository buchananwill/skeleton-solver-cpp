#pragma once

#include <skeleton_solver_demo/scene.h>
#include <skeleton_solver_demo/source_failure.h>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/index_entry.h>
#include <string>
#include <variant>
#include <vector>

namespace skeleton_solver_demo
{
struct solve_input;

// A failure's message is `<path>:<line>: <fault>`, line 0 being the file as a whole.
[[nodiscard]] std::variant<scene, source_failure> read_replay_scene(std::string const& path);
[[nodiscard]] std::variant<skeleton_solver_oracle::case_record, source_failure>
read_replay_case(std::string const& path);
// The cases of `<oracle directory>/index.txt`, in its order.
[[nodiscard]] std::variant<std::vector<skeleton_solver_oracle::index_entry>, source_failure>
read_replay_list(std::string const& oracle_directory);
// Where this list entry's case file lies.
[[nodiscard]] std::string make_replay_case_path(std::string const& oracle_directory,
                                                skeleton_solver_oracle::index_entry const& entry);
[[nodiscard]] solve_input make_solve_input(skeleton_solver_oracle::case_input const& recorded);
}
