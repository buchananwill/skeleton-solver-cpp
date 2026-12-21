#include "demo_scenes.h"
#include "suites.h"
#include "test_registry.h"

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <skeleton_solver_demo/element_class.h>
#include <skeleton_solver_demo/element_colour.h>
#include <skeleton_solver_demo/scene.h>
#include <skeleton_solver_demo/svg.h>
#include <string>
#include <string_view>
#include <utility>

namespace skeleton_solver_tests
{
namespace detail
{
using skeleton_solver_demo::element_class;
using skeleton_solver_demo::region_ground;

void check_class_colours();
void check_region_colours();
void check_style_sheet();
void check_page_background();
// The page's style sheet, from `<style>` to `</style>` and its line end, or nothing where the page has none.
[[nodiscard]] std::string read_style_sheet(std::string_view picture);
[[nodiscard]] std::string draw_square_picture();

inline constexpr std::array<std::pair<element_class, std::uint32_t>, 10> class_colours{{
    {element_class::outline, 0x222222U},
    {element_class::hole, 0x8b4513U},
    {element_class::vertex, 0x222222U},
    {element_class::skeleton, 0x1f6febU},
    {element_class::newly_targeted, 0xd100b1U},
    {element_class::culled, 0x999999U},
    {element_class::open, 0xe69500U},
    {element_class::unresolved, 0xd11515U},
    {element_class::mark, 0xd11515U},
    {element_class::failed, 0xffddddU},
}};

inline constexpr std::string_view expected_style_sheet = R"(<style>
line{stroke-linecap:round}
text{font:12px monospace;fill:#222222}
.outline{stroke:#222222}
.hole{stroke:#8b4513}
.vertex{fill:#222222}
.skeleton{stroke:#1f6feb}
.new{stroke:#d100b1}
.culled{stroke:#999999}
.open{stroke:#e69500}
.unresolved{stroke:#d11515}
.mark{fill:none;stroke:#d11515}
.failed{fill:#ffdddd}
path.outline{fill:#f0f0f0;stroke:none}
.failed~path.outline{fill:#f0d0d0}
.large line{stroke-width:24}
.large .new{stroke-width:70}
.large .culled{stroke-dasharray:120 90}
.large .mark{stroke-width:40}
.step line{stroke-width:50}
.step .new{stroke-width:140}
.step .culled{stroke-dasharray:240 180}
.step .mark{stroke-width:80}
.key line{stroke-width:2}
.key .new{stroke-width:5}
.key .culled{stroke-dasharray:6 4}
.key .mark{stroke-width:2}
</style>
)";
}

void add_headless_demo_look_tests()
{
    add_test("skeleton.headless_demo.colour.classes", detail::check_class_colours);
    add_test("skeleton.headless_demo.colour.regions", detail::check_region_colours);
    add_test("skeleton.headless_demo.style.sheet", detail::check_style_sheet);
    add_test("skeleton.headless_demo.page.background", detail::check_page_background);
}

namespace detail
{
void check_class_colours()
{
    ASSERT_EQ(class_colours.size(), static_cast<std::size_t>(skeleton_solver_demo::element_class_count));
    for (auto const& [drawn_as, expected] : class_colours)
    {
        EXPECT_EQ(skeleton_solver_demo::get_colour(drawn_as).value, expected) << skeleton_solver_demo::spell(drawn_as);
    }
}

void check_region_colours()
{
    EXPECT_EQ(skeleton_solver_demo::get_region_colour(region_ground::plain).value, 0xf0f0f0U);
    EXPECT_EQ(skeleton_solver_demo::get_region_colour(region_ground::failed).value, 0xf0d0d0U);
}

void check_style_sheet()
{
    std::string const picture = draw_square_picture();
    EXPECT_EQ(read_style_sheet(picture), std::string{expected_style_sheet});
}

void check_page_background()
{
    std::string const picture = draw_square_picture();
    std::size_t const sheet_end = picture.find("</style>\n");
    std::size_t const background = picture.find(R"(<rect fill="#ffffff" x="0" y="0" width="1280" height=")");
    ASSERT_NE(sheet_end, std::string::npos);
    ASSERT_NE(background, std::string::npos);
    EXPECT_LT(sheet_end, background) << "the background must follow the style sheet and precede what it paints over";
    EXPECT_NE(picture.find(R"(<rect fill="none" stroke="#cccccc" x="0" y="0" width="640" height="640"/>)"),
              std::string::npos);
}

std::string draw_square_picture()
{
    skeleton_solver_demo::scene const drawn = make_square_scene();
    return skeleton_solver_demo::draw_svg(drawn);
}

std::string read_style_sheet(std::string_view picture)
{
    constexpr std::string_view end = "</style>\n";
    std::size_t const start = picture.find("<style>\n");
    std::size_t const stop = picture.find(end);
    if (start == std::string_view::npos || stop == std::string_view::npos)
    {
        return {};
    }
    return std::string{picture.substr(start, stop + end.size() - start)};
}
}
}
