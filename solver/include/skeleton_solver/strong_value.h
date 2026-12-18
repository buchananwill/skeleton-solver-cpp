#pragma once

#include <concepts>
#include <utility>

namespace skeleton_solver
{
template <typename Tag, typename Value>
struct strong_value
{
    Value value{};

    strong_value() = default;
    explicit constexpr strong_value(Value initial) : value(std::move(initial)) {}
    // A host compiles this header with its own flags, so no floating-point comparison is declared here.
    friend bool operator==(strong_value const&, strong_value const&)
        requires(!std::floating_point<Value>)
    = default; // no ordering, no arithmetic
};
}
