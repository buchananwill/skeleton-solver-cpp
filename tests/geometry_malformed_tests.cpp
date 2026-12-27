#include "geometry_rows.h"
#include "geometry_scenes.h"
#include "geometry_shape_rows.h"
#include "test_registry.h"

#include <skeleton_solver/geometry_error.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/node_offsets.h>
#include <skeleton_solver/solve_result.h>

#include <string>
#include <utility>

namespace skeleton_solver_tests::detail
{
void add_malformed_row(shape_check_row const& row);

void add_malformed_rows()
{
    for (auto const& rows : {make_exterior_shape_rows(), make_interior_shape_rows(), make_non_finite_shape_rows()})
    {
        for (auto const& row : rows)
        {
            add_malformed_row(row);
        }
    }
}

// Every entry refuses the graph before it reads it, which the sanitisers hold it to.
void add_malformed_row(shape_check_row const& row)
{
    add_test("skeleton.geometry.malformed." + std::string{row.name}, [row] {
        skeleton_solver::graph scene = row.scene;
        row.corrupt(scene);
        skeleton_solver::solve_result const solved = make_result(std::move(scene), completeness::complete);
        expect_geometry_outcome(read_error(skeleton_solver::compute_node_offsets(solved)),
                                skeleton_solver::geometry_error_kind::malformed_result);
        expect_geometry_outcome(read_error(skeleton_solver::compute_max_offset(solved)),
                                skeleton_solver::geometry_error_kind::malformed_result);
    });
}
}
