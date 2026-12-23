// Faults that must publish no report (foundation decision 35): each is a suite, and the gate selects what a preset's
// flags make a fault of.
#include "test_registry.h"

#include <gtest/gtest.h>

#include <climits>
#include <cstdlib>
#include <vector>

void overflow_the_heap();
void add_fault_rows();

void overflow_the_heap()
{
    std::vector<int> const values(4);
    int const volatile past = 4;
    [[maybe_unused]] int const volatile read = values.data()[past];
}

void add_fault_rows()
{
    using skeleton_solver_tests::add_test;
    add_test("skeleton.planted_control.passes", [] {});
    add_test("skeleton.planted_access.violation", [] {
        int* volatile nowhere = nullptr;
        *nowhere = 1;
    });
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
    add_test("skeleton.planted_throw.thrown", [] { throw 1; });
#endif
    add_test("skeleton.planted_heap.overflow", [] { overflow_the_heap(); });
    add_test("skeleton.planted_signed.overflow", [] {
        int const volatile largest = INT_MAX;
        [[maybe_unused]] int const volatile sum = largest + 1;
    });
    add_test("skeleton.planted_at_exit.fault", [] { EXPECT_EQ(std::atexit(overflow_the_heap), 0); });
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    add_fault_rows();
    return RUN_ALL_TESTS();
}
