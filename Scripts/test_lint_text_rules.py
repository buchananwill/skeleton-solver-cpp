"""Tests for lint's own text rules. `python Scripts/dev.py tooling` runs them."""

from __future__ import annotations

import unittest

import lint_files
import lint_source
import lint_text_rules


def findings(text: str, path: str = "solver/src/a.cpp") -> list[tuple[int, str]]:
    found = lint_text_rules.text_findings(path, lint_source.scan(text))
    return sorted({(finding.line, finding.check) for finding in found})


class ScanTest(unittest.TestCase):
    def test_blanks_comments_and_literals_but_keeps_include_paths_and_digit_separators(self):
        source = lint_source.scan(
            '#include "a.h"\nint x = 1\'000; // new\n/* delete\n */ auto y = R"(float)" \'n\';\n')
        self.assertEqual(source.code,
                         '#include "a.h"\nint x = 1\'000;       \n         \n    auto y = R"       " \' \';\n')
        self.assertEqual(source.comments, [(2, "// new"), (3, "/* delete\n */")])


class TextRuleTest(unittest.TestCase):
    def assert_fires(self, check: str, cases: tuple[str, ...]) -> None:
        for text in cases:
            with self.subTest(text=text):
                self.assertIn(check, [fired for _, fired in findings(text)])

    def assert_silent(self, check: str, cases: tuple[str, ...]) -> None:
        for text in cases:
            with self.subTest(text=text):
                self.assertNotIn(check, [fired for _, fired in findings(text)])

    def test_reports_the_line_of_the_offence(self):
        self.assertEqual(findings("void offset(int width,\n            bool inward);\n"),
                         [(2, "skeleton-bool-parameter")])
        self.assertEqual(findings("int a;\nint b; // int c;\n"), [(2, "skeleton-commented-code")])

    def test_each_rule_keeps_to_its_part_of_the_tree(self):
        cases = (("float width;\n", "skeleton-float-type", "solver/src/a.cpp", "tests/a.cpp"),
                 ("TEST(a, b);\n", "skeleton-static-registration", "tests/a.cpp", "solver/src/a.cpp"),
                 ("int set_for_testing();\n", "skeleton-test-seam", "solver/src/a.cpp", "tests/a.cpp"),
                 ("#pragma pack()\n", "skeleton-suppression", "solver/src/a.cpp", lint_files.GUARD))
        for text, check, inside, outside in cases:
            with self.subTest(check=check):
                self.assertIn(check, [fired for _, fired in findings(text, inside)])
                self.assertNotIn(check, [fired for _, fired in findings(text, outside)])

    def test_a_named_by_value_bool_parameter_is_refused_whatever_surrounds_it(self):
        self.assert_fires("skeleton-bool-parameter", (
            "void f(bool inward);",
            "void f(bool const inward, int width);",
            "void f(const bool inward);",
            "void f(int width, bool inward = true);",
            "void f(bool inward = defaults(make()).inward, int width = 1);",
            "void f(const bool &inward, int width);",
            "auto const l = [](bool inward) { return inward; };",
            "auto const l = []<typename T>(T value, bool inward) {};",
            "template <typename T = a<b<c>>>\nvoid f(bool inward);",
            "if (values[0] < limit)\n{\n    f([](int a, bool inward) { return a > 0; });\n}"))

    def test_a_bool_that_is_no_parameter_is_not_one(self):
        self.assert_silent("skeleton-bool-parameter", (
            "if (bool const found = find())",
            "while (bool more = next())",
            "for (bool done = false; !done;)",
            "for (bool const flag : flags)",
            "template <int size, bool is_signed = true, typename value>\nstruct s;",
            "std::function<void(bool)> callback;",
            "bool is_convex(int count);",
            "void f(bool& inward);",
            "auto const l = []<typename T, bool wide = true>(T value) {};",
            "template <typename T = a<b<c>>, bool wide = true>\nstruct s;",
            "template <int size = (4 > 2), bool wide = true>\nstruct s;"))

    def test_a_listed_type_taken_by_reference_to_const_or_pointer_to_const_is_refused(self):
        self.assert_fires("skeleton-value-parameter", (
            "void f(int const& count);",
            "void f(const double &factor);",
            "void f(double const&& factor);",
            "void f(unsigned long long const& count);",
            "void f(unsigned  long long\n    const& count);",
            "void f(std::size_t const& count);",
            "void f(std::string_view const& text);",
            "void f(skeleton_solver::vector2 const& anchor);",
            "void f(vector2 const& anchor);",
            "void f(std::span<double const> const& values);",
            "void f(std::span<std::vector<int> const> const& rows);",
            "void f(int const* maybe);",
            "void f(int const* const maybe);",
            "void f(char const& letter);",
            "void f(int count,\n       double const& factor);",
            "void f(double const& = 1.0);",
            "auto const l = [](double const& a, double b) { return a < b; };",
            "std::function<void(int const&)> callback;",
            "enum class policy { first };\nvoid f(policy const& chosen);",
            "using node_id = strong_value<struct node_id_tag, int>;\nvoid f(node_id const& id);",
            "using parent_id = strong_value<struct parent_tag, node_id>;\n"
            "using node_id = skeleton_solver::strong_value<struct node_tag, int>;\nvoid f(parent_id const& id);",
            "using edge_count = int;\nusing edge_total = edge_count;\nvoid f(edge_total const& total);"))

    def test_the_line_of_a_value_parameter_is_the_line_of_its_type(self):
        self.assertEqual(findings("void f(int count,\n       double const& factor);\n"),
                         [(2, "skeleton-value-parameter")])

    def test_a_listed_type_taken_by_value_or_by_mutable_reference_is_allowed(self):
        self.assert_silent("skeleton-value-parameter", (
            "void f(double factor);",
            "void f(double& out);",
            "void f(double&& moved);",
            "void f(int* out);",
            "void f(char const* text);",
            "void f(char const* const text);",
            "void f(std::span<double const> values);",
            "void f(std::string_view text);",
            "void f(std::vector<int> const& values);",
            "void f(std::vector<double> const& values);",
            "void f(std::vector<int>& values, int factor);",
            "void f(title const& text);",
            "void f(interior_point const& point);",
            "using title = strong_value<struct title_tag, std::string>;\nvoid f(title const& text);",
            "void f(std::span<double const>& window);",
            "int const& read_first(std::vector<int> const& values);",
            "enum class kind { first };\nstruct s\n{\n    kind const& get() const;\n};",
            "void f(not_vector2 const& anchor);",
            "void f(other::vector2 const& anchor);"))

    def test_a_const_reference_that_is_no_parameter_is_not_one(self):
        self.assert_silent("skeleton-value-parameter", (
            "void f()\n{\n    double const& first = values[0];\n}",
            "void f()\n{\n    for (double const& value : values)\n    {\n        use(value);\n    }\n}",
            "void f(int count)\n{\n    use([&values] { int const& first = values[0]; });\n}",
            "auto x = static_cast<int const&>(y);",
            "// void f(int const& x);",
            'inline constexpr std::string_view words = "int const& x";'))

    def test_static_state_is_refused_however_it_is_declared(self):
        self.assert_fires("skeleton-mutable-static", (
            "int f()\n{\n    static std::vector<int> cache(size);\n}",
            "struct s\n{\n    int f() const\n    {\n        static int count(start);\n    }\n};",
            "int f()\n{\n    if (ready)\n    {\n        static int count(0);\n    }\n}",
            "auto const l = [] { static int count(0); };",
            "int f()\n{\n    static alignas(8) int count = 0;\n}",
            "int f()\n{\n    int a = 0; static int count{0};\n}",
            "struct s\n{\n    static int count;\n};",
            "static std::array<char const*, 3> names{};"))

    def test_a_constrained_function_s_body_is_still_a_function_body(self):
        self.assert_fires("skeleton-mutable-static", (
            "template <typename T>\nvoid f() requires std::integral<T>\n{\n    static int count(0);\n}",
            "template <typename T>\n    requires (sizeof(T) > 4)\nvoid f()\n{\n    static int count(0);\n}"))

    def test_a_constant_or_a_static_function_is_not_static_state(self):
        self.assert_silent("skeleton-mutable-static", (
            "template <typename T>\n    requires (sizeof(T) > 4)\nstruct s\n{\n    static int read();\n};",
            "template <typename T>\n    requires std::integral<T> && (sizeof(T) < 8) && (sizeof(T) > 1)\n"
            "struct s\n{\n    static int read();\n};",
            "struct s\n{\n    static int read(int seed);\n};",
            "class s\n{\npublic:\n    static s make(int seed);\n};",
            "namespace a\n{\nstatic int read(int);\n}",
            "static int read();",
            "#if defined(A)\nnamespace a\n{\n#endif\nstatic int read();",
            "struct alignas(16) s\n{\n    static int read();\n};",
            "template <typename T>\nstruct s : base<decltype(T{})>\n{\n    static T make();\n};",
            "int f()\n{\n    struct local\n    {\n        static int read();\n    };\n}",
            "static constexpr int limit = 4;",
            "constexpr static int limit = 4;",
            "static char const* const name = nullptr;",
            "static std::vector<int> const rows{};",
            "static_assert(true);",
            "auto const x = static_cast<int>(y);"))

    def test_a_using_enum_declaration_declares_no_enum(self):
        self.assert_silent("skeleton-enum-class", ("using enum kind;", "using  enum\n    kind;", "enum class k { a };"))
        self.assert_fires("skeleton-enum-class", ("enum k { a };", "using a = int;\nenum k { b };"))

    def test_the_digraph_of_a_directive_is_read_as_one(self):
        self.assert_fires("skeleton-suppression", ("  %: pragma warning(disable : 4100)",))
        self.assertEqual(findings("%:pragma once\n", "solver/src/a.h"), [])
        self.assert_fires("skeleton-ambient-header", ("%:include <chrono>",))

    def test_a_comment_is_judged_wherever_it_starts(self):
        self.assert_fires("skeleton-commented-code", ("int f(); // int g();", "int f(); /* int g(); */"))
        self.assert_fires("skeleton-section-comment", ("int f(); // ----",))
        self.assert_silent("skeleton-commented-code", ("int f(); // the oracle's order",))


if __name__ == "__main__":
    unittest.main()
