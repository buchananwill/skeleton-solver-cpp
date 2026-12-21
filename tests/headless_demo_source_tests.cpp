#include "replay_source.h"
#include "suites.h"
#include "test_registry.h"
#include "unread_case_checks.h"

namespace skeleton_solver_tests
{
void add_headless_demo_source_tests()
{
    add_test("skeleton.headless_demo.source.unread_file",
             [] { detail::check_unread_path(skeleton_solver_demo::read_replay_scene); });
    add_test("skeleton.headless_demo.source.malformed_file",
             [] { detail::check_other_format(skeleton_solver_demo::read_replay_scene); });
}
}
