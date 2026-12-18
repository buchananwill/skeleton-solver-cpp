"""Tests for the raw-pointer rules. `python Scripts/dev.py tooling` runs them."""

from __future__ import annotations

import time
import unittest

import lint_source
import lint_text_rules

HEADER = "solver/src/a.h"
SOURCE = "solver/src/a.cpp"
PROBE_SIZE = 20_000
PROBE_SECONDS = 3.0  # a linear scan of a probe takes a few hundredths of one
PROBES = (
    "int* " * PROBE_SIZE,
    "void f(int* p) {" * PROBE_SIZE,
    "struct s {" * PROBE_SIZE + "int* p;",
    "int* p; }" * PROBE_SIZE,
    "(" * PROBE_SIZE + "int* p",
    "void (*" + "f" * PROBE_SIZE,
    "void (" + "*" * PROBE_SIZE + ")(",
)


def checks(text: str, path: str = SOURCE) -> set[str]:
    found = lint_text_rules.text_findings(path, lint_source.scan(text))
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
            "using callback = std::function<void (*)(int)>;"))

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
            "int f()\n{\n    return (*get())(1);\n}"))

    def test_a_keyword_before_a_parenthesised_dereference_is_not_a_type(self):
        self.assert_checks(set(), (
            "int f()\n{\n    return (*callback)(1);\n}",
            "int f()\n{\n    co_return (*callback)(1);\n}",
            "void f()\n{\n    throw (*maker)(1);\n}",
            "int f(int k)\n{\n    switch (k)\n    {\n    case (*one)(2):\n        return 1;\n    }\n}"))

    def test_a_data_member_is_the_member_rule_s_and_never_also_the_other(self):
        self.assert_checks({"skeleton-raw-pointer-member"}, (
            "struct node\n{\n    node* next{};\n};",
            "struct node\n{\n    node* next = nullptr;\n};",
            "class node\n{\n    int const* items_;\n};",
            "struct node\n{\n    static node* head;\n};",
            "struct node\n{\n    std::vector<node*> children;\n};",
            "struct node\n{\n    char const* name{};\n    int count{};\n};",
            "namespace a\n{\nstruct node\n{\n    node* next{};\n};\n}",
            "void f()\n{\n    struct local\n    {\n        int* p{};\n    };\n}"))
        self.assert_checks({"skeleton-raw-pointer-member"}, ("struct node\n{\n    node* next{};\n};",), HEADER)

    def test_a_member_function_and_a_non_member_alias_are_not_data_members(self):
        self.assert_checks({"skeleton-raw-pointer"}, (
            "struct node\n{\n    node* make();\n};",
            "struct node\n{\n    void take(node* other);\n};",
            "struct node\n{\n    bool operator==(node* other) const;\n};",
            "struct node\n{\n    using handle = node*;\n};",
            "struct node\n{\n    void (*callback)(int);\n};",
            "struct node\n{\n    int* get() const\n    {\n        return nullptr;\n    }\n};",
            "struct node\n{\n    void take()\n    {\n        int* p = nullptr;\n    }\n};",
            "struct node\n{\n    int total = f(static_cast<int*>(nullptr));\n};"))

    def test_the_host_boundary_of_a_header_is_exempt_and_nothing_else_in_it(self):
        self.assert_checks(set(), (
            "void f(int* p);",
            "char const* read_name();",
            "namespace skeleton_solver\n{\nvoid f(void (*callback)(int));\n}",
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
            "inline auto const read = [](int& value) { int* p = &value; return *p; };"), HEADER)

    def test_a_header_outside_solver_and_a_source_have_no_boundary(self):
        for path in (SOURCE, "tests/a.h", "tests/a.cpp", "demo/a.h"):
            with self.subTest(path=path):
                self.assertEqual(checks("void f(int* p);", path), {"skeleton-raw-pointer"})

    def test_a_detail_namespace_of_another_name_is_no_detail(self):
        self.assert_checks(set(), (
            "namespace skeleton_solver::details\n{\nvoid f(int* p);\n}",
            "namespace detail_names\n{\nvoid f(int* p);\n}"), HEADER)

    def test_hostile_text_is_scanned_in_linear_time(self):
        for probe in PROBES:
            with self.subTest(probe=probe[:40], size=len(probe)):
                started = time.perf_counter()
                checks(probe)
                self.assertLess(time.perf_counter() - started, PROBE_SECONDS)


if __name__ == "__main__":
    unittest.main()
