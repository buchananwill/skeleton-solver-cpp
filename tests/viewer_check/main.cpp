#include "sdl_host.h"
#include "viewer_state.h"

#include <SDL3/SDL.h>
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <iostream>
#include <memory>
#include <optional>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/source_failure.h>
#include <string>
#include <system_error>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver_tests
{
enum class exit_code { held = 0, failed = 1, usage = 2 };

struct surface_shutdown
{
    void operator()(SDL_Surface* surface) const;
};

struct drawn_frame
{
    std::unique_ptr<SDL_Surface, surface_shutdown> image;
    std::vector<std::uint32_t> pixels; // 0xAARRGGBB of each, row by row
};

inline constexpr int frames_drawn = 4;
inline constexpr std::size_t program_name_and_two_paths = 3;

[[nodiscard]] std::variant<drawn_frame, skeleton_solver_demo::source_failure> draw_frames(std::string const& case_file);
[[nodiscard]] std::variant<drawn_frame, skeleton_solver_demo::source_failure>
draw_opened_frames(skeleton_solver_demo::session const& opened);
[[nodiscard]] std::variant<drawn_frame, skeleton_solver_demo::source_failure>
read_frame(skeleton_solver_demo::sdl_host& host);
[[nodiscard]] std::vector<std::uint32_t> read_pixels(SDL_Surface& image);
[[nodiscard]] std::optional<skeleton_solver_demo::source_failure>
find_failed_assertion(drawn_frame const& first, drawn_frame const& again, std::string const& png_file);
[[nodiscard]] std::optional<skeleton_solver_demo::source_failure>
find_failure(std::variant<drawn_frame, skeleton_solver_demo::source_failure> const& drawn);
[[nodiscard]] exit_code run_command(std::vector<std::string> const& arguments);

void surface_shutdown::operator()(SDL_Surface* surface) const
{
    SDL_DestroySurface(surface);
}

std::vector<std::uint32_t> read_pixels(SDL_Surface& image)
{
    std::vector<std::uint32_t> pixels;
    for (int row = 0; row < image.h; ++row)
    {
        for (int column = 0; column < image.w; ++column)
        {
            std::uint8_t red = 0;
            std::uint8_t green = 0;
            std::uint8_t blue = 0;
            std::uint8_t alpha = 0;
            SDL_ReadSurfacePixel(&image, column, row, &red, &green, &blue, &alpha);
            pixels.push_back((static_cast<std::uint32_t>(alpha) << 24U) | (static_cast<std::uint32_t>(red) << 16U)
                             | (static_cast<std::uint32_t>(green) << 8U) | static_cast<std::uint32_t>(blue));
        }
    }
    return pixels;
}

std::variant<drawn_frame, skeleton_solver_demo::source_failure> read_frame(skeleton_solver_demo::sdl_host& host)
{
    if ((SDL_GetWindowFlags(host.window.get()) & SDL_WINDOW_HIDDEN) == 0)
    {
        return skeleton_solver_demo::source_failure{.message = "the window was shown"};
    }
    std::unique_ptr<SDL_Surface, surface_shutdown> image{SDL_RenderReadPixels(host.renderer.get(), nullptr)};
    if (image == nullptr)
    {
        return skeleton_solver_demo::source_failure{.message = std::string{"no frame was read: "} + SDL_GetError()};
    }
    std::vector<std::uint32_t> pixels = read_pixels(*image);
    return drawn_frame{.image = std::move(image), .pixels = std::move(pixels)};
}

std::variant<drawn_frame, skeleton_solver_demo::source_failure>
draw_opened_frames(skeleton_solver_demo::session const& opened)
{
    skeleton_solver_demo::viewer_state state =
        skeleton_solver_demo::make_viewer_state(opened, skeleton_solver_demo::opening_kind::opened_case);
    std::variant<skeleton_solver_demo::sdl_host, skeleton_solver_demo::source_failure> opening =
        skeleton_solver_demo::open_host(skeleton_solver_demo::renderer_choice::software);
    if (std::holds_alternative<skeleton_solver_demo::source_failure>(opening))
    {
        return std::get<skeleton_solver_demo::source_failure>(opening);
    }
    skeleton_solver_demo::sdl_host& host = std::get<skeleton_solver_demo::sdl_host>(opening);
    for (int frame = 0; frame < frames_drawn; ++frame)
    {
        if (skeleton_solver_demo::poll_events(host) != skeleton_solver_demo::window_status::open)
        {
            return skeleton_solver_demo::source_failure{.message = "the window closed while frames were drawn"};
        }
        skeleton_solver_demo::render_frame(host, state);
    }
    return read_frame(host);
}

std::variant<drawn_frame, skeleton_solver_demo::source_failure> draw_frames(std::string const& case_file)
{
    std::variant<skeleton_solver_demo::session, skeleton_solver_demo::source_failure> opened =
        skeleton_solver_demo::open_session(case_file);
    if (std::holds_alternative<skeleton_solver_demo::source_failure>(opened))
    {
        return std::get<skeleton_solver_demo::source_failure>(opened);
    }
    return draw_opened_frames(std::get<skeleton_solver_demo::session>(opened));
}

std::optional<skeleton_solver_demo::source_failure>
find_failed_assertion(drawn_frame const& first, drawn_frame const& again, std::string const& png_file)
{
    bool const is_drawn = std::ranges::adjacent_find(first.pixels, std::ranges::not_equal_to{}) != first.pixels.end();
    if (!is_drawn)
    {
        return skeleton_solver_demo::source_failure{.message = "no frame was drawn: every pixel has one value"};
    }
    if (first.pixels != again.pixels)
    {
        return skeleton_solver_demo::source_failure{.message = "two runs gave different pixels"};
    }
    if (!SDL_SavePNG(first.image.get(), png_file.c_str()))
    {
        return skeleton_solver_demo::source_failure{.message = std::string{"no PNG was written: "} + SDL_GetError()};
    }
    std::error_code problem;
    if (std::filesystem::file_size(png_file, problem) == 0 || problem)
    {
        return skeleton_solver_demo::source_failure{.message = "the PNG file is empty or missing"};
    }
    return std::nullopt;
}

std::optional<skeleton_solver_demo::source_failure>
find_failure(std::variant<drawn_frame, skeleton_solver_demo::source_failure> const& drawn)
{
    if (std::holds_alternative<skeleton_solver_demo::source_failure>(drawn))
    {
        return std::get<skeleton_solver_demo::source_failure>(drawn);
    }
    return std::nullopt;
}

exit_code run_command(std::vector<std::string> const& arguments)
{
    if (arguments.size() != program_name_and_two_paths)
    {
        std::cerr << "usage: skeleton_solver_viewer_check <case file> <png file>\n";
        return exit_code::usage;
    }
    std::variant<drawn_frame, skeleton_solver_demo::source_failure> const first = draw_frames(arguments[1]);
    std::variant<drawn_frame, skeleton_solver_demo::source_failure> const again = draw_frames(arguments[1]);
    std::optional<skeleton_solver_demo::source_failure> failed = find_failure(first);
    if (!failed)
    {
        failed = find_failure(again);
    }
    if (!failed)
    {
        failed = find_failed_assertion(std::get<drawn_frame>(first), std::get<drawn_frame>(again), arguments[2]);
    }
    if (failed)
    {
        std::cerr << "assertion failed: " << failed->message << '\n';
        return exit_code::failed;
    }
    std::cout << "frame check: the window stayed hidden, a frame was drawn, two runs agree, " << arguments[2]
              << " written\n";
    return exit_code::held;
}
}

int main(int argc, char** argv)
{
    std::vector<std::string> const arguments(argv, argv + argc);
    return static_cast<int>(skeleton_solver_tests::run_command(arguments));
}
