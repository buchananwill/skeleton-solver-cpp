#pragma once

#include <skeleton_solver_demo/scene.h>
#include <skeleton_solver_demo/source_failure.h>
#include <string>
#include <variant>

namespace skeleton_solver_demo
{
// The solve of a case file's leading input records; a failure's message is `<path>:<line>: <fault>`.
[[nodiscard]] std::variant<scene, source_failure> read_scene(std::string const& path);
}
