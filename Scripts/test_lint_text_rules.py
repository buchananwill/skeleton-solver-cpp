"""Tests for lint's own text rules. `python Scripts/dev.py tooling` runs them."""

from __future__ import annotations

import unittest

import lint_files
import lint_text_rules


def findings(text: str, path: str = "solver/src/a.cpp") -> list[tuple[int, str]]:
    found = lint_text_rules.text_findings(path, text)
    return sorted({(finding.line, finding.check) for finding in found})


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
                 ("#pragma float_control(push)\n", "skeleton-suppression", "solver/src/a.cpp", lint_files.GUARD),
                 ('#pragma GCC optimize("fp-contract=fast")\n', "skeleton-suppression", "tests/probes/pun_field.cpp",
                  lint_files.UNITY_PROBE))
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

    def test_every_rule_joins_continuations(self):
        self.assert_fires("skeleton-new-delete", ("int* p = ne\\\nw int;",))
        self.assert_fires("skeleton-enum-class", ("en\\\num kind { one };",))
        self.assert_fires("skeleton-float-type", ("flo\\\nat narrow(double value);",))
        self.assert_fires("skeleton-static-function", ("stat\\\nic int twice(int value);",))
        self.assertEqual(findings("int a;\nint b;\nen\\\num kind { one };\n"), [(3, "skeleton-enum-class")])

    def test_a_directive_is_read_as_translation_leaves_it(self):
        pragma = ' pragma clang diagnostic ignored "-Wshadow"'
        for text in ("%\\\n:" + pragma, "#/*\n*/" + pragma, "%:/*\n\n*/" + pragma):
            with self.subTest(text=text):
                self.assertEqual(findings("int a;\n" + text), [(2, "skeleton-suppression")])

    def test_token_pasting_is_refused_as_it_can_spell_a_suppression(self):
        self.assert_fires("skeleton-suppression", ("#define SKELETON_SOLVER_JOIN(a, b) a##b",
                                                   "#define SKELETON_SOLVER_JOIN(a, b) a%:%:b"))

    def test_a_guard_holds_its_floating_point_pragmas_and_no_other(self):
        allowed = ("#pragma float_control(precise, on)", "#pragma clang fp contract(off) reassociate(off)",
                   "#pragma fp_contract(off)", "#pragma GCC push_options", "#pragma GCC pop_options",
                   '#pragma GCC optimize("fp-contract=off")')
        refused = ('#pragma clang diagnostic ignored "-Wshadow"', "#pragma warning(disable : 4100)",
                   '#pragma GCC diagnostic ignored "-Wshadow"', "#pragma clang system_header")
        for guard in lint_files.GUARDS:
            for text in allowed:
                with self.subTest(guard=guard, text=text):
                    self.assertEqual(findings(text, guard), [])
            for text in refused:
                with self.subTest(guard=guard, text=text):
                    self.assertEqual(findings(text, guard), [(1, "skeleton-suppression")])

    def test_an_unnamed_namespace_is_refused_whatever_attributes_it_has(self):
        self.assert_fires("skeleton-anonymous-namespace", (
            "namespace[[]]\n{\n}", 'namespace __attribute__((visibility("hidden"))) {}',
            "namespace [[gnu::visibility(\"hidden\")]] {}", "namespace __declspec(dllexport) {}"))
        self.assert_silent("skeleton-anonymous-namespace", (
            "namespace [[deprecated]] old_names\n{\n}", "namespace __attribute__((unused)) a {}"))

    def test_a_name_that_disables_a_test_is_refused_in_a_string_and_not_in_a_comment(self):
        path = "tests/a.cpp"
        self.assertEqual(findings('add_test("skeleton.a.DISABLED_x", body);', path), [(1, "skeleton-hidden-red")])
        self.assertEqual(findings("int a; // never DISABLED_\n", path), [])

    def test_an_unqualified_standard_sort_is_refused_and_a_member_or_another_name_is_not(self):
        self.assert_fires("skeleton-unstable-sort", ("sort(values.begin(), values.end());",
                                                     "nth_element(first, middle, last);"))
        self.assert_silent("skeleton-unstable-sort", ("values.sort();", "items->sort();", "sort_stably(items, less);",
                                                      "detail::sort(items);"))

    def test_a_declaration_named_like_a_sort_is_none_and_a_call_after_a_keyword_is_one(self):
        self.assert_silent("skeleton-unstable-sort", (
            "struct s\n{\n    void sort();\n};", "int& sort(items& values);",
            "std::vector<int> sort(std::vector<int> values);", "item* nth_element(item* first, int count);"))
        self.assert_fires("skeleton-unstable-sort", (
            "return sort(first, last);", "else sort(first, last);", "if (a && sort(first, last))"))

    def test_a_continuation_within_a_raw_literal_hides_nothing_after_it(self):
        text = 'auto s = R"( )\\\n" /* )";\nint* p = new int;\n'
        self.assertIn((3, "skeleton-new-delete"), findings(text))
        self.assertIn((3, "skeleton-raw-pointer"), findings(text))

    def test_the_digraph_of_token_pasting_at_the_start_of_a_line_is_still_read(self):
        self.assert_fires("skeleton-suppression", ("#define SKELETON_SOLVER_JOIN(a, b) a /*\n*/%:%: b",))

    def test_a_static_member_of_a_macro_that_opens_a_class_is_no_finding(self):
        macro = "#define SKELETON_SOLVER_NODE(Name) \\\n    struct Name \\\n    { \\\n        %s \\\n    }\n"
        self.assertEqual(findings(macro % "static auto tie(Name& object);"), [])

    def test_a_narrow_or_extended_literal_is_refused_in_solver(self):
        self.assert_fires("skeleton-float-type", tuple(f"auto const x = {literal} * width;" for literal in
                          ("1.0f", "1.F", ".5f", "1e5f", "1.0L", "1'000.0l", "0x1p3f", "0x1.8p+1L")))
        self.assert_silent("skeleton-float-type", tuple(f"auto const x = {literal};" for literal in
                           ("1.0", "1L", "0x1F", "0xFFL", "1'000", "0x1p-30", "1e5")))

    def test_what_is_computed_through_the_platform_s_maths_is_refused(self):
        self.assert_fires("skeleton-platform-math", ("auto a = std::arg(z);", "auto p = std::polar(r, t);",
                                                     "double j = std::cyl_bessel_j(n, x);",
                                                     "double e = std::expint(x);", "#include <complex>",
                                                     "std::complex<double> z;"))
        self.assert_silent("skeleton-platform-math", ("double a = std::abs(x);", "int arg(int index);"))

    def test_a_constant_whose_type_holds_a_parenthesis_is_not_static_state(self):
        self.assert_silent("skeleton-mutable-static", (
            "int f()\n{\n    static std::array<int, sizeof(long)> const sizes{};\n}",
            "int f()\n{\n    static std::function<void(int)> const hook = g;\n}",
            "static decltype(read(4)) const limit = 4;"))
        self.assert_fires("skeleton-mutable-static", (
            "int f()\n{\n    static std::function<void(int)> hook = g;\n}",))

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
