#include "case_row_checks.h"

#include "case_observation.h"
#include "corpus_path.h"
#include "replay_source.h"
#include "solve_case_list.h"
#include "solver_state.h"
#include "source.h"
#include "source_failure_message.h"
#include "step_driver.h"
#include "step_failure.h"
#include "step_input.h"

#include <skeleton_solver/graph.h>
#include <skeleton_solver/solve_result.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/scene.h>
#include <skeleton_solver_demo/svg.h>
#include <skeleton_solver_oracle/case_record.h>
#include <span>
#include <string>
#include <variant>

namespace skeleton_solver_tests::detail
{
void check_demo_row(listed_case const& listed)
{
    std::string const path = make_corpus_path(listed.record.value);
    std::optional<skeleton_solver_demo::scene> const solved = expect_read(skeleton_solver_demo::read_scene(path));
    std::optional<skeleton_solver_demo::scene> const replayed =
        expect_read(skeleton_solver_demo::read_replay_scene(path));
    if (!solved || !replayed)
    {
        return;
    }
    EXPECT_EQ(skeleton_solver_demo::draw_svg(*solved), skeleton_solver_demo::draw_svg(*replayed));
}

void check_step_limit_row(listed_case const& listed)
{
    std::optional<skeleton_solver_oracle::case_record> const record = read_listed_case(listed);
    if (!record)
    {
        return;
    }
    std::size_t boundaries = 0;
    skeleton_solver::detail::step_observer const observer =
        [&boundaries](skeleton_solver::detail::solver_state const& /*state*/,
                      std::span<skeleton_solver::detail::step_input const> /*inputs*/,
                      std::span<skeleton_solver::detail::step_failure_kind const> /*failures*/) { ++boundaries; };
    skeleton_solver::solve_outcome const outcome = observe_case(record->input, observer);
    ASSERT_TRUE(std::holds_alternative<skeleton_solver::solve_result>(outcome));
    skeleton_solver::graph const& solved = std::get<skeleton_solver::solve_result>(outcome).graph;
    ASSERT_GT(boundaries, std::size_t{0});
    int const limit = skeleton_solver::detail::make_step_limit(solved).value;
    // The first boundary precedes the first step.
    EXPECT_LE((boundaries - 1) * 2, static_cast<std::size_t>(limit)) << "steps";
    EXPECT_LE(solved.interior_edges.size() * 2, static_cast<std::size_t>(limit)) << "interior edges";
}
}
