#include "sdl_host.h"

#include "panels.h"
#include "viewer_layout.h"
#include "viewer_state.h"

#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>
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
inline constexpr std::string_view window_title = "skeleton viewer";

[[nodiscard]] source_failure make_sdl_failure(std::string_view what);
[[nodiscard]] float get_usable_scale(float reported);
[[nodiscard]] int get_window_extent(float points, float scale, int usable);
[[nodiscard]] std::uint8_t get_channel(element_colour colour, int shift);
[[nodiscard]] std::optional<source_failure> open_window(sdl_host& host);
[[nodiscard]] std::optional<source_failure> open_renderer(sdl_host& host, renderer_choice choice);
[[nodiscard]] std::optional<source_failure> open_imgui(sdl_host& host);
[[nodiscard]] bool is_close_request(SDL_Event const& event, SDL_WindowID window);

source_failure make_sdl_failure(std::string_view what)
{
    return source_failure{.message = std::string{what} + ": " + SDL_GetError()};
}

float get_usable_scale(float reported)
{
    return reported > 0 && std::isfinite(reported) ? reported : 1;
}

int get_window_extent(float points, float scale, int usable)
{
    auto const wanted = static_cast<int>(std::lround(points * scale));
    return usable > 0 ? (std::min)(wanted, usable) : wanted;
}

std::uint8_t get_channel(element_colour colour, int shift)
{
    return static_cast<std::uint8_t>((colour.value >> shift) & 0xffU);
}

std::optional<source_failure> open_window(sdl_host& host)
{
    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        return make_sdl_failure("SDL_Init");
    }
    SDL_DisplayID const display = SDL_GetPrimaryDisplay();
    float const scale = get_usable_scale(SDL_GetDisplayContentScale(display));
    SDL_Rect usable{};
    if (!SDL_GetDisplayUsableBounds(display, &usable))
    {
        usable = SDL_Rect{};
    }
    host.window.reset(SDL_CreateWindow(window_title.data(), get_window_extent(opening_width, scale, usable.w),
                                       get_window_extent(opening_height, scale, usable.h),
                                       SDL_WINDOW_HIDDEN | SDL_WINDOW_HIGH_PIXEL_DENSITY));
    if (host.window == nullptr)
    {
        source_failure failure = make_sdl_failure("SDL_CreateWindow");
        SDL_Quit();
        return failure;
    }
    return std::nullopt;
}

std::optional<source_failure> open_renderer(sdl_host& host, renderer_choice choice)
{
    if (choice == renderer_choice::preferred)
    {
        host.renderer.reset(SDL_CreateRenderer(host.window.get(), nullptr));
    }
    if (host.renderer == nullptr)
    {
        host.renderer.reset(SDL_CreateRenderer(host.window.get(), SDL_SOFTWARE_RENDERER));
    }
    if (host.renderer == nullptr)
    {
        return make_sdl_failure("SDL_CreateRenderer");
    }
    SDL_SetRenderVSync(host.renderer.get(), 1);
    return std::nullopt;
}

std::optional<source_failure> open_imgui(sdl_host& host)
{
    host.imgui.reset(ImGui::CreateContext());
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;
    float const scale = get_usable_scale(SDL_GetWindowDisplayScale(host.window.get()));
    ImGuiStyle& style = ImGui::GetStyle();
    style.ScaleAllSizes(scale);
    style.FontScaleDpi = scale;
    io.Fonts->AddFontDefaultVector();
    if (!ImGui_ImplSDL3_InitForSDLRenderer(host.window.get(), host.renderer.get())
        || !ImGui_ImplSDLRenderer3_Init(host.renderer.get()))
    {
        return source_failure{.message = "Dear ImGui's SDL backends did not start"};
    }
    return std::nullopt;
}

bool is_close_request(SDL_Event const& event, SDL_WindowID window)
{
    bool const is_quit = event.type == SDL_EVENT_QUIT;
    bool const is_window_closed = event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED && event.window.windowID == window;
    return is_quit || is_window_closed;
}
}

void window_shutdown::operator()(SDL_Window* window) const
{
    SDL_DestroyWindow(window);
    SDL_Quit();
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
    SDL_SetRenderDrawColor(host.renderer.get(), detail::get_channel(background_colour, 16),
                           detail::get_channel(background_colour, 8), detail::get_channel(background_colour, 0),
                           SDL_ALPHA_OPAQUE);
    SDL_RenderClear(host.renderer.get());
    ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), host.renderer.get());
}

void present_frame(sdl_host& host)
{
    SDL_RenderPresent(host.renderer.get());
}
}
