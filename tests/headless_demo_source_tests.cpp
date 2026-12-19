#include "corpus_path.h"
#include "replay_source.h"
#include "suites.h"
#include "test_registry.h"

#include <gtest/gtest.h>

#include <skeleton_solver_demo/scene.h>
#include <skeleton_solver_demo/source_failure.h>
#include <string>
#include <variant>

namespace skeleton_solver_tests
{
namespace detail
{
void check_unread_file();
void check_malformed_file();
}

void add_headless_demo_source_tests()
{
    add_test("skeleton.headless_demo.source.unread_file", detail::check_unread_file);
    add_test("skeleton.headless_demo.source.malformed_file", detail::check_malformed_file);
}

namespace detail
{
void check_unread_file()
{
    std::variant<skeleton_solver_demo::scene, skeleton_solver_demo::source_failure> const read =
        skeleton_solver_demo::read_replay_scene("no_such_case.case");
    ASSERT_TRUE(std::holds_alternative<skeleton_solver_demo::source_failure>(read));
    EXPECT_EQ(std::get<skeleton_solver_demo::source_failure>(read).message, "no_such_case.case:0: unreadable_file");
}

// The index is a file that is read and is no case.
void check_malformed_file()
{
    std::string const path = make_corpus_path("index.txt");
    std::variant<skeleton_solver_demo::scene, skeleton_solver_demo::source_failure> const read =
        skeleton_solver_demo::read_replay_scene(path);
    ASSERT_TRUE(std::holds_alternative<skeleton_solver_demo::source_failure>(read));
    EXPECT_EQ(std::get<skeleton_solver_demo::source_failure>(read).message, path + ":1: wrong_format");
}
}
}
