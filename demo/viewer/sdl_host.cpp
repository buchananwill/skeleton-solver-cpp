#include "sdl_host.h"

#include "panels.h"
#include "viewer_layout.h"
#include "viewer_state.h"

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_pixels.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_video.h>
#include <cstdint>
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlrenderer3.h>
#include <memory>
#include <optional>
#include <skeleton_solver_demo/element_colour.h>
#include <skeleton_solver_demo/page_colour.h>
#include <skeleton_solver_demo/source_failure.h>
#include <string>
#include <string_view>
#include <variant>

namespace skeleton_solver_demo
{
namespace detail
{
[[nodiscard]] source_failure make_sdl_failure(std::string_view what);
[[nodiscard]] std::uint8_t get_red(element_colour colour);
[[nodiscard]] std::uint8_t get_green(element_colour colour);
[[nodiscard]] std::uint8_t get_blue(element_colour colour);
[[nodiscard]] bool has_vsync(SDL_Renderer& renderer);
[[nodiscard]] bool is_close_request(SDL_Event const& event, SDL_WindowID window);
[[nodiscard]] window_visibility get_visibility(sdl_host const& host);
[[nodiscard]] std::optional<source_failure> open_window(sdl_host& host);
[[nodiscard]] std::optional<source_failure> open_renderer(sdl_host& host, renderer_choice choice);
[[nodiscard]] std::optional<source_failure> open_imgui(sdl_host& host);
void end_sdl();
void open_preferred_renderer(sdl_host& host);
void open_software_renderer(sdl_host& host);

source_failure make_sdl_failure(std::string_view what)
{
    return source_failure{.message = std::string{what} + ": " + SDL_GetError()};
}

std::uint8_t get_red(element_colour colour)
{
    return static_cast<std::uint8_t>((colour.value >> 16U) & 0xffU);
}

std::uint8_t get_green(element_colour colour)
{
    return static_cast<std::uint8_t>((colour.value >> 8U) & 0xffU);
}

std::uint8_t get_blue(element_colour colour)
{
    return static_cast<std::uint8_t>(colour.value & 0xffU);
}

bool has_vsync(SDL_Renderer& renderer)
{
    return SDL_SetRenderVSync(&renderer, 1);
}

bool is_close_request(SDL_Event const& event, SDL_WindowID window)
{
    bool const is_quit = event.type == SDL_EVENT_QUIT;
    bool const is_window_closed = event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED && event.window.windowID == window;
    return is_quit || is_window_closed;
}

window_visibility get_visibility(sdl_host const& host)
{
    bool const is_hidden = (SDL_GetWindowFlags(host.window.get()) & SDL_WINDOW_HIDDEN) != 0;
    return is_hidden ? window_visibility::hidden : window_visibility::shown;
}

// The one place SDL_Init's pair is called: the window's deleter ends SDL with its window, and open_window where no
// window came.
void end_sdl()
{
    SDL_Quit();
}

std::optional<source_failure> open_window(sdl_host& host)
{
    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        return make_sdl_failure("SDL_Init");
    }
    SDL_DisplayID const display = SDL_GetPrimaryDisplay();
    display_scale const scale = get_usable_scale(SDL_GetDisplayContentScale(display));
    SDL_Rect bounds{};
    bool const has_bounds = SDL_GetDisplayUsableBounds(display, &bounds);
    host.window.reset(SDL_CreateWindow(
        viewer_title.data(), get_window_extent(opening_width, scale, usable_pixels{has_bounds ? bounds.w : 0}),
        get_window_extent(opening_height, scale, usable_pixels{has_bounds ? bounds.h : 0}),
        SDL_WINDOW_HIDDEN | SDL_WINDOW_HIGH_PIXEL_DENSITY));
    if (host.window == nullptr)
    {
        source_failure failure = make_sdl_failure("SDL_CreateWindow");
        end_sdl();
        return failure;
    }
    return std::nullopt;
}

void open_preferred_renderer(sdl_host& host)
{
    host.renderer.reset(SDL_CreateRenderer(host.window.get(), nullptr));
    if (host.renderer != nullptr && !has_vsync(*host.renderer))
    {
        host.renderer.reset();
    }
}

void open_software_renderer(sdl_host& host)
{
    host.renderer.reset(SDL_CreateRenderer(host.window.get(), SDL_SOFTWARE_RENDERER));
    if (host.renderer != nullptr)
    {
        // The software renderer is the check's and the last resort, so it draws without sync before it draws nothing.
        static_cast<void>(has_vsync(*host.renderer));
    }
}

std::optional<source_failure> open_renderer(sdl_host& host, renderer_choice choice)
{
    if (choice == renderer_choice::preferred)
    {
        open_preferred_renderer(host);
    }
    if (host.renderer == nullptr)
    {
        open_software_renderer(host);
    }
    if (host.renderer == nullptr)
    {
        return make_sdl_failure("SDL_CreateRenderer");
    }
    return std::nullopt;
}

std::optional<source_failure> open_imgui(sdl_host& host)
{
    host.imgui.reset(ImGui::CreateContext());
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;
    display_scale const scale = get_usable_scale(SDL_GetWindowDisplayScale(host.window.get()));
    ImGuiStyle& style = ImGui::GetStyle();
    style.ScaleAllSizes(scale.value);
    style.FontScaleDpi = scale.value;
    io.Fonts->AddFontDefaultVector();
    if (!ImGui_ImplSDL3_InitForSDLRenderer(host.window.get(), host.renderer.get())
        || !ImGui_ImplSDLRenderer3_Init(host.renderer.get()))
    {
        return source_failure{.message = "Dear ImGui's SDL backends did not start"};
    }
    return std::nullopt;
}
}

void window_shutdown::operator()(SDL_Window* window) const
{
    SDL_DestroyWindow(window);
    detail::end_sdl();
}

void renderer_shutdown::operator()(SDL_Renderer* renderer) const
{
    SDL_DestroyRenderer(renderer);
}

void imgui_shutdown::operator()(ImGuiContext* context) const
{
    ImGui::SetCurrentContext(context);
    ImGuiIO const& io = ImGui::GetIO();
    if (io.BackendRendererUserData != nullptr)
    {
        ImGui_ImplSDLRenderer3_Shutdown();
    }
    if (io.BackendPlatformUserData != nullptr)
    {
        ImGui_ImplSDL3_Shutdown();
    }
    ImGui::DestroyContext(context);
}

std::variant<sdl_host, source_failure> open_host(renderer_choice choice)
{
    sdl_host host;
    if (std::optional<source_failure> failure = detail::open_window(host))
    {
        return *failure;
    }
    if (std::optional<source_failure> failure = detail::open_renderer(host, choice))
    {
        return *failure;
    }
    if (std::optional<source_failure> failure = detail::open_imgui(host))
    {
        return *failure;
    }
    return host;
}

window_status poll_events(sdl_host& host)
{
    SDL_WindowID const window = SDL_GetWindowID(host.window.get());
    window_status status = window_status::open;
    SDL_Event event{};
    while (SDL_PollEvent(&event))
    {
        ImGui_ImplSDL3_ProcessEvent(&event);
        if (detail::is_close_request(event, window))
        {
            status = window_status::closed;
        }
    }
    return status;
}

void render_frame(sdl_host& host, viewer_state& state)
{
    ImGui::SetCurrentContext(host.imgui.get());
    ImGui_ImplSDLRenderer3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
    detail::draw_viewer(state);
    ImGui::Render();
    ImVec2 const framebuffer_scale = ImGui::GetIO().DisplayFramebufferScale;
    SDL_SetRenderScale(host.renderer.get(), framebuffer_scale.x, framebuffer_scale.y);
    SDL_SetRenderDrawColor(host.renderer.get(), detail::get_red(background_colour),
                           detail::get_green(background_colour), detail::get_blue(background_colour), SDL_ALPHA_OPAQUE);
    SDL_RenderClear(host.renderer.get());
    ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), host.renderer.get());
}

void present_frame(sdl_host& host)
{
    SDL_RenderPresent(host.renderer.get());
    ++host.presented_frames.value;
}

bool should_show_window(frame_count presented, window_visibility visibility)
{
    return presented.value > 0 && visibility == window_visibility::hidden;
}

window_status run_frame(sdl_host& host, viewer_state& state)
{
    if (poll_events(host) == window_status::closed)
    {
        return window_status::closed;
    }
    render_frame(host, state);
    present_frame(host);
    if (should_show_window(host.presented_frames, detail::get_visibility(host)))
    {
        SDL_ShowWindow(host.window.get());
    }
    return window_status::open;
}
}
