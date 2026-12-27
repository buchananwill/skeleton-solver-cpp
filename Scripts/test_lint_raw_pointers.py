"""Tests for the raw-pointer rules. `python Scripts/dev.py tooling` runs them."""

from __future__ import annotations

import unittest

import lint_text_rules
from test_support import assert_scanned_in_linear_time

HEADER = "solver/include/skeleton_solver/a.h"
SOURCE = "solver/src/a.cpp"
PROBE_SIZE = 40_000


def probes(size: int) -> tuple[str, ...]:
    return (
        "int* " * size,
        "void f(int* p) {" * size,
        "struct s {" * size + "int* p;",
        "int* p; }" * size,
        "(" * size + "int* p",
        "void (*" + "f" * size,
        "void (" + "*" * size + ")(",
        "void (*" + " " * size,
        "(* " + "a " * size + "int* p",
        "static int f(int);" * size,
        "static int x = 1;" * size,
        "static [[a]] " * size,
        "struct s : " + "a<" * size + ">" * size + " { int* p; };",
        "struct s" + "(" * size + ")" * size + " { int* p; };",
        "struct " + "[[a" * size + " s { int* p; };",
        "[[" * size + "int* p;",
        "template <" * size,
        "decltype(g())* p;" * size,
        "decltype(" * size,
        "int (*table)[3];" * size,
        "else (*h)(1);" * size,
        "struct __declspec(" * size,
        "#pra\\ \n" * size,
        "\\" + " " * size + "x",
        "int* p;\n" * size,
        "template <int a> " * size,
        "#define A\n" * size + "int* p;\n" * size,
        "void(__stdcall* f" * size,
        "static const const " * size,
        "int f(int* p) = delete;\n" * size,
        "requires (" * size + "int* p",
        "#define A int* p\n" * size,
        "a<" * size + ">" * size + " int* p;",
        "int* const " * size,
    )


def checks(text: str, path: str = SOURCE) -> set[str]:
    found = lint_text_rules.text_findings(path, text)
    return {finding.check for finding in found if finding.check.startswith("skeleton-raw-pointer")}


class RawPointerTest(unittest.TestCase):
    def assert_checks(self, expected: set[str], cases: tuple[str, ...], path: str = SOURCE) -> None:
        for text in cases:
            with self.subTest(text=text, path=path):
                self.assertEqual(checks(text, path), expected)

    def test_each_written_pointer_type_is_refused(self):
        self.assert_checks({"skeleton-raw-pointer"}, (
            "void f(int* p);",
            "int* f();",
            "char const* read_name();",
            "void f(T const* p);",
            "void f(std::vector<int>* p);",
            "void f(char** argv);",
            "void f(int* const p);",
            "void f(int const* const* p);",
            "void f(int& value)\n{\n    auto* p = &value;\n}",
            "void f(int& value)\n{\n    int* const p = &value;\n}",
            "using handle = int*;",
            "void f(std::vector<int*> const& values);",
            "auto f(long address) -> int*;",
            "int f(long address)\n{\n    return *reinterpret_cast<int*>(address);\n}",
            "std::function<int*(int)> callback;",
            "int* shared = nullptr;"))

    def test_a_function_pointer_type_is_refused(self):
        self.assert_checks({"skeleton-raw-pointer"}, (
            "void f(void (*callback)(int));",
            "using callback = void (*)(int);",
            "void f(std::vector<int> (*make)());",
            "void f(void (**callbacks)(int));",
            "void f(void (*)(int));",
            "using callback = std::function<void (*)(int)>;",
            "int& (*make)();",
            "int&& (*make)();",
            "int (*table)[3];",
            "void f(int (*table)[3]);",
            "using row = int (*)[3];",
            "decltype(g())* p;",
            "decltype(g(h(i)))* p;",
            "void f(decltype(g())* p);"))

    def test_what_spells_no_pointer_type_passes(self):
        self.assert_checks(set(), (
            "int f(int a, int b)\n{\n    return a * b;\n}",
            "int f(int a)\n{\n    return a / 2 * 3;\n}",
            "int f(std::unique_ptr<int> const& p)\n{\n    return *p;\n}",
            "int f(std::unique_ptr<std::unique_ptr<int>> const& p)\n{\n    return **p;\n}",
            "int operator*(s const& left, int factor);",
            "s& operator*=(s& left, int factor);",
            "struct s\n{\n    int total{};\n    int f() const\n    {\n        return (*this).total;\n    }\n};",
            "auto const l = [*this] { return 1; };",
            "int f(int s::* member);",
            "int f(s const& self)\n{\n    return self.*member + self->*member;\n}",
            "void f(void (&callback)(int));",
            "void f(std::optional<std::reference_wrapper<int>> const& chosen);",
            "int f()\n{\n    return (*get())(1);\n}",
            "int f(int a, int b)\n{\n    return (a)*b;\n}"))

    def test_a_keyword_before_a_parenthesised_dereference_is_not_a_type(self):
        self.assert_checks(set(), (
            "int f()\n{\n    return (*callback)(1);\n}",
            "int f()\n{\n    co_return (*callback)(1);\n}",
            "void f()\n{\n    throw (*maker)(1);\n}",
            "int f(int k)\n{\n    switch (k)\n    {\n    case (*one)(2):\n        return 1;\n    }\n}",
            "int f()\n{\n    co_await (*g)(1);\n}",
            "int f(bool a)\n{\n    if (a)\n    {\n        return 1;\n    }\n    else (*h)(1);\n}",
            "bool f(bool a)\n{\n    return a and (*h)(1);\n}",
            "bool f(bool a)\n{\n    return a or (*h)[1];\n}",
            "int f()\n{\n    return sizeof (*p)(1);\n}",
            "int f()\n{\n    return alignof (*p)(1);\n}",
            "void f()\n{\n    delete (*p)[1];\n}",
            "int f(bool a)\n{\n    return not (*h)(1);\n}"))

    def test_a_data_member_is_the_member_rule_s_and_never_also_the_other(self):
        self.assert_checks({"skeleton-raw-pointer-member"}, (
            "struct node\n{\n    void (*callback)(int);\n};",
            "struct node\n{\n    int& (*make)();\n};",
            "struct node\n{\n    int (*table)[3];\n};",
            "struct node\n{\n    int* items[8];\n};",
            "struct node\n{\n    decltype(f())* next;\n};",
            "struct __declspec(dllexport) node\n{\n    node* next{};\n};",
            "struct [[nodiscard]] __attribute__((visibility(\"default\"))) node\n{\n    node* next{};\n};",
            "struct SKELETON_API(solver) node\n{\n    node* next{};\n};",
            "struct alignas(sizeof(int)) node\n{\n    node* next{};\n};",
            "struct node\n{\n    node* next{};\n};",
            "struct node\n{\n    node* next = nullptr;\n};",
            "class node\n{\n    int const* items_;\n};",
            "struct node\n{\n    static node* head;\n};",
            "struct node\n{\n    std::vector<node*> children;\n};",
            "struct node\n{\n    char const* name{};\n    int count{};\n};",
            "namespace a\n{\nstruct node\n{\n    node* next{};\n};\n}",
            "void f()\n{\n    struct local\n    {\n        int* p{};\n    };\n}"))
        self.assert_checks({"skeleton-raw-pointer-member"}, (
            "struct node\n{\n    node* next{};\n};",
            "struct node\n{\n    void (*callback)(int);\n};",
            "struct __declspec(dllexport) node\n{\n    node* next{};\n};"), HEADER)

    def test_a_member_function_an_alias_a_body_and_a_call_in_an_initialiser_are_no_data_member(self):
        self.assert_checks({"skeleton-raw-pointer"}, (
            "struct node\n{\n    node* make();\n};",
            "struct node\n{\n    void take(node* other);\n};",
            "struct node\n{\n    bool operator==(node* other) const;\n};",
            "struct node\n{\n    using handle = node*;\n};",
            "struct node\n{\n    typedef void (*callback)(int);\n};",
            "struct node\n{\n    void (*make(node* other))(int);\n};",
            "struct node\n{\n    int* get() const\n    {\n        return nullptr;\n    }\n};",
            "struct node\n{\n    void take()\n    {\n        int* p = nullptr;\n    }\n};",
            "struct node\n{\n    int total = f(static_cast<int*>(nullptr));\n};"))

    def test_the_host_boundary_of_a_header_is_exempt_and_nothing_else_in_it(self):
        self.assert_checks(set(), (
            "void f(int* p);",
            "char const* read_name();",
            "namespace skeleton_solver\n{\nvoid f(void (*callback)(int));\n}",
            "void (*get_hook(int* p))(int);",
            "namespace skeleton_solver\n{\nint* make(char const* text);\n}",
            "struct host\n{\n    int* find(int* from);\n};",
            "inline int read(int const* p);",
            "extern \"C\"\n{\nint* c_make();\n}",
            "inline int read(int const* p)\n{\n    return 0;\n}"), HEADER)
        self.assert_checks({"skeleton-raw-pointer"}, (
            "namespace skeleton_solver::detail\n{\nvoid f(int* p);\n}",
            "namespace skeleton_solver\n{\nnamespace detail\n{\nvoid f(int* p);\n}\n}",
            "namespace detail::more\n{\nvoid f(int* p);\n}",
            "inline int f(int& value)\n{\n    int* p = &value;\n    return *p;\n}",
            "using handle = int*;",
            "int* shared = nullptr;",
            "inline void (*hook)(int) = nullptr;",
            "inline int (*table)[3] = nullptr;",
            "typedef void (*callback)(int);",
            "struct host\n{\n    typedef void (*callback)(int);\n};",
            "inline auto const read = [](int& value) { int* p = &value; return *p; };"), HEADER)

    def test_a_header_outside_solver_include_and_a_source_have_no_boundary(self):
        for path in (SOURCE, "solver/src/a.h", "tests/a.h", "tests/a.cpp", "demo/a.h"):
            with self.subTest(path=path):
                self.assertEqual(checks("void f(int* p);", path), {"skeleton-raw-pointer"})

    def test_a_declarator_is_read_whatever_stands_inside_it(self):
        self.assert_checks({"skeleton-raw-pointer"}, (
            "void g(void (*const callback)(int));",
            "void h(void (*&callback)(int));",
            "void f(void(__stdcall* callback)(int));",
            "void (*const table[2])(int);",
            "__typeof__(f())* next;",
            "__typeof(f())* next;",
            "__decltype(f())* next;"))
        self.assert_checks({"skeleton-raw-pointer-member"}, (
            "struct s\n{\n    void(__stdcall* callback)(int);\n};",
            "struct s\n{\n    void(CALLBACK* callback)(int);\n};",
            "struct s\n{\n    void (*const callback)(int);\n};",
            "struct s\n{\n    __typeof__(f())* next;\n};",
            "struct s\n{\n    __typeof(f())* next;\n};",
            "struct s\n{\n    __decltype(f())* next;\n};"))

    def test_a_comparison_or_a_shift_before_a_dereference_is_no_type(self):
        self.assert_checks(set(), (
            "int f()\n{\n    return limit > (*sizes)[0];\n}",
            "int f()\n{\n    return limit >> (*shift)(1);\n}"))
        self.assert_checks({"skeleton-raw-pointer"}, ("std::vector<std::vector<int>> (*make)();",))

    def test_an_object_initialised_in_parentheses_is_not_at_the_boundary(self):
        self.assert_checks({"skeleton-raw-pointer"}, (
            "inline int* const shared(nullptr);",
            "inline std::vector<int*> const table(4);",
            "template <typename T>\ninline T* const registry(nullptr);",
            "inline int* shared(&value);",
            "inline int* const chosen(other);",
            "inline constexpr int* shared(other);",
            "inline constexpr std::array<int*, 2> table(make_table());"), HEADER)
        self.assert_checks(set(), (
            "constexpr int* find(int* from) noexcept;",
            "constexpr int* find(int* from)\n{\n    return from;\n}",
            "int* find(other);"), HEADER)

    def test_a_macro_s_pointer_type_takes_no_exemption_from_the_declaration_after_it(self):
        macro = "#define SKELETON_SOLVER_AS_POINTER(x) reinterpret_cast<int*>(x)\n"
        for text in (macro + "int read(long address);", macro + "int value = 0;",
                     "#define SKELETON_SOLVER_AS_POINTER(x) \\\n    reinterpret_cast<int*>(x)\nint read();",
                     "struct s\n{\n" + macro + "    int total{};\n};"):
            with self.subTest(text=text):
                self.assertEqual(checks(text, HEADER), {"skeleton-raw-pointer"})

    def test_a_macro_that_opens_a_class_is_read_as_the_class_it_writes(self):
        macro = "#define SKELETON_SOLVER_NODE(Name) \\\n    struct Name \\\n    { \\\n        %s \\\n    }\n"
        self.assert_checks({"skeleton-raw-pointer-member"}, (macro % "Name* next{};",))

    def test_a_macro_without_braces_in_a_class_body_declares_its_member(self):
        self.assert_checks({"skeleton-raw-pointer-member"}, (
            "struct s\n{\n#define SKELETON_SOLVER_FIELD int* next;\n};",
            "class s\n{\n#define SKELETON_SOLVER_FIELD(Name) int* Name{}\n    int total{};\n};"), HEADER)

    def test_a_requires_clause_is_no_initialiser(self):
        self.assert_checks(set(), (
            "template <typename T>\n    requires(!std::is_void_v<T>)\nvoid f(T* p);",
            "template <typename T>\n    requires(sizeof(T) > 1)\nvoid f(T* p);",
            "template <typename T>\n    requires std::integral<T> && (sizeof(T) > sizeof(decltype(g(h(T{})))))\n"
            "void f(T* p);",
            "template <typename T>\nvoid f(T* p)\n    requires(sizeof(T) > 1);"), HEADER)

    def test_a_detail_namespace_of_another_name_is_no_detail(self):
        self.assert_checks(set(), (
            "namespace skeleton_solver::details\n{\nvoid f(int* p);\n}",
            "namespace detail_names\n{\nvoid f(int* p);\n}"), HEADER)

    def test_the_c_interface_has_the_host_boundary_of_a_public_header(self):
        for path in ("bindings/bevy/shim/skeleton_solver_c.h", "bindings/bevy/shim/skeleton_solver_c.cpp"):
            with self.subTest(path=path):
                self.assert_checks(set(), (
                    "extern \"C\"\n{\nint* c_make(char const* text) noexcept;\n}",
                    "extern \"C\"\n{\nvoid c_free(int* p) noexcept\n{\n}\n}"), path)
                self.assert_checks({"skeleton-raw-pointer"}, (
                    "namespace skeleton_solver::detail::c_interface\n{\nint* to_handle(int* object);\n}",
                    "extern \"C\"\n{\nvoid c_fill(int* out) noexcept\n{\n    int* next = out;\n}\n}"), path)
        self.assertEqual(checks("void f(int* p);", "bindings/bevy/src/a.cpp"), {"skeleton-raw-pointer"})

    def test_hostile_text_is_scanned_in_linear_time(self):
        assert_scanned_in_linear_time(self, probes, PROBE_SIZE, checks)


if __name__ == "__main__":
    unittest.main()
