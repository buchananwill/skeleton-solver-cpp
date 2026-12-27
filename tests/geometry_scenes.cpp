#include "geometry_scenes.h"

#include "exterior_graph.h"
#include "solve_stages_checks.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/geometry_error.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/normalisation.h>
#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/vector2.h>

#include <gtest/gtest.h>

#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace skeleton_solver_tests::detail
{
using skeleton_solver::geometry_error;
using skeleton_solver::geometry_error_kind;
using skeleton_solver::graph;
using skeleton_solver::loop;
using skeleton_solver::vector2;

graph make_exterior_square_graph()
{
    return skeleton_solver::detail::make_exterior_graph(make_square_boundary());
}

graph make_exterior_holed_graph()
{
    return skeleton_solver::detail::make_exterior_graph(make_holed_boundary());
}

graph make_square_with_loop_table(std::vector<loop> table)
{
    graph scene = make_exterior_square_graph();
    scene.loops = std::move(table);
    return scene;
}

graph make_one_loop_graph(std::vector<vector2> vertices)
{
    auto const count = static_cast<int>(vertices.size());
    return skeleton_solver::detail::make_exterior_graph(
        make_boundary(std::move(vertices), {loop{.start = skeleton_solver::exterior_id{0}, .count = count}}));
}

skeleton_solver::solve_result make_result(graph solved, completeness state)
{
    return skeleton_solver::solve_result{.graph = std::move(solved),
                                         .diagnostics = {},
                                         .loop_maps = {},
                                         .normalisation = skeleton_solver::normalisation{},
                                         .complete = state == completeness::complete};
}

std::string_view get_expected_sentence(geometry_error_kind kind)
{
    switch (kind)
    {
    case geometry_error_kind::incomplete_result:
        return "The result is not complete, so geometry does not read it.";
    case geometry_error_kind::invalid_offset:
        return "The offset or depth is not a number of at least zero.";
    case geometry_error_kind::invalid_min_edge_length:
        return "The minimum edge length is not a finite number of at least zero.";
    case geometry_error_kind::invalid_mitre_tolerance:
        return "The mitre tolerance is not a number from zero to pi.";
    case geometry_error_kind::untraceable_face:
        return "A face of the skeleton could not be traced to a closed boundary.";
    case geometry_error_kind::malformed_result:
        return "The result holds an index, a count or a number that is out of range for its graph.";
    case geometry_error_kind::unsupported_floating_point_environment:
        return "The floating-point environment is not supported.";
    }
    return "";
}

void expect_geometry_outcome(std::optional<geometry_error> const& actual, std::optional<geometry_error_kind> expected)
{
    if (!expected)
    {
        EXPECT_FALSE(actual.has_value()) << "an error where none was expected";
        return;
    }
    if (!actual)
    {
        ADD_FAILURE() << "no error where kind " << static_cast<int>(*expected) << " was expected";
        return;
    }
    EXPECT_EQ(static_cast<int>(actual->kind), static_cast<int>(*expected));
    EXPECT_EQ(actual->detail, std::string{get_expected_sentence(*expected)});
}
}
