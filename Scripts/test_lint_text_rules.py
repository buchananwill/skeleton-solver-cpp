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
        self.assertEqual(findings("void f(int count,\n       double const& factor);\n"),
                         [(2, "skeleton-value-parameter")])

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

    def test_a_static_function_at_namespace_scope_is_refused_as_one_and_never_as_static_state(self):
        for text in ("static int count_sides(int corners);", "static inline int count_sides(int corners);",
                     "static constexpr int count_sides(int corners);",
                     "template <typename Value>\nstatic Value twice(Value);",
                     "static bool operator==(point left, point right);", "static decltype(auto) read(int seed);",
                     "namespace a::b\n{\nstatic int count_sides(int corners)\n{\n    return corners;\n}\n}",
                     "extern \"C\"\n{\nstatic int count_sides(int corners);\n}",
                     "#if defined(A)\nnamespace a\n{\n#endif\nstatic int count_sides(int corners);",
                     "static int count(0);", "static std::vector<int> cache(size);"):
            with self.subTest(text=text):
                self.assertEqual({check for _, check in findings(text) if "static" in check},
                                 {"skeleton-static-function"})

    def test_a_static_member_or_local_or_object_is_no_static_function(self):
        self.assert_silent("skeleton-static-function", (
            "struct s\n{\n    static int read(int seed);\n};",
            "class s\n{\npublic:\n    static s make(int seed);\n};",
            "int f()\n{\n    static constexpr int limit = 4;\n    return limit;\n}",
            "int f()\n{\n    static int count(0);\n    return count;\n}",
            "int f()\n{\n    struct local\n    {\n        static int read();\n    };\n}",
            "static constexpr int limit = 4;",
            "static int limit{4};",
            "static int limit = read(4);",
            "static decltype(read(4)) limit = 4;",
            "static_assert(true);",
            "auto const x = static_cast<int>(y);"))

    def test_a_split_suppression_is_refused_at_the_line_where_it_starts(self):
        self.assertEqual(findings("int a;\nint b;\n#pra\\\ngma warning(disable : 4100)\n"),
                         [(3, "skeleton-suppression")])
        self.assertEqual(findings("#define A \\\n    1 \\\n    2\n#\\\npragma pack()\n"), [(4, "skeleton-suppression")])
        self.assert_fires("skeleton-suppression", (
            "_Pra\\\ngma(\"warning(disable : 4100)\")", "int x; // NOL\\\nINT", "int x; // clang-format \\\n off",
            "[[clang::sup\\\npress]] int x;"))

    def test_a_backslash_then_blanks_then_a_newline_splices_as_a_bare_one_does(self):
        self.assert_fires("skeleton-suppression", (
            "#pra\\ \ngma warning(disable : 4100)", "int x; // NOL\\\t\nINT", "_Pra\\ \t \ngma(\"x\")",
            "[[clang::sup\\  \npress]] int x;"))
        self.assertEqual(findings("int a;\n#pra\\ \n\\\ngma warning(disable : 4100)\n"), [(2, "skeleton-suppression")])

    def test_a_split_pragma_once_and_the_guards_stay_silent(self):
        self.assertEqual(findings("#pragma once\n#pragma on\\\nce\n", "solver/src/a.h"), [])
        self.assertEqual(findings("#pra\\\ngma float_control(push)\n", lint_files.GUARD), [])

    def test_only_the_suppression_rule_joins_continuations(self):
        self.assert_silent("skeleton-new-delete", ("int* p = ne\\\nw int;",))
        self.assert_silent("skeleton-enum-class", ("en\\\num k { a };",))

    def test_joined_gives_offsets_in_the_text_it_was_given(self):
        text = "ab\\\ncd\\ \t\n\\\nXY"
        for wanted in "acdXY":
            with self.subTest(wanted=wanted):
                offsets = lint_text_rules.joined(lambda joined, wanted=wanted: iter([joined.index(wanted)]))
                self.assertEqual(list(offsets(text)), [text.index(wanted)])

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
