#include "suites.h"
#include "test_registry.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>

#include <gtest/gtest.h>

#include <optional>
#include <skeleton_solver_demo/edge_class.h>
#include <skeleton_solver_demo/element_class.h>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace skeleton_solver_tests
{
namespace detail
{
using skeleton_solver_demo::shown_moment;

enum class culling { live, culled };

struct classify_row
{
    std::string name;
    skeleton_solver::edge shown;
    skeleton_solver::interior_edge record;
    shown_moment moment{};
    std::string_view expected; // the class's spelling, or `none`
};

void check_untargeted();
void check_culled();
void check_targeted();
void check_invalid_id();
[[nodiscard]] skeleton_solver::edge make_shown(std::optional<int> target);
[[nodiscard]] skeleton_solver::interior_edge make_record(int id, culling state);
[[nodiscard]] std::string describe(std::optional<skeleton_solver_demo::element_class> drawn_as);
void check_rows(std::vector<classify_row> const& rows, skeleton_solver_demo::previous_edges before);
}

void add_headless_demo_class_tests()
{
    add_test("skeleton.headless_demo.edge_class.untargeted", detail::check_untargeted);
    add_test("skeleton.headless_demo.edge_class.culled", detail::check_culled);
    add_test("skeleton.headless_demo.edge_class.targeted", detail::check_targeted);
    add_test("skeleton.headless_demo.edge_class.invalid_id", detail::check_invalid_id);
}

namespace detail
{
// The step before has two edges: 0 reaches node 5 and 1 reaches no node.
void check_untargeted()
{
    std::vector<skeleton_solver::edge> const before{make_shown(5), make_shown(std::nullopt)};
    check_rows(
        {
            {.name = "culled, step",
             .shown = make_shown(std::nullopt),
             .record = make_record(0, culling::culled),
             .moment = shown_moment::step,
             .expected = "none"},
            {.name = "culled, result",
             .shown = make_shown(std::nullopt),
             .record = make_record(0, culling::culled),
             .moment = shown_moment::result,
             .expected = "none"},
            {.name = "live, step",
             .shown = make_shown(std::nullopt),
             .record = make_record(0, culling::live),
             .moment = shown_moment::step,
             .expected = "open"},
            {.name = "live, result",
             .shown = make_shown(std::nullopt),
             .record = make_record(0, culling::live),
             .moment = shown_moment::result,
             .expected = "unresolved"},
        },
        std::span{before});
}

void check_culled()
{
    std::vector<skeleton_solver::edge> const before{make_shown(5), make_shown(std::nullopt)};
    check_rows(
        {
            {.name = "culled, step",
             .shown = make_shown(5),
             .record = make_record(0, culling::culled),
             .moment = shown_moment::step,
             .expected = "culled"},
            {.name = "culled, result",
             .shown = make_shown(5),
             .record = make_record(0, culling::culled),
             .moment = shown_moment::result,
             .expected = "culled"},
            {.name = "culled, of a new target",
             .shown = make_shown(7),
             .record = make_record(0, culling::culled),
             .moment = shown_moment::step,
             .expected = "culled"},
            {.name = "culled, beyond the step before",
             .shown = make_shown(7),
             .record = make_record(2, culling::culled),
             .moment = shown_moment::step,
             .expected = "culled"},
        },
        std::span{before});
}

void check_targeted()
{
    std::vector<skeleton_solver::edge> const before{make_shown(5), make_shown(std::nullopt)};
    std::vector<classify_row> const rows{
        {.name = "same target",
         .shown = make_shown(5),
         .record = make_record(0, culling::live),
         .moment = shown_moment::step,
         .expected = "skeleton"},
        {.name = "other target",
         .shown = make_shown(7),
         .record = make_record(0, culling::live),
         .moment = shown_moment::step,
         .expected = "new"},
        {.name = "target the step before lacked",
         .shown = make_shown(5),
         .record = make_record(1, culling::live),
         .moment = shown_moment::step,
         .expected = "new"},
        {.name = "same target, result",
         .shown = make_shown(5),
         .record = make_record(0, culling::live),
         .moment = shown_moment::result,
         .expected = "skeleton"},
    };
    check_rows(rows, std::span{before});
    check_rows({{.name = "no step before",
                 .shown = make_shown(5),
                 .record = make_record(0, culling::live),
                 .moment = shown_moment::step,
                 .expected = "skeleton"},
                {.name = "no step before, result",
                 .shown = make_shown(7),
                 .record = make_record(1, culling::live),
                 .moment = shown_moment::result,
                 .expected = "skeleton"}},
               std::nullopt);
}

void check_invalid_id()
{
    std::vector<skeleton_solver::edge> const before{make_shown(5), make_shown(std::nullopt)};
    check_rows(
        {
            {.name = "id of the count",
             .shown = make_shown(5),
             .record = make_record(2, culling::live),
             .moment = shown_moment::step,
             .expected = "new"},
            {.name = "id beyond the count",
             .shown = make_shown(5),
             .record = make_record(99, culling::live),
             .moment = shown_moment::step,
             .expected = "new"},
            {.name = "negative id",
             .shown = make_shown(5),
             .record = make_record(-1, culling::live),
             .moment = shown_moment::step,
             .expected = "new"},
        },
        std::span{before});
    check_rows({{.name = "negative id, no step before",
                 .shown = make_shown(5),
                 .record = make_record(-1, culling::live),
                 .moment = shown_moment::step,
                 .expected = "skeleton"}},
               std::nullopt);
}

skeleton_solver::edge make_shown(std::optional<int> target)
{
    return skeleton_solver::edge{
        .source = skeleton_solver::node_id{0},
        .target = target ? std::optional{skeleton_solver::node_id{*target}} : std::nullopt,
        .basis = {},
    };
}

skeleton_solver::interior_edge make_record(int id, culling state)
{
    return skeleton_solver::interior_edge{.edge_id = skeleton_solver::edge_id{id},
                                          .clockwise_parent = {},
                                          .widdershins_parent = {},
                                          .length = {},
                                          .max_offset = std::nullopt,
                                          .culled = state == culling::culled};
}

std::string describe(std::optional<skeleton_solver_demo::element_class> drawn_as)
{
    return drawn_as ? std::string{skeleton_solver_demo::spell(*drawn_as)} : "none";
}

void check_rows(std::vector<classify_row> const& rows, skeleton_solver_demo::previous_edges before)
{
    for (auto const& row : rows)
    {
        SCOPED_TRACE(row.name);
        EXPECT_EQ(describe(skeleton_solver_demo::classify_interior_edge(row.shown, row.record, before, row.moment)),
                  std::string{row.expected});
    }
}
}
}
