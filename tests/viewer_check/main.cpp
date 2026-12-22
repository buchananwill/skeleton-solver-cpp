#include "canvas_checks.h"
#include "drag_checks.h"
#include "file_checks.h"
#include "frame_driver.h"
#include "frame_image.h"
#include "gesture_checks.h"
#include "layout_checks.h"
#include "sdl_host.h"
#include "show_checks.h"
#include "step_checks.h"

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_surface.h>
#include <SDL3/SDL_video.h>
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <iostream>
#include <memory>
#include <optional>
#include <skeleton_solver_demo/source_failure.h>
#include <string>
#include <system_error>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver_demo::sdl_host;
using skeleton_solver_demo::source_failure;

enum class exit_code { held = 0, failed = 1, usage = 2 };

struct surface_shutdown
{
    void operator()(SDL_Surface* surface) const;
};

using frame_result = std::variant<frame_image, source_failure>;

inline constexpr std::size_t program_name_and_two_paths = 3;

[[nodiscard]] frame_result draw_frames(std::string const& case_file, std::string const& png_file);
[[nodiscard]] frame_result read_frame(sdl_host& host, std::string const& png_file);
[[nodiscard]] frame_result read_pixels(SDL_Surface& image);
[[nodiscard]] std::optional<source_failure> append_row(SDL_Surface& image, int row, frame_image& frame);
[[nodiscard]] bool is_hidden(sdl_host const& host);
[[nodiscard]] bool has_two_values(frame_image const& frame);
[[nodiscard]] std::optional<source_failure> find_failed_row();
[[nodiscard]] std::optional<source_failure> find_failed_frames(std::string const& case_file,
                                                               std::string const& png_file);
[[nodiscard]] std::string make_second_png_file(std::string const& png_file);
[[nodiscard]] std::string make_opened_png_file(std::string const& png_file);
[[nodiscard]] std::optional<source_failure> find_failed_hidden_frames(case_window& window);
[[nodiscard]] std::optional<source_failure> find_wrong_opened_frame(case_window& window, std::string const& png_file);
[[nodiscard]] std::optional<source_failure> find_unwritten_png(SDL_Surface& image, std::string const& png_file);
[[nodiscard]] std::optional<source_failure> find_failed_assertion(std::vector<std::string> const& arguments);
[[nodiscard]] exit_code run_command(std::vector<std::string> const& arguments);

void surface_shutdown::operator()(SDL_Surface* surface) const
{
    SDL_DestroySurface(surface);
}

bool is_hidden(sdl_host const& host)
{
    return (SDL_GetWindowFlags(host.window.get()) & SDL_WINDOW_HIDDEN) != 0;
}

bool has_two_values(frame_image const& frame)
{
    return std::ranges::adjacent_find(frame.pixels, std::ranges::not_equal_to{}) != frame.pixels.end();
}

std::string make_second_png_file(std::string const& png_file)
{
    return std::filesystem::path{png_file}.replace_extension(".again.png").string();
}

std::string make_opened_png_file(std::string const& png_file)
{
    return std::filesystem::path{png_file}.replace_extension(".opened.png").string();
}

std::optional<source_failure> append_row(SDL_Surface& image, int row, frame_image& frame)
{
    for (int column = 0; column < image.w; ++column)
    {
        std::uint8_t red = 0;
        std::uint8_t green = 0;
        std::uint8_t blue = 0;
        std::uint8_t alpha = 0;
        if (!SDL_ReadSurfacePixel(&image, column, row, &red, &green, &blue, &alpha))
        {
            return source_failure{.message = std::string{"a pixel was not read: "} + SDL_GetError()};
        }
        frame.pixels.push_back((static_cast<std::uint32_t>(alpha) << 24U) | (static_cast<std::uint32_t>(red) << 16U)
                               | (static_cast<std::uint32_t>(green) << 8U) | static_cast<std::uint32_t>(blue));
    }
    return std::nullopt;
}

frame_result read_pixels(SDL_Surface& image)
{
    frame_image frame{.width = image.w, .pixels = {}};
    for (int row = 0; row < image.h; ++row)
    {
        if (std::optional<source_failure> unread = append_row(image, row, frame))
        {
            return *unread;
        }
    }
    return frame;
}

std::optional<source_failure> find_unwritten_png(SDL_Surface& image, std::string const& png_file)
{
    if (!SDL_SavePNG(&image, png_file.c_str()))
    {
        return source_failure{.message = std::string{"no PNG was written: "} + SDL_GetError()};
    }
    std::error_code problem;
    std::uintmax_t const size = std::filesystem::file_size(png_file, problem);
    bool const is_empty_or_missing = problem || size == 0;
    if (is_empty_or_missing)
    {
        return source_failure{.message = "the PNG file is empty or missing"};
    }
    return std::nullopt;
}

frame_result read_frame(sdl_host& host, std::string const& png_file)
{
    std::unique_ptr<SDL_Surface, surface_shutdown> const image{SDL_RenderReadPixels(host.renderer.get(), nullptr)};
    if (image == nullptr)
    {
        return source_failure{.message = std::string{"no frame was read: "} + SDL_GetError()};
    }
    if (std::optional<source_failure> unwritten = find_unwritten_png(*image, png_file))
    {
        return *unwritten;
    }
    return read_pixels(*image);
}

std::optional<source_failure> find_failed_hidden_frames(case_window& window)
{
    if (!is_hidden(window.host))
    {
        return source_failure{.message = "the window was shown before the frames were drawn"};
    }
    if (std::optional<source_failure> failed = draw_solved_frames(window))
    {
        return failed;
    }
    if (!is_hidden(window.host))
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

// The frame returned is the one of the dragged edit's own solve.
frame_result draw_frames(std::string const& case_file, std::string const& png_file)
{
    case_window_result opened = open_case_window(case_file);
    if (std::holds_alternative<source_failure>(opened))
    {
        return std::get<source_failure>(opened);
    }
    auto& window = std::get<case_window>(opened);
    if (std::optional<source_failure> failed = find_failed_hidden_frames(window))
    {
        return *failed;
    }
    if (std::optional<source_failure> wrong = find_wrong_opened_frame(window, make_opened_png_file(png_file)))
    {
        return *wrong;
    }
    if (std::optional<source_failure> wrong = find_wrong_first_drag(window))
    {
        return *wrong;
    }
    if (std::optional<source_failure> failed = find_failed_hidden_frames(window))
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
    frame_result const first = draw_frames(case_file, png_file);
    if (std::holds_alternative<source_failure>(first))
    {
        return std::get<source_failure>(first);
    }
    frame_result const again = draw_frames(case_file, make_second_png_file(png_file));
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
    if (std::optional<source_failure> failed = find_failed_interrupted_drag(arguments[1]))
    {
        return failed;
    }
    if (std::optional<source_failure> failed = find_failed_gesture(arguments[1]))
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
    std::cout << "frame check: the layout, show, step and file rules hold, the window stayed hidden, the canvas "
                 "holds its colours and nothing far off it, two runs agree, the drags and gestures held, "
              << arguments[2] << " written\n";
    return exit_code::held;
}
}

int main(int argc, char** argv)
{
    std::vector<std::string> const arguments(argv, argv + argc);
    return static_cast<int>(skeleton_solver_tests::detail::run_command(arguments));
}
