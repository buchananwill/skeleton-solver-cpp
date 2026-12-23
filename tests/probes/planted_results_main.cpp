// Every way a run can fail to hold (foundation decisions 22, 29, 30 and 39), one suite each.
#include "environment_listener.h"
#include "fp_control_register.h"
#include "test_registry.h"

#include <gtest/gtest.h>

#include <cfenv>
#include <chrono>
#include <cstdlib>
#include <thread>

void add_outcome_rows();
void add_leak_rows();
void add_manifest_rows();

void add_outcome_rows()
{
    using skeleton_solver_tests::add_test;
    add_test("skeleton.planted_green.passes", [] {});
    add_test("skeleton.planted_green.known", [] { ADD_FAILURE() << "a known red"; });
    add_test("skeleton.planted_red.unmarked", [] { ADD_FAILURE() << "planted"; });
    add_test("skeleton.planted_skip.passes", [] {});
    add_test("skeleton.planted_skip.skipped", [] { GTEST_SKIP(); });
    add_test("skeleton.planted_marked.passes_anyway", [] {});
    add_test("skeleton.planted_exit.leaves", [] { std::exit(0); });
    add_test("skeleton.planted_quick_exit.leaves", [] { std::_Exit(0); });
    add_test("skeleton.planted_fatal.survives", [] {});
    add_test("skeleton.planted_fatal.aborts", [] { std::abort(); });
}

// What the manifest, the issue notes and the runner's limit must each refuse.
void add_manifest_rows()
{
    using skeleton_solver_tests::add_test;
    add_test("skeleton.planted_green.unlisted", [] {});
    add_test("skeleton.planted_disabled.passes", [] {});
    add_test("skeleton.planted_disabled.DISABLED_off", [] {});
    add_test("skeleton.planted_note.missing", [] { ADD_FAILURE() << "a known red"; });
    add_test("skeleton.planted_note.unnamed", [] { ADD_FAILURE() << "a known red"; });
    add_test("skeleton.planted_timeout.hangs", [] { std::this_thread::sleep_for(std::chrono::minutes(10)); });
}

// Registration order is run order: each culprit is followed by a test that must pass.
void add_leak_rows()
{
    using skeleton_solver_tests::add_test;
    add_test("skeleton.planted_leak.a_rounding", [] { EXPECT_EQ(std::fesetround(FE_UPWARD), 0); });
    add_test("skeleton.planted_leak.b_after", [] {});
    add_test("skeleton.planted_leak.c_flushing",
             [] { EXPECT_TRUE(skeleton_solver_tests::set_control_bits(skeleton_solver_tests::flush_results_bit)); });
    add_test("skeleton.planted_leak.d_after", [] {});
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    skeleton_solver_tests::add_fp_environment_listener();
    add_outcome_rows();
    add_leak_rows();
    add_manifest_rows();
    return RUN_ALL_TESTS();
}
