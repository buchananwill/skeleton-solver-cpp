#include "layout_checks.h"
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
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver_demo::case_list;
using skeleton_solver_demo::make_viewer_state;
using skeleton_solver_demo::open_host;
using skeleton_solver_demo::open_session;
using skeleton_solver_demo::opening_kind;
using skeleton_solver_demo::poll_events;
using skeleton_solver_demo::render_frame;
using skeleton_solver_demo::renderer_choice;
using skeleton_solver_demo::run_frame;
using skeleton_solver_demo::sdl_host;
using skeleton_solver_demo::session;
using skeleton_solver_demo::source_failure;
using skeleton_solver_demo::viewer_state;
using skeleton_solver_demo::window_status;

enum class exit_code { held = 0, failed = 1, usage = 2 };

struct surface_shutdown
{
    void operator()(SDL_Surface* surface) const;
};

using frame_pixels = std::vector<std::uint32_t>; // 0xAARRGGBB of each, row by row
using frame_result = std::variant<frame_pixels, source_failure>;

// Dear ImGui lays its first windows out over the frames after they appear, so the pixels are read after several.
inline constexpr int frames_before_read = 4;
inline constexpr std::size_t program_name_and_two_paths = 3;

[[nodiscard]] frame_result draw_frames(std::string const& case_file, std::string const& png_file);
[[nodiscard]] frame_result draw_opened_frames(session const& opened, std::string const& png_file);
[[nodiscard]] frame_result read_frame(sdl_host& host, std::string const& png_file);
[[nodiscard]] frame_result read_pixels(SDL_Surface& image);
[[nodiscard]] bool is_hidden(sdl_host const& host);
[[nodiscard]] bool has_two_values(frame_pixels const& pixels);
[[nodiscard]] std::string make_second_png_file(std::string const& png_file);
[[nodiscard]] std::optional<source_failure> find_failed_hidden_frames(sdl_host& host, viewer_state& state);
[[nodiscard]] std::optional<source_failure> find_failed_show(sdl_host& host, viewer_state& state);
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

bool has_two_values(frame_pixels const& pixels)
{
    return std::ranges::adjacent_find(pixels, std::ranges::not_equal_to{}) != pixels.end();
}

std::string make_second_png_file(std::string const& png_file)
{
    return std::filesystem::path{png_file}.replace_extension(".again.png").string();
}

frame_result read_pixels(SDL_Surface& image)
{
    frame_pixels pixels;
    for (int row = 0; row < image.h; ++row)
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
            pixels.push_back((static_cast<std::uint32_t>(alpha) << 24U) | (static_cast<std::uint32_t>(red) << 16U)
                             | (static_cast<std::uint32_t>(green) << 8U) | static_cast<std::uint32_t>(blue));
        }
    }
    return pixels;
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

std::optional<source_failure> find_failed_hidden_frames(sdl_host& host, viewer_state& state)
{
    if (!is_hidden(host))
    {
        return source_failure{.message = "the window was shown as the host opened"};
    }
    for (int frame = 0; frame < frames_before_read; ++frame)
    {
        if (poll_events(host) != window_status::open)
        {
            return source_failure{.message = "the window closed while frames were drawn"};
        }
        render_frame(host, state);
    }
    if (!is_hidden(host))
    {
        return source_failure{.message = "the window was shown before a frame was presented"};
    }
    return std::nullopt;
}

std::optional<source_failure> find_failed_show(sdl_host& host, viewer_state& state)
{
    if (run_frame(host, state) != window_status::open)
    {
        return source_failure{.message = "the window closed during its first presented frame"};
    }
    static_cast<void>(poll_events(host)); // lets the window's shown event arrive
    if (is_hidden(host))
    {
        return source_failure{.message = "the window stayed hidden after its first presented frame"};
    }
    return std::nullopt;
}

frame_result draw_opened_frames(session const& opened, std::string const& png_file)
{
    viewer_state state = make_viewer_state(opened, opening_kind::opened_case, case_list{});
    std::variant<sdl_host, source_failure> opening = open_host(renderer_choice::software);
    if (std::holds_alternative<source_failure>(opening))
    {
        return std::get<source_failure>(opening);
    }
    sdl_host& host = std::get<sdl_host>(opening);
    if (std::optional<source_failure> failed = find_failed_hidden_frames(host, state))
    {
        return *failed;
    }
    frame_result drawn = read_frame(host, png_file);
    if (std::optional<source_failure> failed = find_failed_show(host, state))
    {
        return *failed;
    }
    return drawn;
}

frame_result draw_frames(std::string const& case_file, std::string const& png_file)
{
    std::variant<session, source_failure> opened = open_session(case_file);
    if (std::holds_alternative<source_failure>(opened))
    {
        return std::get<source_failure>(opened);
    }
    return draw_opened_frames(std::get<session>(opened), png_file);
}

std::optional<source_failure> find_failed_assertion(std::vector<std::string> const& arguments)
{
    if (std::optional<source_failure> failed = find_failed_layout_row())
    {
        return failed;
    }
    frame_result const first = draw_frames(arguments[1], arguments[2]);
    if (std::holds_alternative<source_failure>(first))
    {
        return std::get<source_failure>(first);
    }
    frame_result const again = draw_frames(arguments[1], make_second_png_file(arguments[2]));
    if (std::holds_alternative<source_failure>(again))
    {
        return std::get<source_failure>(again);
    }
    if (!has_two_values(std::get<frame_pixels>(first)))
    {
        return source_failure{.message = "no frame was drawn: every pixel has one value"};
    }
    if (std::get<frame_pixels>(first) != std::get<frame_pixels>(again))
    {
        return source_failure{.message = "two runs gave different pixels"};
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
    if (std::optional<source_failure> failed = find_failed_assertion(arguments))
    {
        std::cerr << "assertion failed: " << failed->message << '\n';
        return exit_code::failed;
    }
    std::cout << "frame check: the layout holds, the window stayed hidden until its first presented frame, a frame was "
                 "drawn, two runs agree, "
              << arguments[2] << " written\n";
    return exit_code::held;
}
}

int main(int argc, char** argv)
{
    std::vector<std::string> const arguments(argv, argv + argc);
    return static_cast<int>(skeleton_solver_tests::detail::run_command(arguments));
}
