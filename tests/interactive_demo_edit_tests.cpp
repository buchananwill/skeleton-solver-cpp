#include "interactive_demo_edit_rows.h"
#include "interactive_demo_rows.h"
#include "solve_input_bits.h"
#include "test_registry.h"

#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/winding_policy.h>

#include <gtest/gtest.h>

#include <optional>
#include <skeleton_solver_demo/edit.h>
#include <skeleton_solver_demo/solve_input.h>
#include <utility>
#include <vector>

namespace skeleton_solver_tests::detail
{
void add_edit_table(std::vector<edit_row> const& rows);
void check_edit(edit_row const& row);

void add_edit_rows()
{
    add_edit_table(make_move_rows());
    add_edit_table(make_insert_rows());
    add_edit_table(make_delete_rows());
    add_edit_table(make_hole_rows());
    add_edit_table(make_reverse_rows());
    add_edit_table(make_weight_rows());
    add_edit_table(make_option_rows());
}

void add_edit_table(std::vector<edit_row> const& rows)
{
    for (edit_row const& row : rows)
    {
        add_test("skeleton.interactive_demo.edit." + row.name, [row] { check_edit(row); });
    }
}

skeleton_solver_demo::solve_input make_loops_input(std::vector<skeleton_solver_demo::input_loop> loops)
{
    return {.loops = std::move(loops),
            .perceptual_floor = std::nullopt,
            .noise_floor = std::nullopt,
            .winding = skeleton_solver::winding_policy::normalise};
}

skeleton_solver_demo::input_loop make_weighted_square_loop(std::vector<double> weights)
{
    return {.vertices = {corner_a, corner_b, corner_c, corner_d}, .weights = std::move(weights)};
}

skeleton_solver_demo::solve_input make_square_input(std::vector<double> weights)
{
    return make_loops_input({make_weighted_square_loop(std::move(weights))});
}

skeleton_solver_demo::solve_input
make_square_with_options(std::optional<skeleton_solver::perceptual_floor_length> perceptual,
                         std::optional<skeleton_solver::noise_floor_length> noise,
                         skeleton_solver::winding_policy winding)
{
    return {.loops = {make_weighted_square_loop({})},
            .perceptual_floor = perceptual,
            .noise_floor = noise,
            .winding = winding};
}

void check_edit(edit_row const& row)
{
    std::optional<skeleton_solver_demo::solve_input> const changed =
        skeleton_solver_demo::apply_edit(row.start, row.change);
    if (!row.expected)
    {
        EXPECT_FALSE(changed.has_value());
        return;
    }
    ASSERT_TRUE(changed.has_value());
    EXPECT_TRUE(have_same_input(*changed, *row.expected));
}
}
