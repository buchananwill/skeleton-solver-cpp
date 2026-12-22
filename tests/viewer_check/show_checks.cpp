#include "show_checks.h"

#include "sdl_host.h"

#include <array>
#include <optional>
#include <skeleton_solver_demo/source_failure.h>
#include <string>
#include <string_view>

namespace skeleton_solver_tests::detail
{
using skeleton_solver_demo::frame_count;
using skeleton_solver_demo::source_failure;
using skeleton_solver_demo::window_visibility;

struct show_row
{
    std::string_view name;
    frame_count presented;
    window_visibility visibility;
    bool expected;
};

inline constexpr std::array<show_row, 5> show_rows{{
    {.name = "hidden before the first frame",
     .presented = frame_count{0},
     .visibility = window_visibility::hidden,
     .expected = false},
    {.name = "shown after the first frame",
     .presented = frame_count{1},
     .visibility = window_visibility::hidden,
     .expected = true},
    {.name = "asked again while still hidden",
     .presented = frame_count{2},
     .visibility = window_visibility::hidden,
     .expected = true},
    {.name = "not shown twice", .presented = frame_count{1}, .visibility = window_visibility::shown, .expected = false},
    {.name = "a shown window with no frame is left alone",
     .presented = frame_count{0},
     .visibility = window_visibility::shown,
     .expected = false},
}};

std::optional<source_failure> find_failed_show_row()
{
    for (show_row const& row : show_rows)
    {
        if (skeleton_solver_demo::should_show_window(row.presented, row.visibility) != row.expected)
        {
            return source_failure{.message = "show row \"" + std::string{row.name} + "\" gave the other answer"};
        }
    }
    return std::nullopt;
}
}
