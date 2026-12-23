"""Tests for `skeleton-duplicate-type`. `python Scripts/dev.py tooling` runs them."""

from __future__ import annotations

import unittest

import lint
import lint_type_names
from lint_waivers import Waiver
from test_support import ScratchRepository, resolved_toolchain, standard_targets


def names(text: str) -> list[tuple[str, int]]:
    return [(each.name, each.line) for each in lint_type_names.definitions("solver/src/a.cpp", text)]


class DefinitionTest(unittest.TestCase):
    def test_names_each_class_and_enum_by_its_namespaces(self):
        cases = (
            ("struct a\n{\n};\n", [("a", 1)]),
            ("namespace n::detail\n{\nclass b final : public c\n{\n};\n}\n", [("n::detail::b", 3)]),
            ("namespace n\n{\nnamespace m\n{\nunion u {};\n}\nenum class e : int { one };\n}\n",
             [("n::m::u", 5), ("n::e", 7)]),
            ("inline namespace v { struct a {}; }\n", [("v::a", 1)]),
            ('extern "C"\n{\nstruct a {};\n}\n', [("a", 3)]),
            ("template <typename T, class U>\nstruct [[nodiscard]] a : base<T>\n{\n};\n", [("a", 2)]),
            ("class SKELETON_API a {};\n", [("a", 1)]),
            ("struct alignas(8) a {};\n", [("a", 1)]),
            ("struct alignas(alignof(double)) a {};\n", [("a", 1)]),
            ("struct __declspec(dllexport) a {};\n", [("a", 1)]),
            ("struct __attribute__((aligned(alignof(double)))) a {};\n", [("a", 1)]),
            ("class SKELETON_API alignas(8) a {};\n", [("a", 1)]),
            ('namespace n __attribute__((visibility("default")))\n{\nstruct a {};\n}\n', [("n::a", 3)]),
            ("namespace __declspec(deprecated) n\n{\nstruct a {};\n}\n", [("n::a", 3)]),
            ("namespace n::inline v\n{\nstruct a {};\n}\n", [("n::v::a", 3)]),
        )
        for text, expected in cases:
            with self.subTest(text=text):
                self.assertEqual(names(text), expected)

    def test_reads_nothing_that_defines_no_type_of_a_namespace(self):
        for text in ("struct a;\n", "enum class a : int;\n", "friend struct a;\n", "using a = int;\n",
                     "template <>\nstruct hash<a>\n{\n};\n", "template <typename T>\nstruct a<T*>\n{\n};\n",
                     "void f()\n{\n    struct a {};\n}\n", "a b{struct_of};\n", "struct a value{};\n",
                     "template <class T>\nvoid f()\n{\n}\n", "struct a make()\n{\n}\n",
                     "#define MAKE struct a {}\n", "// struct a {};\nchar const* b = \"struct a {\";\n"):
            with self.subTest(text=text):
                self.assertEqual(names(text), [])

    def test_reads_the_first_branch_of_each_conditional(self):
        cases = (
            ("#if A\nstruct a {};\n#else\nstruct a {};\n#endif\n", [("a", 2)]),
            ("void f()\n{\n#ifdef A\n    if (x) {\n#else\n    if (y) {\n#endif\n    }\n}\nstruct b {};\n",
             [("b", 10)]),
            ("#if A\n#elif B\n#if C\nstruct c {};\n#else\nstruct d {};\n#endif\n#endif\nstruct e {};\n",
             [("e", 9)]),
        )
        for text, expected in cases:
            with self.subTest(text=text):
                self.assertEqual(names(text), expected)

    def test_a_nested_type_is_its_class_s(self):
        self.assertEqual(names("struct a\n{\n    struct b {};\n};\n"), [("a", 1)])


class TreeTest(ScratchRepository):
    """The shape that crashed two tests (SSC.D472): two libraries, one name, different layouts."""

    FIRST = "demo/document/src/a.cpp"
    SECOND = "demo/interaction/src/b.cpp"

    def setUp(self):
        super().setUp()
        self.write(self.FIRST, "namespace n::detail\n{\nstruct input_line\n{\n    int number;\n};\n}\n")
        self.write(self.SECOND, "namespace n::detail\n{\nstruct input_line\n{\n    long first;\n};\n}\n")

    def found(self, paths: tuple[str, ...] = (), waivers: tuple[Waiver, ...] = ()) -> list[tuple[str, int]]:
        report = lint.lint_paths(resolved_toolchain(), self.root, [str(self.root / path) for path in paths], waivers,
                                 targets=standard_targets())
        return [(each.path, each.line) for each in report.findings
                if each.check in (lint_type_names.CHECK, lint.WAIVER_CHECK)]

    def test_reports_each_definition_and_names_the_other(self):
        report = lint_type_names.duplicate_type_findings(self.root, [self.FIRST, self.SECOND])
        self.assertEqual([(each.path, each.line, each.message) for each in report],
                         [(self.FIRST, 3, f"n::detail::input_line is also defined at {self.SECOND}:3"),
                          (self.SECOND, 3, f"n::detail::input_line is also defined at {self.FIRST}:3")])

    def test_a_run_of_one_file_reads_the_whole_tree(self):
        self.write("solver/src/c.cpp", "int f();\n")
        self.assertEqual(self.found(("solver/src/c.cpp",)), [(self.FIRST, 3), (self.SECOND, 3)])

    def test_a_waiver_stands_in_a_run_of_another_file(self):
        self.write("solver/src/c.cpp", "int f();\n")
        waivers = tuple(Waiver(path, lint_type_names.CHECK, "struct input_line", "planted")
                        for path in (self.FIRST, self.SECOND))
        self.assertEqual(self.found(("solver/src/c.cpp",), waivers), [])

    def test_one_name_in_two_namespaces_is_two_types(self):
        self.write(self.SECOND, "namespace m::detail\n{\nstruct input_line\n{\n};\n}\n")
        self.assertEqual(self.found(), [])


if __name__ == "__main__":
    unittest.main()
