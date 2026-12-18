#pragma once

namespace skeleton_solver
{
struct normalisation;
struct vector2;

// None of these checks what it is given.
[[nodiscard]] vector2 normalise_position(normalisation across, vector2 caller_position);
[[nodiscard]] vector2 denormalise_position(normalisation across, vector2 unit_position);
[[nodiscard]] double normalise_length(normalisation across, double caller_length);
[[nodiscard]] double denormalise_length(normalisation across, double unit_length);
[[nodiscard]] double normalise_area(normalisation across, double caller_area);
[[nodiscard]] double denormalise_area(normalisation across, double unit_area);
}
