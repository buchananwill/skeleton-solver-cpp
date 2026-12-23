"""Tests that each stage row the oracle's reviewed list of unreached blocks cites is in the manifest (single-loop proof
decision 5). `python Scripts/dev.py tooling` runs them.
"""

from __future__ import annotations

import re
import unittest

import judging
from toolchains import REPOSITORY

UNREACHED = REPOSITORY / "tools" / "oracle" / "solve_unreached.mjs"


class UnreachedRowTest(unittest.TestCase):
    def test_every_cited_stage_row_is_in_the_manifest(self) -> None:
        text = UNREACHED.read_text(encoding="utf-8")
        cited = re.findall(r"group\(\s*STAGE_TEST,\s*'([^']+)'", text)
        self.assertEqual(len(cited), len(re.findall(r"group\(\s*STAGE_TEST\b", text)), "a citation this cannot read")
        self.assertNotEqual(cited, [])
        self.assertEqual(sorted(set(cited) - set(judging.read_manifest(REPOSITORY))), [])


if __name__ == "__main__":
    unittest.main()
