"""Proof that lint owns what it says: python -m unittest test_lint_samples (from this directory)."""

from __future__ import annotations

import unittest

import lint_samples
import toolchains
from toolchains import REPOSITORY


def setUpModule() -> None:
    global TOOLCHAIN
    TOOLCHAIN = toolchains.resolve()


class SampleTest(unittest.TestCase):
    def test_every_named_check_and_text_rule_has_a_sample(self):
        proven = {sample.check for sample in lint_samples.SAMPLES}
        self.assertEqual(lint_samples.owned(REPOSITORY) - proven, set())

    def test_a_check_the_configuration_does_not_name_reports_nothing(self):
        source = "int f();\nint f()\n{\n    int x;\n    if (x)\n    {\n        return 1;\n    }\n    return 0;\n}\n"
        fired = lint_samples.plant(TOOLCHAIN, REPOSITORY, lint_samples.SAMPLES[0], source, "solver/src/sample.cpp")
        self.assertEqual([finding.check for finding in fired if finding.check.startswith("clang-analyzer-")], [])

    def test_every_violating_sample_fires_by_name_and_every_conforming_one_is_silent(self):
        for line in lint_samples.unproven(REPOSITORY, lint_samples.SAMPLES):
            print(f"not yet provable: {line}")
        self.assertEqual(lint_samples.prove(TOOLCHAIN, REPOSITORY, lint_samples.SAMPLES), [])


if __name__ == "__main__":
    unittest.main()
