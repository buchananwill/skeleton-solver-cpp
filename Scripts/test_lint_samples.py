"""Proof that lint owns what it says. `python Scripts/dev.py tooling` runs it."""

from __future__ import annotations

import unittest

import lint_proof
import lint_samples
from test_support import resolved_toolchain
from toolchains import REPOSITORY


def setUpModule() -> None:
    global TOOLCHAIN
    TOOLCHAIN = resolved_toolchain()


def rules_of(*families) -> set[str]:
    return {sample.rule for family in families for sample in family()}


class SampleTest(unittest.TestCase):
    def test_every_named_check_and_text_rule_has_a_sample(self):
        proven = {sample.check for sample in lint_samples.SAMPLES}
        self.assertEqual(lint_proof.configured_checks(REPOSITORY) - proven, set())

    def test_every_rule_owned_in_part_says_what_stays_review_s(self):
        part = rules_of(lint_samples.naming_samples, lint_samples.part_rule_samples, lint_samples.safety_samples,
                        lint_samples.raw_pointer_samples, lint_samples.testing_samples)
        self.assertEqual(set(lint_samples.LEFT_TO_REVIEW), part)
        self.assertEqual(rules_of(lint_samples.layout_samples, lint_samples.whole_rule_samples) & part, set())

    def test_a_conforming_source_that_several_entries_give_is_planted_once(self):
        entry = lint_samples.Sample("LE.R1", "format", "int f();", conforming="int g();\n")
        other = lint_samples.Sample("LE.R2", "format", "int f();", conforming="int g();\n")
        sources = lint_proof.conforming_sources(REPOSITORY, [entry, other])
        self.assertEqual(list(sources.values()), [["LE.R1 format", "LE.R2 format"]])

    def test_a_check_the_configuration_does_not_name_reports_nothing(self):
        source = "int f();\nint f()\n{\n    int x;\n    if (x)\n    {\n        return 1;\n    }\n    return 0;\n}\n"
        fired = lint_proof.plant(TOOLCHAIN, REPOSITORY, lint_proof.Planting(source, lint_samples.SOURCE_PATH))
        self.assertEqual([finding.check for finding in fired if finding.check.startswith("clang-analyzer-")], [])

    def test_every_violating_sample_fires_by_name_and_every_conforming_one_is_silent(self):
        for line in lint_proof.unproven(REPOSITORY, lint_samples.SAMPLES):
            print(f"not yet provable: {line}")
        self.assertEqual(lint_proof.prove(TOOLCHAIN, REPOSITORY, lint_samples.SAMPLES), [])


if __name__ == "__main__":
    unittest.main()
