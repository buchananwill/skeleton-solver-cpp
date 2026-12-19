#pragma once

#include <string>

namespace skeleton_solver
{
enum class geometry_error_kind {
    incomplete_result,
    invalid_offset,
    invalid_min_edge_length,
    invalid_mitre_tolerance,
    untraceable_face,
    malformed_result, // not upstream's, nor is the one below
    unsupported_floating_point_environment,
};

struct geometry_error
{
    geometry_error_kind kind{};
    std::string detail; // for people; not a contract
};
}
