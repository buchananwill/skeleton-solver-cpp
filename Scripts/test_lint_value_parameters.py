"""Tests for the by-value parameter rule. `python Scripts/dev.py tooling` runs them."""

from __future__ import annotations

import time
import unittest

import lint_source
import lint_value_parameters

PROBE_SIZE = 50_000
PROBE_SECONDS = 3.0  # a linear scan of a probe takes a few hundredths of one
PROBES = (
    "using a = strong_value<x, " + " " * PROBE_SIZE,
    "using a = strong_value<x, y" + " " * PROBE_SIZE,
    "using a = x" + " " * PROBE_SIZE,
    "using a = " + "x " * PROBE_SIZE,
    "enum" + " " * PROBE_SIZE,
    "void f(int" + " " * PROBE_SIZE,
    "void f(unsigned" + " " * PROBE_SIZE + "long",
    "void f(std::span<" * PROBE_SIZE,
    "void f(std::span<int> const" + " " * PROBE_SIZE,
    "void f(" + "std::span<" * PROBE_SIZE,
    "void f(a::" * PROBE_SIZE,
    "enum class a {}; void f(" + "a::" * PROBE_SIZE,
    "template <" * PROBE_SIZE,
    "{" * PROBE_SIZE + ")" * PROBE_SIZE,
    "(" * PROBE_SIZE + "<" * PROBE_SIZE + "}",
)


def refused(text: str) -> bool:
    return bool(list(lint_value_parameters.value_parameter_offsets(lint_source.scan(text).code)))


class ValueParameterTest(unittest.TestCase):
    def assert_refused(self, cases: tuple[str, ...]) -> None:
        for text in cases:
            with self.subTest(text=text):
                self.assertTrue(refused(text))

    def assert_allowed(self, cases: tuple[str, ...]) -> None:
        for text in cases:
            with self.subTest(text=text):
                self.assertFalse(refused(text))

    def test_a_listed_type_taken_by_reference_to_const_or_pointer_to_const_is_refused(self):
        self.assert_refused((
            "void f(const double &factor);",
            "void f(double const&& factor);",
            "void f(unsigned  long long\n    const& count);",
            "void f(vector2 const& anchor);",
            "void f(::skeleton_solver::vector2 const& anchor);",
            "void f(const ::std::size_t& count);",
            "void f(std::span<std::vector<int> const> const& rows);",
            "void f(std::span<std::vector<std::pair<int, int>> const> const& rows);",
            "void f(int const* const maybe);",
            "void f(char const& letter);",
            "void f(std::span<double> out, int const& count);"))

    def test_a_type_declared_in_the_file_is_listed_however_it_is_spelt(self):
        self.assert_refused((
            "using parent_id = strong_value<struct parent_tag, node_id>;\n"
            "using node_id = skeleton_solver::strong_value<struct node_tag, int>;\nvoid f(parent_id const& id);",
            "using edge_count = int;\nusing edge_total = edge_count;\nvoid f(edge_total const& total);",
            "struct holder\n{\n    enum class kind { first };\n};\nvoid f(holder const& h, holder::kind const* k);",
            "struct holder\n{\n    enum class kind { first };\n};\nusing choice = holder::kind;\nvoid f(choice const& c);",
            "enum class kind : int { first };\nvoid f(const kind& chosen);"))

    def test_a_listed_type_taken_by_value_or_by_mutable_reference_is_allowed(self):
        self.assert_allowed((
            "void f(double factor);",
            "void f(double& out);",
            "void f(double&& moved);",
            "void f(int* out);",
            "void f(char const* text);",
            "void f(char const* const text);",
            "void f(std::span<double const> values);",
            "void f(std::string_view text);",
            "void f(std::vector<int> const& values);",
            "void f(std::vector<int>& values, int factor);",
            "void f(title const& text);",
            "void f(interior_point const& point);",
            "using title = strong_value<struct title_tag, std::string>;\nvoid f(title const& text);",
            "void f(std::span<double const>& window);",
            "int const& read_first(std::vector<int> const& values);",
            "enum class kind { first };\nstruct s\n{\n    kind const& get() const;\n};",
            "void f(not_vector2 const& anchor);",
            "void f(other::vector2 const& anchor);",
            "void f(::other::vector2 const& anchor);",
            "void f(node_id const& id);"))

    def test_a_listed_type_among_template_arguments_is_no_parameter(self):
        self.assert_allowed((
            "void f(std::span<double> out, std::vector<double> const& in);",
            "void f(std::vector<std::span<int>> const& rows);",
            "void f(std::pair<int const&, int> pair);",
            "void f(std::tuple<int const&, double> const& tuple);",
            "template <typename T = std::pair<int const&, int>>\nvoid f(T value);"))

    def test_a_const_reference_that_is_no_parameter_is_not_one(self):
        self.assert_allowed((
            "void f()\n{\n    double const& first = values[0];\n}",
            "void f()\n{\n    for (double const& value : values)\n    {\n        use(value);\n    }\n}",
            "void f(int count)\n{\n    use([&values] { int const& first = values[0]; });\n}",
            "void f(int count)\n{\n    if (count < 2 && count > 0)\n    {\n        int const& first = values[0];\n    }\n}",
            "auto x = static_cast<int const&>(y);",
            "// void f(int const& x);",
            'inline constexpr std::string_view words = "int const& x";'))

    def test_a_parameter_after_a_comparison_is_still_one(self):
        self.assert_refused((
            "void f(int count)\n{\n    if (count < 2)\n    {\n    }\n    auto l = [](int const& x) { return x; };\n}",
            "void f(int count)\n{\n    cout << count;\n}\nvoid g(int const& count);"))

    def test_the_known_false_positives_are_refused_until_waived(self):
        self.assert_refused((
            "std::function<void(int const&)> callback;",
            "auto size = sizeof(int const&);",
            "void f()\n{\n    if (int const& r = g())\n    {\n    }\n}"))

    def test_hostile_text_is_scanned_in_linear_time(self):
        for probe in PROBES:
            with self.subTest(probe=probe[:40], size=len(probe)):
                started = time.perf_counter()
                refused(probe)
                self.assertLess(time.perf_counter() - started, PROBE_SECONDS)


if __name__ == "__main__":
    unittest.main()
