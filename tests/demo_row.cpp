#include "demo_row.h"

#include "corpus_path.h"
#include "replay_source.h"
#include "solve_case_list.h"
#include "source.h"
#include "source_failure_message.h"
#include "test_registry.h"

#include <gtest/gtest.h>

#include <optional>
#include <skeleton_solver_demo/scene.h>
#include <skeleton_solver_demo/svg.h>
#include <string>
#include <string_view>

namespace skeleton_solver_tests::detail
{
void check_demo_row(listed_case const& listed);

void add_demo_row(std::string_view name, listed_case const& listed)
{
    add_test(name, [listed] { check_demo_row(listed); });
}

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
}
