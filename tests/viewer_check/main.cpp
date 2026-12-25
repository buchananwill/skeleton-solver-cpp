#include "canvas_checks.h"
#include "drag_checks.h"
#include "file_checks.h"
#include "frame_driver.h"
#include "frame_image.h"
#include "frame_reading.h"
#include "gesture_checks.h"
#include "layout_checks.h"
#include "sdl_host.h"
#include "show_checks.h"
#include "step_checks.h"

#include <skeleton_solver/strong_value.h>

#include <SDL3/SDL_video.h>
#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <functional>
#include <iostream>
#include <optional>
#include <skeleton_solver_demo/source_failure.h>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver_demo::sdl_host;
using skeleton_solver_demo::source_failure;

enum class exit_code { held = 0, failed = 1, usage = 2 };

using png_suffix = skeleton_solver::strong_value<struct png_suffix_tag, std::string_view>;

inline constexpr std::size_t program_name_and_two_paths = 3;
inline constexpr png_suffix second_run{".again.png"};
inline constexpr png_suffix opened_frame{".opened.png"};

[[nodiscard]] frame_result drive_to_dragged_frame(std::string const& case_file, std::string const& png_file);
[[nodiscard]] bool has_window_flag(sdl_host const& host, SDL_WindowFlags flag);
[[nodiscard]] bool has_two_values(frame_image const& frame);
[[nodiscard]] std::optional<source_failure> find_failed_row();
[[nodiscard]] std::optional<source_failure> find_failed_frames(std::string const& case_file,
                                                               std::string const& png_file);
[[nodiscard]] std::string replace_png_suffix(std::string const& png_file, png_suffix suffix);
[[nodiscard]] std::optional<source_failure> draw_hidden_solved_frames(case_window& window);
[[nodiscard]] std::optional<source_failure> find_wrong_opened_frame(case_window& window, std::string const& png_file);
[[nodiscard]] std::optional<source_failure> find_failed_assertion(std::vector<std::string> const& arguments);
[[nodiscard]] exit_code run_command(std::vector<std::string> const& arguments);

bool has_window_flag(sdl_host const& host, SDL_WindowFlags flag)
{
    return (SDL_GetWindowFlags(host.window.get()) & flag) != 0;
}

bool has_two_values(frame_image const& frame)
{
    return std::ranges::adjacent_find(frame.pixels, std::ranges::not_equal_to{}) != frame.pixels.end();
}

std::string replace_png_suffix(std::string const& png_file, png_suffix suffix)
{
    return std::filesystem::path{png_file}.replace_extension(suffix.value).string();
}

std::optional<source_failure> draw_hidden_solved_frames(case_window& window)
{
    if (!has_window_flag(window.host, SDL_WINDOW_HIDDEN))
    {
        return source_failure{.message = "the window was shown before the frames were drawn"};
    }
    if (std::optional<source_failure> failed = draw_solved_frames(window))
    {
        return failed;
    }
    if (!has_window_flag(window.host, SDL_WINDOW_HIDDEN))
    {
        return source_failure{.message = "the window was shown while frames were drawn"};
    }
    return std::nullopt;
}

std::optional<source_failure> find_wrong_opened_frame(case_window& window, std::string const& png_file)
{
    frame_result const read = read_frame(window.host, png_file);
    if (std::holds_alternative<source_failure>(read))
    {
        return std::get<source_failure>(read);
    }
    return find_missing_canvas_colour(std::get<frame_image>(read), window.state);
}

// Checks the opened case's frame and a drag, and returns the frame of the dragged edit's own solve.
frame_result drive_to_dragged_frame(std::string const& case_file, std::string const& png_file)
{
    case_window_result opened = open_case_window(case_file);
    if (std::holds_alternative<source_failure>(opened))
    {
        return std::get<source_failure>(opened);
    }
    auto& window = std::get<case_window>(opened);
    if (!has_window_flag(window.host, SDL_WINDOW_RESIZABLE))
    {
        return source_failure{.message = "the window cannot be resized"};
    }
    if (std::optional<source_failure> failed = draw_hidden_solved_frames(window))
    {
        return *failed;
    }
    if (std::optional<source_failure> wrong =
            find_wrong_opened_frame(window, replace_png_suffix(png_file, opened_frame)))
    {
        return *wrong;
    }
    if (std::optional<source_failure> wrong = find_wrong_drag_of_first_vertex(window))
    {
        return *wrong;
    }
    if (std::optional<source_failure> failed = draw_hidden_solved_frames(window))
    {
        return *failed;
    }
    return read_frame(window.host, png_file);
}

std::optional<source_failure> find_failed_row()
{
    if (std::optional<source_failure> failed = find_failed_layout_row())
    {
        return failed;
    }
    if (std::optional<source_failure> failed = find_failed_show_row())
    {
        return failed;
    }
    return find_failed_step_row();
}

std::optional<source_failure> find_failed_frames(std::string const& case_file, std::string const& png_file)
{
    frame_result const first = drive_to_dragged_frame(case_file, png_file);
    if (std::holds_alternative<source_failure>(first))
    {
        return std::get<source_failure>(first);
    }
    frame_result const again = drive_to_dragged_frame(case_file, replace_png_suffix(png_file, second_run));
    if (std::holds_alternative<source_failure>(again))
    {
        return std::get<source_failure>(again);
    }
    if (!has_two_values(std::get<frame_image>(first)))
    {
        return source_failure{.message = "no frame was drawn: every pixel has one value"};
    }
    if (std::get<frame_image>(first) != std::get<frame_image>(again))
    {
        return source_failure{.message = "two runs gave different pixels"};
    }
    return std::nullopt;
}

std::optional<source_failure> find_failed_assertion(std::vector<std::string> const& arguments)
{
    if (std::optional<source_failure> failed = find_failed_row())
    {
        return failed;
    }
    if (std::optional<source_failure> failed = find_failed_file_row(arguments[1], arguments[2]))
    {
        return failed;
    }
    if (std::optional<source_failure> failed = find_failed_frames(arguments[1], arguments[2]))
    {
        return failed;
    }
    if (std::optional<source_failure> failed = find_interrupted_drag_in_new_window(arguments[1]))
    {
        return failed;
    }
    if (std::optional<source_failure> failed = find_failed_gesture(arguments[1]))
    {
        return failed;
    }
    if (std::optional<source_failure> failed = find_short_stroke_halo(arguments[1]))
    {
        return failed;
    }
    return find_unbounded_paint(arguments[1]);
}

exit_code run_command(std::vector<std::string> const& arguments)
{
    if (arguments.size() != program_name_and_two_paths)
    {
        std::cerr << "usage: skeleton_solver_viewer_check <case file> <png file>\n";
        return exit_code::usage;
    }
    if (std::optional<source_failure> failed = find_failed_assertion(arguments))
    {
        std::cerr << "assertion failed: " << failed->message << '\n';
        return exit_code::failed;
    }
    std::cout
        << "frame check: the layout, show, step and file rules hold, the window stayed hidden, the canvas "
           "holds its colours and nothing far off it, a selected stroke's halo reaches past its ends, two runs agree, "
           "the drags and gestures held, "
        << arguments[2] << " written\n";
    return exit_code::held;
}
}

int main(int argc, char** argv)
{
    std::vector<std::string> const arguments(argv, argv + argc);
    return static_cast<int>(skeleton_solver_tests::detail::run_command(arguments));
}
