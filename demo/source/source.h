#pragma once

#include <skeleton_solver_demo/scene.h>
#include <string>
#include <variant>

namespace skeleton_solver_demo
{
struct source_failure
{
    std::string message;
};

[[nodiscard]] std::variant<scene, source_failure> read_scene(std::string const& path);
}
