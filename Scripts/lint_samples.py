"""What lint owns (lint decision 58): the samples `lint_proof` proves it by.

Each entry names a rule's serial or a defect class, the check that owns it, a sample that must fire that check by name
and, where given, a sample that lint must say nothing about. A check or text rule without an entry is not owned.
`LEFT_TO_REVIEW` names the rules that lint owns in part.
"""

from __future__ import annotations

from collections.abc import Iterator
from dataclasses import KW_ONLY, dataclass

import hosts
from lint_files import GUARD, GUARD_END, UNITY_PROBE, VENDORED
from lint_waivers import Waiver
from toolchain_layout import X64_TARGET

SOURCE_PATH = "solver/src/sample.cpp"
HEADER_PATH = "solver/src/sample.h"
PUBLIC_HEADER_PATH = "solver/include/skeleton_solver/sample.h"
TEST_PATH = "tests/sample.cpp"
FRAMEWORK_PATH = "tests/sample_tests.cpp"
COLLISIONS = "unity-build, inclusion and macro collisions"
# By the host's first target. libstdc++'s <math.h> gives the float overload, so that only the global function promotes.
PROMOTING_SAMPLES = {
    hosts.WINDOWS_TARGETS[0]: "#include <math.h>\nfloat f(float x) { return sqrt(x); }",
    X64_TARGET: "#include <cmath>\nfloat f(float x) { return static_cast<float>(::sqrt(x)); }",
}
# A branch that only the other host's targets compile.
OTHER_HOST_SAMPLES = {
    hosts.WINDOWS_TARGETS[0]: "#if defined(__linux__)\nint only_linux();\n#endif\n",
    X64_TARGET: "#if defined(_WIN32)\nint only_windows();\n#endif\n",
}


@dataclass(frozen=True)
class Sample:
    rule: str
    check: str
    violating: str
    _: KW_ONLY
    conforming: str = ""
    path: str = SOURCE_PATH
    companions: tuple[tuple[str, str], ...] = ()
    conforming_path: str = ""  # where the conforming sample stands, when not at `path`
    needs: str = ""  # a directory of the repository without which the conforming sample cannot be read
    waivers: tuple[Waiver, ...] = ()  # applied when the conforming sample is proved


# -- conforming sources ------------------------------------------------------------------------------------------------

GUARD_SOURCE = r"""// fp_guard.h, whole. No include guard: each source of a unity build must apply it again.
#if defined(__FAST_MATH__) || (defined(__FINITE_MATH_ONLY__) && __FINITE_MATH_ONLY__)
#error "skeleton_solver: fast or finite-only floating point is not supported"
#endif
#if defined(__FLT_EVAL_METHOD__) && __FLT_EVAL_METHOD__ == 2
#error "skeleton_solver: extended intermediate precision is not supported"
#endif
#if defined(__clang__)
#pragma float_control(push)
#pragma float_control(precise, on)
#pragma clang fp contract(off) reassociate(off)
#elif defined(_MSC_VER)
#pragma float_control(push)
#pragma float_control(precise, on)
#pragma fp_contract(off)
#elif defined(__GNUC__)
#pragma GCC push_options
#pragma GCC optimize("fp-contract=off", "no-fast-math")
#endif
static_assert(sizeof(0.1) == sizeof(double), "skeleton_solver: single-precision constants are not supported");
"""

GUARD_END_SOURCE = """// fp_guard_end.h, whole. No include guard: each source of a unity build gives the host its own mode back.
#if defined(__clang__) || defined(_MSC_VER)
#pragma float_control(pop)
#elif defined(__GNUC__)
#pragma GCC pop_options
#endif
"""

LAYOUT_SOURCE = """#include "fp_guard.h"

#include "sample.h"

#include <vector>

int read_first(std::vector<int> const& values)
{
    if (!values.empty())
    {
        return values.front();
    }
    return 0;
}
"""

LAYOUT_HEADER = """#pragma once

#include <vector>

[[nodiscard]] int read_first(std::vector<int> const& values);
"""

NAMING_SOURCE = """#pragma once

#define SKELETON_SOLVER_TWICE(value) ((value) * 2)

namespace skeleton_solver
{
template <typename Value>
concept doubled = requires(Value value) { value * 2; };

using edge_count = int;

enum class edge_kind { straight_edge };

inline constexpr int two_edges = SKELETON_SOLVER_TWICE(1);

struct edge_record
{
    static constexpr int side_count = 2;
    edge_count edge_index{};
};

class edge_average
{
public:
    void add_edge(int length)
    {
        length_sum_ += length;
        ++edge_count_;
    }
    [[nodiscard]] int read_average() const
    {
        return edge_count_ == 0 ? 0 : length_sum_ / edge_count_;
    }

private:
    int length_sum_{};
    int edge_count_{};
};
}
"""

THRESHOLD_SOURCE = """int clamp_sum(int first, int second, int third, int fourth);

int clamp_sum(int first, int second, int third, int fourth)
{
    if (first > 0)
    {
        if (second > 0)
        {
            return third;
        }
    }
    return fourth;
}
"""

DESIGNATED_SOURCE = """struct point
{
    double x;
    double y;
};

inline constexpr point origin{.x = 0.0, .y = 0.0};
"""

BRANCH_SOURCE = """#if defined(__aarch64__)
int read_arm_value();
#else
int read_other_value();
#endif
#if defined(__FAST_MATH__)
#error "not supported"
#endif
"""

PRAGMA_ONCE_SOURCE = """#pragma once

int declare_once();
"""

COMMENT_SOURCE = """#include <string_view>

// The oracle's order is kept, as check and min there name functions that delete nothing.
/* A new block may say float, enum, namespace and DISABLED_ without being any of them. */
inline constexpr std::string_view words = "check new delete float namespace { enum"; // the refused words
"""

FUNCTION_TYPE_SOURCE = """#include <functional>

using bool_callback = std::function<void(bool)>;

[[nodiscard]] bool is_convex(int corner_count);
"""

DEFAULTED_SOURCE = """struct pinned
{
    pinned() = default;
    pinned(pinned const&) = delete;
    pinned& operator=(pinned const&) = delete;
};
"""

CAPTURE_SOURCE = """int double_count(int count);

int double_count(int count)
{
    auto const twice = [count] { return count * 2; };
    return twice();
}
"""

STATIC_SOURCE = """#include <string_view>

struct limit_source
{
    static int read_limit(int seed);
    static constexpr std::string_view label = "limit";
};

int read_next_limit();

int read_next_limit()
{
    static constexpr int limit = 4;
    static_assert(limit > 0);
    return limit;
}
"""

ENUM_SOURCE = """enum class edge_kind { straight };

namespace geometry_names
{
using enum edge_kind;
}
"""

PLATFORM_MATH_SOURCE = """#include <cmath>

double compute_root(double value);

double compute_root(double value)
{
    return std::sqrt(value);
}
"""

HOST_NAME_SOURCE = """#include <limits>

inline constexpr double lowest_positive = (std::numeric_limits<double>::min)();
"""

FLOAT_OUTSIDE_SOURCE = """float narrow_width(float width);
"""

SORT_OUTSIDE_SOURCE = """#include <algorithm>
#include <vector>

void order_values(std::vector<int>& values);

void order_values(std::vector<int>& values)
{
    std::ranges::sort(values);
}
"""

CLOCK_OUTSIDE_SOURCE = """#include <chrono>

using test_clock = std::chrono::steady_clock;
"""

VALUE_PARAMETER_SOURCE = """#pragma once

#include <cstddef>
#include <span>
#include <string_view>
#include <tuple>
#include <vector>

enum class edge_policy { first, second };

void scale_values(std::vector<double>& values, double factor);
void add_total(double& total, std::size_t count);
void read_values(std::vector<double> const& values, std::span<double const> window, std::string_view label);
void read_policy(edge_policy policy, char const* text);
void read_rows(std::span<double> out, std::vector<double> const& rows);
void read_tuple(std::tuple<int const&, double> const& tuple);
"""

HELPER_SOURCE = """namespace skeleton_solver::detail
{
int count_sides(int corners);
}

namespace skeleton_solver
{
struct polygon_counter
{
    static int count(int corners);
};

int polygon_counter::count(int corners)
{
    return detail::count_sides(corners);
}
}

namespace skeleton_solver::detail
{
int count_sides(int corners)
{
    return corners;
}
}
"""

RAW_POINTER_SOURCE = """#include <functional>
#include <memory>
#include <optional>

struct counter
{
    int total{};
};

int operator*(counter const& left, int factor);
int multiply_total(int total, int factor);
int read_total(std::unique_ptr<counter> const& owner);
int read_chosen(std::optional<std::reference_wrapper<counter>> const& chosen);
void call_twice(void (&callback)(int));

int operator*(counter const& left, int factor)
{
    return left.total * factor;
}

int multiply_total(int total, int factor)
{
    return total * factor;
}

int read_total(std::unique_ptr<counter> const& owner)
{
    return (*owner).total;
}

int read_chosen(std::optional<std::reference_wrapper<counter>> const& chosen)
{
    if (!chosen.has_value())
    {
        return 0;
    }
    return chosen->get().total;
}

void call_twice(void (&callback)(int))
{
    callback(1);
    callback(2);
}
"""

FRAMEWORK_SOURCE = """#include <gtest/gtest.h>

#include <functional>
#include <memory>
#include <source_location>
#include <string>
#include <string_view>
#include <utility>

namespace skeleton_solver_tests
{
using test_body = std::function<void()>;

void add_test(std::string_view name, test_body body, std::source_location location = std::source_location::current());
void add_sample_tests();

namespace detail
{
struct registered_test : testing::Test
{
    test_body body;

    explicit registered_test(test_body initial) : body(std::move(initial)) {}
    void TestBody() override
    {
        body();
    }
};

struct leak_listener : testing::EmptyTestEventListener
{
    void OnTestEnd(testing::TestInfo const& /*info*/) override
    {
        ADD_FAILURE() << "leaked";
    }
};
}

void add_test(std::string_view name, test_body body, std::source_location location)
{
    auto const split = name.find('.', name.find('.') + 1);
    std::string const suite{name.substr(0, split)};
    std::string const feature{name.substr(split + 1)};
    testing::RegisterTest(suite.c_str(), feature.c_str(), nullptr, nullptr, location.file_name(),
                          static_cast<int>(location.line()), [kept = std::move(body)]() -> testing::Test* {
                              return std::make_unique<detail::registered_test>(kept).release();
                          });
}

void add_sample_tests()
{
    auto listener = std::make_unique<detail::leak_listener>();
    testing::UnitTest::GetInstance()->listeners().Append(listener.release());
    add_test("skeleton.sample.arithmetic", [] {
        EXPECT_EQ(1 + 1, 2);
        ASSERT_TRUE(true);
        EXPECT_NEAR(1.0, 1.0, 0.5);
    });
}
}
"""


FRAMEWORK_WAIVER = Waiver(
    FRAMEWORK_PATH, "skeleton-raw-pointer",
    "static_cast<int>(location.line()), [kept = std::move(body)]() -> testing::Test* {",
    "GoogleTest's RegisterTest adopts the factory's raw testing::Test*, so no form of CPS.R73 can return it.")


UNSIGNED_OPTIONAL_SOURCE = """#include <cstddef>
#include <optional>

using edge_total = std::optional<std::size_t>;

[[nodiscard]] edge_total read_total(std::size_t count);
[[nodiscard]] std::optional<int> read_signed();
[[nodiscard]] std::optional<bool> read_flag();
[[nodiscard]] edge_total widen_total(std::optional<unsigned> count);
void reset_total(edge_total& kept, edge_total other);

edge_total read_total(std::size_t count)
{
    return count == 0U ? edge_total{std::nullopt} : edge_total{count};
}

std::optional<int> read_signed()
{
    return 1;
}

std::optional<bool> read_flag()
{
    return 1;
}

edge_total widen_total(std::optional<unsigned> count)
{
    return count;
}

void reset_total(edge_total& kept, edge_total other)
{
    kept.emplace(0U);
    kept = 0U;
    kept = other;
    kept = {};
}
"""

DUPLICATE_TYPE_HEADER = """#pragma once

namespace skeleton_solver::detail
{
struct input_line
{
    int number{};
};
}
"""
NUMBERED_TYPE_SOURCE = """namespace skeleton_solver::detail
{
struct numbered_line
{
    int number{};
};
}
"""

# -- the samples -------------------------------------------------------------------------------------------------------


def layout_samples() -> Iterator[Sample]:
    companions = ((HEADER_PATH, LAYOUT_HEADER), (GUARD, GUARD_SOURCE))
    yield Sample("CPS.R42", "format", "int f(const int& value);\n", conforming=LAYOUT_SOURCE, companions=companions)
    for violating in ("int f(int x)\n{\n    if (x)\n        return 1;\n    return 0;\n}\n",
                      "int f()\n{\n    return 1;}\n", "int f(int x)\n{\n    if (x) { return 1; }\n    return 0;\n}\n",
                      "int f()\n{\n  return 1;\n}\n", "int *f();\n", "int f()\n{\n\treturn 1;\n}\n",
                      "int f();\r\n", "int f();", "#include <vector>\n#include <string>\n",
                      '#include "aaa.h"\n#include "fp_guard.h"\n', "template <typename Value> struct s\n{\n};\n"):
        yield Sample("lint 47", "format", violating)
    yield Sample("CPS.R24", "readability-braces-around-statements",
                 "int f(int x) {\n    if (x > 0)\n        return 1;\n    return 0;\n}\n")


def naming_samples() -> Iterator[Sample]:
    for violating in ("namespace BadSpace {}", "struct BadStruct {};", "union BadUnion {};",
                      "enum class BadEnum { one };", "enum class kind { BadValue };",
                      "template <typename T>\nconcept BadConcept = true;", "using BadAlias = int;",
                      "typedef int BadTypedef;", "void BadFunction();", "struct s { void BadMethod(); };",
                      "int f() { int BadLocal = 1; return BadLocal; }", "void f(int BadParameter);",
                      "struct s { int BadMember; };", "class s { public: int BadPublic; };",
                      "inline constexpr int BadConstant = 1;",
                      "class s { protected: int value; };", "struct s { static constexpr int BadStatic = 1; };",
                      "class s { static int BadShared; };", "template <typename value_type>\nstruct s {};"):
        yield Sample("CPS.R62", "readability-identifier-naming", violating)
    yield Sample("CPS.R62", "readability-identifier-naming", "class BadClass {};", conforming=NAMING_SOURCE,
                 path=HEADER_PATH)
    yield Sample("CPS.R64", "readability-identifier-naming", "class s { int value; };")
    yield Sample("CPS.R62", "skeleton-file-name", "int f();", conforming="int f();\n", path="solver/src/BadName.cpp",
                 conforming_path="solver/src/fp_environment_2.cpp")
    for violating in ("int small = 1;", "double d = std::numeric_limits<double>::min();", "int check(int value);"):
        yield Sample("CPS.R65", "skeleton-host-macro-name", violating, conforming=HOST_NAME_SOURCE)


def whole_rule_samples() -> Iterator[Sample]:
    yield Sample("CPS.R3", "readability-identifier-naming", "#define TWICE(x) ((x) * 2)")
    yield Sample("CPS.R4", "modernize-use-using", "typedef int count;")
    yield Sample("CPS.R13", "modernize-use-nullptr", "int* f() { return 0; }")
    yield Sample("CPS.R14", "cppcoreguidelines-avoid-const-or-ref-data-members", "struct s { int& r; };")
    yield Sample("CPS.R15", "modernize-use-override",
                 "struct b { virtual void f(); };\nstruct d : b { virtual void f(); };")
    yield Sample("CPS.R20", "readability-const-return-type", "int const f();\nint const f() { return 1; }")
    yield Sample("CPS.R26", "cppcoreguidelines-pro-type-const-cast",
                 "int& f(int const& x) { return const_cast<int&>(x); }")
    yield Sample("CPS.R34", "modernize-avoid-bind",
                 "#include <functional>\nint g(int);\nint f() { auto b = std::bind(g, 1); return b(); }")
    yield Sample("CPS.R39", "readability-qualified-auto", "int* g();\nint f() { auto p = g(); return *p; }")
    yield Sample("CPS.R45", "performance-move-const-arg", "#include <utility>\nint f(int a) { return std::move(a); }")
    yield Sample("CSAFE.R11", "performance-move-const-arg",
                 "#include <string>\n#include <utility>\n"
                 "std::string f() { std::string const a = \"a\"; return std::move(a); }")
    for violating in ("auto l = [&] { };", "auto l = [=, &x] { };"):
        yield Sample("CPS.R46", "skeleton-implicit-capture", violating, conforming=CAPTURE_SOURCE)
    yield Sample("CPS.R17", "skeleton-forced-inline", "__forceinline int f();")
    yield Sample("CPS.R17", "skeleton-forced-inline", "[[gnu::always_inline]] int f();")
    yield Sample("LE.R23", "readability-function-size",
                 "int f(int x) {\n if (x) {\n  if (x > 1) {\n   if (x > 2) {\n    return 1;\n   }\n  }\n }\n"
                 " return 0;\n}", conforming=THRESHOLD_SOURCE)
    for violating in ("int* p = new int;", "void f(int* p)\n{\n    delete p;\n}",
                      "int* p = ne\\\nw int(1);"):
        yield Sample("CSAFE.R2", "skeleton-new-delete", violating, conforming=DEFAULTED_SOURCE)
    yield Sample("CSAFE.R2", "cppcoreguidelines-no-malloc", "#include <cstdlib>\nvoid* f() { return std::malloc(4); }")
    yield Sample("scope 13", "clang-diagnostic-error", "int f() { throw 1; }")
    yield Sample("scope 13", "clang-diagnostic-error",
                 "#include <typeinfo>\nchar const* f() { return typeid(int).name(); }")


def part_rule_samples() -> Iterator[Sample]:
    yield Sample("CPS.R5", "misc-include-cleaner", "#include <string>\nstd::vector<int>* f();")
    yield Sample("CPS.R7", "misc-include-cleaner", "#include <vector>")
    yield Sample("CPS.R8", "misc-include-cleaner", "#include <vector>")
    yield Sample("LE.R21", "misc-include-cleaner", "#include <vector>")
    yield Sample("LE.R21", "readability-duplicate-include", "#include <vector>\n#include <vector>")
    for violating in ("enum kind { one };", "enum struct kind { one };", "en\\\num kind { one };"):
        yield Sample("CPS.R16", "skeleton-enum-class", violating, conforming=ENUM_SOURCE)
    yield Sample("CPS.R19", "cert-dcl50-cpp", "void f(int n, ...) { (void)n; }")
    yield Sample("CPS.R27", "readability-isolate-declaration", "int f() { int a = 1, b = 2; return a + b; }")
    yield Sample("CPS.R21", "modernize-use-default-member-init", "struct s { int a; s() : a(1) {} };")
    yield Sample("CPS.R35", "modernize-use-designated-initializers",
                 "struct point { double x; double y; };\npoint f() { return point{1.0, 2.0}; }",
                 conforming=DESIGNATED_SOURCE)
    yield Sample("CPS.R23", "readability-function-size",
                 "int f(int a, int b, int c, int d, int e) { return a + b + c + d + e; }")
    for violating in ("void offset(int width, bool inward);", "void offset(int width,\n            bool inward);",
                      "void offset(bool inward = default_mode);", "void offset([[maybe_unused]] bool inward);",
                      "void offset(bool const& inward);"):
        yield Sample("CPS.R28", "skeleton-bool-parameter", violating, conforming=FUNCTION_TYPE_SOURCE)
    yield Sample("CPS.R30", "google-runtime-int", "long f();")
    yield Sample("CPS.R33", "modernize-use-constraints",
                 "#include <type_traits>\ntemplate <typename T>\n"
                 "std::enable_if_t<std::is_integral_v<T>, T> f(T x) { return x; }")
    yield Sample("CPS.R38", "modernize-use-auto", "int f(double x) { int y = static_cast<int>(x); return y; }")
    yield Sample("CPS.R40", "performance-for-range-copy",
                 "#include <string>\n#include <vector>\nvoid g(std::string const&);\n"
                 "void f(std::vector<std::string> const& v) { for (auto s : v) { g(s); } }")
    yield Sample("CPS.R43", "misc-const-correctness", "int f(int x) { int& r = x; return r; }")
    yield Sample("CPS.R43", "readability-make-member-function-const",
                 "class s {\n  int v_ = 0;\n  int twice() { return v_ * 2; }\n};")
    yield Sample("CPS.R43", "readability-non-const-parameter", "int f(int* p) { return *p; }")
    for violating in ("// ---- helpers ----", "// region helpers", "int count; // ---- helpers ----"):
        yield Sample("CPS.R53", "skeleton-section-comment", violating, conforming=COMMENT_SOURCE)
    for violating in ("// total += area;", "/* total += area; */", "    // }", "int read(); // int write();"):
        yield Sample("CPS.R54", "skeleton-commented-code", violating, conforming=COMMENT_SOURCE)
    yield Sample("CPS.R61", "modernize-use-ranges",
                 "#include <algorithm>\n#include <vector>\n"
                 "bool f(std::vector<int>& v) { return std::find(v.begin(), v.end(), 1) != v.end(); }")
    yield Sample("LE.R15", "readability-use-anyofallof",
                 "#include <vector>\n"
                 "bool f(std::vector<int> const& v) { for (int x : v) { if (x > 3) { return true; } } return false; }")
    yield Sample("LE.R16", "misc-unused-alias-decls", "namespace a::b {}\nnamespace c = a::b;")
    yield Sample("LE.R16", "misc-unused-parameters", "int f(int x) { return 1; }")
    yield Sample("LE.R16", "misc-unused-using-decls", "namespace a { struct s; }\nusing a::s;")
    yield Sample("LE.R16", "readability-redundant-declaration", "extern int x;\nextern int x;")
    yield Sample("LE.R16", "clang-diagnostic-unused-variable", "void f() { int x; }")
    yield Sample("CPS.R71", "google-explicit-constructor", "struct s { s(int); };")
    yield Sample("CPS.R72", "clang-diagnostic-missing-prototypes",
                 "namespace skeleton_solver::detail\n{\nint count_sides(int corners)\n{\n    return corners;\n}\n}",
                 conforming=HELPER_SOURCE)


def safety_samples() -> Iterator[Sample]:
    yield Sample("CSAFE.R1", "clang-analyzer-cplusplus.InnerPointer",
                 "#include <string>\nchar f() { std::string s = \"a\"; char const* p = s.c_str(); s.append(\"bbbb\");"
                 " return *p; }")
    yield Sample("CSAFE.R1", "bugprone-dangling-handle",
                 "#include <string>\n#include <string_view>\nstd::string g();\nvoid f() { std::string_view v = g(); }")
    yield Sample("CSAFE.R5", "readability-redundant-smartptr-get",
                 "#include <memory>\nint f(std::unique_ptr<int> const& p) { return *p.get(); }")
    yield Sample("CSAFE.R12", "bugprone-use-after-move",
                 "#include <string>\n#include <utility>\n"
                 "std::string f(std::string a) { std::string b = std::move(a); return a + b; }")
    yield Sample("CSAFE.R9", "cppcoreguidelines-avoid-non-const-global-variables", "int counter = 0;")
    for violating in ("int f()\n{\n    static int count = 0;\n    return count;\n}", "thread_local int count;",
                      "struct s\n{\n    inline static char const* name = nullptr;\n};",
                      "int f()\n{\n    static int count(0);\n    return count;\n}",
                      "int f()\n{\n    [[maybe_unused]] static int count = 0;\n    return 0;\n}",
                      "int f()\n{\n    alignas(8) static int count = 0;\n    return count;\n}"):
        yield Sample("CSAFE.R9", "skeleton-mutable-static", violating, conforming=STATIC_SOURCE)
    for violating in ("namespace {", "namespace[[]]\n{\n}", 'namespace __attribute__((visibility("hidden"))) {}'):
        yield Sample("CSAFE.R13", "skeleton-anonymous-namespace", violating, conforming=HELPER_SOURCE)
    for violating in ("static int count_sides(int corners);",
                      "namespace skeleton_solver::detail\n{\nstatic int count_sides(int corners)\n{\n"
                      "    return corners;\n}\n}",
                      "static inline int count_sides(int corners);", "static constexpr int count_sides(int corners);",
                      "template <typename Value>\nstatic Value twice(Value value);", "static int count(0);",
                      "stat\\\nic int count_sides(int corners);"):
        yield Sample("CSAFE.R13", "skeleton-static-function", violating, conforming=HELPER_SOURCE)
    for violating in ("float x;", "long double x;", "flo\\\nat x;", "double x = 1.0L * width;",
                      "auto const x = 1.5F;"):
        yield Sample("CSAFE.R15", "skeleton-float-type", violating, conforming=FLOAT_OUTSIDE_SOURCE,
                     conforming_path=TEST_PATH)
    yield Sample("CSAFE.R15", "performance-type-promotion-in-math-fn", PROMOTING_SAMPLES[hosts.LINT.targets[0]])
    yield Sample("CSAFE.R15", "clang-diagnostic-double-promotion", "double f(float x) { return x; }")
    for violating in ("double y = std::sin(x);", "double y = hypot(a, b);", "double y = ::pow(a, b);",
                      "auto y = std::arg(z);", "#include <complex>"):
        yield Sample("CSAFE.R17", "skeleton-platform-math", violating, conforming=PLATFORM_MATH_SOURCE)
    for violating in ("std::ranges::sort(values);", "std::stable_sort(values.begin(), values.end());",
                      "sort(values.begin(), values.end());"):
        yield Sample("CSAFE.R19", "skeleton-unstable-sort", violating, conforming=SORT_OUTSIDE_SOURCE,
                     conforming_path=TEST_PATH)
    yield Sample("CSAFE.R21", "skeleton-ambient-header", "#include <chrono>", conforming=CLOCK_OUTSIDE_SOURCE,
                 conforming_path=TEST_PATH)
    yield Sample("CSAFE.R21", "cert-msc50-cpp", "#include <cstdlib>\nint f() { return std::rand(); }")
    yield Sample("CSAFE.R23", "bugprone-narrowing-conversions", "int f(double x) { int y = 0; y += x; return y; }")
    yield Sample("CSAFE.R23", "bugprone-implicit-widening-of-multiplication-result",
                 "long long f(int a, int b) { return a * b; }")
    yield Sample("CSAFE.R23", "bugprone-misplaced-widening-cast",
                 "long long f(int a, int b) { return static_cast<long long>(a * b); }")
    yield Sample("CSAFE.R23", "bugprone-too-small-loop-variable",
                 "#include <cstddef>\nvoid f(std::size_t n) { for (short i = 0; i < n; ++i) { } }")
    yield Sample("CSAFE.R23", "google-readability-casting", "int f(double x) { return (int)x; }")
    yield Sample("CSAFE.R23", "clang-diagnostic-implicit-int-float-conversion",
                 "#include <cstdint>\ndouble f(std::int64_t x) { return x; }")
    # The forms that have broken an MSVC build (braces, an alias, a designated field and an assignment), then the others
    # that convert in the same header: a signed variable, emplace and a signed optional.
    for violating in ("auto f() { return std::optional<std::size_t>{1}; }",
                      "using total = std::optional<std::size_t>;\nauto f() { return total{1}; }",
                      "struct row { std::optional<std::size_t> first; };\nrow f() { return row{.first = 0}; }",
                      "void f(std::optional<std::size_t>& first) { first = 0; }",
                      "std::optional<unsigned> f(int value) { return value; }",
                      "void f(std::optional<std::size_t>& first) { first.emplace(1); }",
                      "std::optional<std::size_t> f(std::optional<int> value) { return value; }",
                      "void f(std::optional<std::size_t>& first, std::optional<int> value) { first = value; }"):
        yield Sample("CSAFE.R23", "custom-signed-to-unsigned-optional",
                     f"#include <cstddef>\n#include <optional>\n{violating}", conforming=UNSIGNED_OPTIONAL_SOURCE)
    yield Sample("CSAFE.R24", "bugprone-infinite-loop",
                 "int f(int n) { int i = 0; int sum = 0; while (i < n) { ++sum; } return sum; }")
    yield Sample("CSAFE.R24", "clang-analyzer-security.FloatLoopCounter",
                 "void f() { for (float x = 0.1F; x <= 1.0F; x += 0.1F) { } }")
    for violating in ("void f(int const& count);", "void f(const double& factor);",
                      "void f(unsigned long long const& count);", "void f(std::size_t const& count);",
                      "void f(std::string_view const& text);", "void f(std::span<double const> const& values);",
                      "enum class policy { first };\nvoid f(policy const& chosen);",
                      "using edge_count = int;\nvoid f(edge_count const& count);",
                      "using node_id = strong_value<struct node_id_tag, int>;\nvoid f(node_id const& id);",
                      "void f(skeleton_solver::vector2 const& anchor);", "void f(::std::size_t const& count);",
                      "struct holder\n{\n    enum class kind { first };\n};\nvoid f(holder::kind const& chosen);",
                      "void f(int const* maybe);",
                      "void f(int count,\n       double const& factor);", "void f(double const& = 1.0);",
                      "bool operator<(int const& left, int right);",
                      "auto const l = [](double const& a, double b) { return a < b; };"):
        yield Sample("CSAFE.R25", "skeleton-value-parameter", violating, conforming=VALUE_PARAMETER_SOURCE,
                     conforming_path=PUBLIC_HEADER_PATH)


def testing_samples() -> Iterator[Sample]:
    for rule, violating in (("CT.R6", "EXPECT_DOUBLE_EQ(a, b);"), ("CT.R7", "ASSERT_FLOAT_EQ(a, b);")):
        yield Sample(rule, "skeleton-hidden-tolerance", violating, path=TEST_PATH)
    for violating in ("GTEST_SKIP();", "void DISABLED_solve();", "#include <gtest/gtest-spi.h>",
                      '#include "gtest/gtest-spi.h"', "EXPECT_NONFATAL_FAILURE(run(), \"\");",
                      'add_test("skeleton.a.DISABLED_x", body);'):
        yield Sample("CT.R11", "skeleton-hidden-red", violating, conforming=COMMENT_SOURCE, path=TEST_PATH)
    for violating in ("void set_for_testing();", "#define SKELETON_SOLVER_TEST_ONLY", "FRIEND_TEST(suite, name);"):
        yield Sample("CT.R13", "skeleton-test-seam", violating, conforming="int read_latest_only_value();\n")


def defect_samples() -> Iterator[Sample]:
    defects = {
        "undefined values and operations": (
            ("clang-analyzer-core.BitwiseShift", "int f() { int s = -1; return 1 << s; }"),
            ("clang-analyzer-core.CallAndMessage", "void use(int); void f() { int x; use(x); }"),
            ("clang-analyzer-core.DivideZero", "int f(int a) { int z = 0; return a / z; }"),
            ("clang-analyzer-core.NullDereference", "int f() { int* p = nullptr; return *p; }"),
            ("clang-analyzer-core.StackAddressEscape", "int* f() { int x = 1; int* p = &x; return p; }"),
            ("clang-analyzer-core.UndefinedBinaryOperatorResult", "int f() { int x; return x + 1; }"),
            ("clang-analyzer-core.uninitialized.Assign", "int f() { int x; int y = x; return y; }"),
            ("clang-analyzer-core.uninitialized.UndefReturn", "int f() { int x; return x; }"),
            ("cppcoreguidelines-pro-type-member-init", "struct s { int a; s() {} };"),
            ("bugprone-return-const-ref-from-parameter", "int const& f(int const& x) { return x; }"),
        ),
        "discarded or dead results": (
            ("clang-analyzer-deadcode.DeadStores", "int g(); int f() { int x = g(); x = g(); return 0; }"),
            ("bugprone-standalone-empty", "#include <vector>\nvoid f(std::vector<int>& v) { v.empty(); }"),
            ("bugprone-unused-return-value",
             "#include <algorithm>\n#include <vector>\n"
             "void f(std::vector<int>& v) { std::remove(v.begin(), v.end(), 1); }"),
            ("bugprone-inaccurate-erase",
             "#include <algorithm>\n#include <vector>\n"
             "void f(std::vector<int>& v) { v.erase(std::remove(v.begin(), v.end(), 1)); }"),
        ),
        "wrong arithmetic": (
            ("bugprone-incorrect-roundings", "int f(double x) { return static_cast<int>(x + 0.5); }"),
            ("bugprone-integer-division", "double f(int a, int b) { return a / b; }"),
            ("bugprone-sizeof-container",
             "#include <vector>\nauto f(std::vector<int> const& v) { return sizeof(v); }"),
        ),
        "misread conditions": (
            ("bugprone-assert-side-effect", "#include <cassert>\nvoid f(int x) { assert(++x); }"),
            ("bugprone-assignment-in-if-condition",
             "int f(int a, int b) { if ((a = b)) { return a; } return 0; }"),
            ("bugprone-chained-comparison", "bool f(int a, int b, int c) { return a < b < c; }"),
            ("bugprone-suspicious-semicolon", "void g();\nvoid f(int a) {\n    if (a > 0);\n        g();\n}"),
            ("misc-redundant-expression", "bool f(int x) { return x == 1 && x == 1; }"),
        ),
        "unchecked or lost values": (
            ("bugprone-optional-value-conversion",
             "#include <optional>\nvoid g(std::optional<int>);\nvoid f(std::optional<int> x) { g(x.value()); }"),
            ("bugprone-unchecked-optional-access",
             "#include <optional>\nint f(std::optional<int> const& x) { return x.value(); }"),
            ("cppcoreguidelines-slicing",
             "struct base { int a{}; };\nstruct derived : base { int b{}; };\n"
             "base f(derived const& d) { base b = d; return b; }"),
        ),
        "disagreeing declarations": (
            ("readability-inconsistent-declaration-parameter-name", "int f(int a);\nint f(int b) { return b; }"),
        ),
        COLLISIONS: (
            ("bugprone-macro-parentheses", "#define SKELETON_SOLVER_TWICE(x) x * 2"),
            ("google-build-using-namespace", "#include <string>\nusing namespace std;"),
            ("clang-diagnostic-shadow", "int f(int x) { { int x = 1; return x; } }"),
        ),
    }
    for defect, entries in defects.items():
        for check, violating in entries:
            yield Sample(defect, check, violating)
    yield Sample(COLLISIONS, "bugprone-suspicious-include", "#include \"included.cpp\"",
                 companions=(("solver/src/included.cpp", "\n"),))
    yield Sample(COLLISIONS, "misc-definitions-in-headers", "#pragma once\nint f() { return 1; }", path=HEADER_PATH)
    yield Sample(COLLISIONS, "skeleton-pragma-once", "int f();", conforming=PRAGMA_ONCE_SOURCE, path=HEADER_PATH)
    yield Sample(COLLISIONS, "skeleton-pragma-once", "#pragma once\n", path=GUARD)
    yield Sample(COLLISIONS, "skeleton-duplicate-type",
                 "namespace skeleton_solver::detail\n{\nstruct input_line\n{\n};\n}\n",
                 conforming=NUMBERED_TYPE_SOURCE,
                 companions=((HEADER_PATH, DUPLICATE_TYPE_HEADER),))


def raw_pointer_samples() -> Iterator[Sample]:
    once = "#pragma once\n"
    for violating in ("void f(int* p);", "int* f();", "void f(int& value)\n{\n    auto* p = &value;\n}",
                      "char const* read_name();", "void f(void (*callback)(int));", "using callback = void (*)(int);",
                      "int& (*make)();", "int (*table)[3];", "decltype(f())* p;", "__typeof__(f())* p;",
                      "void f(void (*const callback)(int));", "void f(void(__stdcall* callback)(int));"):
        yield Sample("CPS.R73", "skeleton-raw-pointer", violating, conforming=RAW_POINTER_SOURCE)
    for violating in ("namespace skeleton_solver::detail\n{\nvoid f(int* p);\n}",
                      "inline int f(int& value)\n{\n    int* p = &value;\n    return *p;\n}",
                      "inline void (*hook)(int) = nullptr;", "typedef void (*callback)(int);",
                      "inline int* const shared(nullptr);",
                      "#define SKELETON_SOLVER_AS_POINTER(x) reinterpret_cast<int*>(x)\nint read(long address);"):
        yield Sample("CPS.R73", "skeleton-raw-pointer", once + violating, conforming=VALUE_PARAMETER_SOURCE,
                     path=PUBLIC_HEADER_PATH)
    # A header that no host includes is at no boundary.
    yield Sample("CPS.R73", "skeleton-raw-pointer", once + "void f(int* p);", conforming=VALUE_PARAMETER_SOURCE,
                 path=HEADER_PATH, conforming_path=PUBLIC_HEADER_PATH)
    for path, prefix, conforming in ((SOURCE_PATH, "", RAW_POINTER_SOURCE),
                                     (PUBLIC_HEADER_PATH, once, VALUE_PARAMETER_SOURCE)):
        for violating in ("struct node\n{\n    node* next{};\n};", "struct node\n{\n    void (*callback)(int);\n};",
                          "struct node\n{\n    void(__stdcall* callback)(int);\n};",
                          "struct node\n{\n    int (*table)[3];\n};",
                          "struct __declspec(dllexport) node\n{\n    node* next{};\n};"):
            yield Sample("CSAFE.R4", "skeleton-raw-pointer-member", prefix + violating, conforming=conforming,
                         path=path)


def suppression_samples() -> Iterator[Sample]:
    for violating in ("int x; // NOLINT", "// NOLINTNEXTLINE(google-runtime-int): noisy", "// NOLINTBEGIN",
                      "// clang-format off", "#include <vector> // IWYU pragma: keep",
                      "#pragma warning(disable : 4100)", "%:pragma clang diagnostic ignored \"-Wshadow\"",
                      "_Pragma(\"warning(disable : 4100)\")", "#ifdef __clang_analyzer__\n#endif",
                      "#pra\\\ngma warning(disable : 4100)", "#\\\npragma warning(disable : 4100)",
                      "_Pra\\\ngma(\"warning(disable : 4100)\")", "int x; // NOL\\\nINT",
                      "#pra\\ \ngma warning(disable : 4100)", "int x; // NOL\\\t\nINT",
                      "[[clang::suppress]] int x;", "[[gsl::suppress(\"bounds\")]] int x;",
                      "__attribute__((no_sanitize(\"address\"))) void f();",
                      "__attribute__((__no_sanitize__(\"address\"))) void f();",
                      "[[gnu::__no_sanitize_address__]] void f();", "__declspec(suppress(28251)) void f();",
                      "%\\\n:pragma clang diagnostic ignored \"-Wshadow\"",
                      "#/*\n*/ pragma clang diagnostic ignored \"-Wshadow\"",
                      "#define SKELETON_SOLVER_JOIN(a, b) a##b"):
        yield Sample("lint 52", "skeleton-suppression", violating)
    yield Sample("lint 52", "skeleton-suppression", "// NOLINT", conforming=GUARD_SOURCE, path=GUARD)
    yield Sample("lint 52", "skeleton-suppression", "#pragma clang diagnostic ignored \"-Wshadow\"",
                 conforming=GUARD_SOURCE, path=GUARD)
    yield Sample("lint 52", "skeleton-suppression", "// NOLINT", conforming=GUARD_END_SOURCE, path=GUARD_END,
                 companions=((GUARD, GUARD_SOURCE),))
    plant = "#pragma GCC optimize(\"fp-contract=fast\")\n"
    yield Sample("lint 52", "skeleton-suppression", plant, conforming=plant, path="tests/probes/sample.cpp",
                 conforming_path=UNITY_PROBE)


def branch_samples() -> Iterator[Sample]:
    # Each of the first two fires only where clang-tidy reads the file for that target.
    for macro in ("__x86_64__", "__aarch64__"):
        yield Sample("lint 49", "google-runtime-int", f"#if defined({macro})\nlong read_width();\n#endif\n")
    yield Sample("lint 50", "skeleton-unreached-branch", OTHER_HOST_SAMPLES[hosts.LINT.targets[0]],
                 conforming=BRANCH_SOURCE)
    yield Sample("lint 50", "skeleton-unreached-branch",
                 "#if defined(_WIN32)\nint windows();\n#elif defined(__APPLE__) \\\n    || defined(__unix__)\n"
                 "#define SKELETON_SOLVER_UNIX 1\n#endif\n")


def framework_samples() -> Iterator[Sample]:
    yield Sample("foundation 19", "skeleton-static-registration", "TEST_F(suite, name) {}",
                 conforming=FRAMEWORK_SOURCE, path=FRAMEWORK_PATH, needs=VENDORED, waivers=(FRAMEWORK_WAIVER,))
    for violating in ("TEST(suite, name) {}", "INSTANTIATE_TEST_SUITE_P(prefix, suite, values);"):
        yield Sample("foundation 19", "skeleton-static-registration", violating, path=FRAMEWORK_PATH)


SAMPLES: tuple[Sample, ...] = tuple(
    sample
    for family in (layout_samples, naming_samples, whole_rule_samples, part_rule_samples, safety_samples,
                   testing_samples, defect_samples, raw_pointer_samples, suppression_samples, branch_samples,
                   framework_samples)
    for sample in family())

# What stays a reviewer's of each rule that lint owns in part (lint decision 55). Any other rule with a sample is
# owned whole.
COMMENTS_LEFT = "other wordings"
LIBRARY_CALLS_LEFT = "hand-rolled loops, ties"
TOLERANCE_LEFT = "other comparisons"
LEFT_TO_REVIEW = {
    "CPS.R62": "type-kind prefixes, verbs",
    "CPS.R64": "whether privacy is earned",
    "CPS.R65": "other hosts' macros",
    "CPS.R5": "host types",
    "CPS.R7": "forward declaration",
    "CPS.R8": "weight",
    "LE.R21": "forward declaration",
    "CPS.R16": "bitmask operators",
    "CPS.R19": "undefined declarations",
    "CPS.R27": "members and globals",
    "CPS.R21": "whether a list was needed",
    "CPS.R35": "default-then-poke",
    "CPS.R23": "the params struct",
    "CPS.R28": "unnamed parameters",
    "CPS.R30": "where width matters",
    "CPS.R33": "SFINAE beyond `enable_if`",
    "CPS.R38": "other visible types",
    "CPS.R40": "deliberate copies",
    "CPS.R43": "returns by reference",
    "CPS.R53": COMMENTS_LEFT,
    "CPS.R54": COMMENTS_LEFT,
    "CPS.R61": LIBRARY_CALLS_LEFT,
    "LE.R15": LIBRARY_CALLS_LEFT,
    "LE.R16": "unused public code",
    "CPS.R71": "the strong type's form",
    "CSAFE.R1": "containers",
    "CSAFE.R5": "other `.get()`",
    "CSAFE.R12": "other paths",
    "CSAFE.R9": "state behind pointers",
    "CPS.R72": "the `detail` namespace; the declaration atop its `.cpp`; a helper another file re-declares; a padded "
               "name; a test that calls a helper",
    "CPS.R73": "the form chosen instead; a pointer no `*` spells; each waiver's reason",
    "CSAFE.R4": "a member whose pointer type no `*` spells",
    "CSAFE.R13": "a helper held by a namespace-scope constant, such as a lambda",
    "CSAFE.R15": "semantics",
    "CSAFE.R17": "the one home",
    "CSAFE.R19": "tie-breaks",
    "CSAFE.R21": "addresses",
    "CSAFE.R23": "range checks",
    "CSAFE.R24": "every bound",
    "CSAFE.R25": "types off the list, as CSAFE.R25 words them",
    "CT.R6": TOLERANCE_LEFT,
    "CT.R7": TOLERANCE_LEFT,
    "CT.R11": "pinned wrong output",
    "CT.R13": "other seams",
}
