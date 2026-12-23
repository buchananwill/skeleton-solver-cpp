#include "frame_reading.h"

#include "frame_image.h"
#include "sdl_host.h"

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_surface.h>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <skeleton_solver_demo/source_failure.h>
#include <string>
#include <system_error>

namespace skeleton_solver_tests::detail
{
using skeleton_solver_demo::sdl_host;
using skeleton_solver_demo::source_failure;

struct surface_shutdown
{
    void operator()(SDL_Surface* surface) const;
};

[[nodiscard]] frame_result read_pixels(SDL_Surface& image);
[[nodiscard]] std::optional<source_failure> append_row(SDL_Surface& image, int row, frame_image& frame);
[[nodiscard]] std::optional<source_failure> find_unwritten_png(SDL_Surface& image, std::string const& png_file);

void surface_shutdown::operator()(SDL_Surface* surface) const
{
    SDL_DestroySurface(surface);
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
}
