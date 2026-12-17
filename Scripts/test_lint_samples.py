"""Proof that lint owns what it says: python -m unittest test_lint_samples (from this directory)."""

from __future__ import annotations

import unittest

import lint
import lint_samples
import toolchains
from toolchains import REPOSITORY


def setUpModule() -> None:
    global TOOLCHAIN
    TOOLCHAIN = toolchains.resolve()


def named_checks() -> set[str]:
    """The checks the configuration names; the analyzer also loads core checkers of its own, which report nothing."""
    config = (REPOSITORY / lint.TIDY_CONFIG).read_text(encoding="utf-8")
    listed = config.split("Checks: >-")[1].split("WarningsAsErrors")[0]
    return {name.strip() for name in listed.split(",") if "*" not in name}


class SampleTest(unittest.TestCase):
    def test_every_named_check_and_text_rule_has_a_sample(self):
        rules = {each.check for each in (*lint.CODE_RULES, *lint.COMMENT_RULES, *lint.SOURCE_RULES)}
        rules |= {"skeleton-pragma-once", "skeleton-file-name", "skeleton-unreached-branch", "format"}
        self.assertEqual((named_checks() | rules) - {sample.check for sample in lint_samples.SAMPLES}, set())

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
