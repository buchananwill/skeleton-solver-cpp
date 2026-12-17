"""Tests for the edit hook, run in a throwaway copy of the tools: python -m unittest test_format_hook (from here)."""

from __future__ import annotations

import json
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

import lint
import toolchains
from toolchains import REPOSITORY

HOOK = Path(".claude") / "hooks" / "format-cpp.py"
UNFORMATTED = b"int  f();\n"


class FormatHookTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = tempfile.TemporaryDirectory()
        cls.base = Path(cls.tmp.name)
        cls.root = cls.base / "repository"
        (cls.root / "Scripts").mkdir(parents=True)
        (cls.root / HOOK.parent).mkdir(parents=True)
        for name in (lint.FORMAT_CONFIG, lint.TIDY_CONFIG, HOOK):
            shutil.copy(REPOSITORY / name, cls.root / name)
        for script in (REPOSITORY / "Scripts").glob("*.py"):
            shutil.copy(script, cls.root / "Scripts" / script.name)
        (cls.root / ".gitignore").write_bytes(b"/build/\n__pycache__/\n")
        toolchains.git(cls.root, "init", "-q")

    @classmethod
    def tearDownClass(cls):
        cls.tmp.cleanup()

    def edit(self, path: Path, tool: str = "Write") -> tuple[int, str, bytes]:
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(UNFORMATTED)
        payload = json.dumps({"tool_name": tool, "tool_input": {"file_path": str(path)}})
        done = subprocess.run([sys.executable, "-B", str(self.root / HOOK)], input=payload, capture_output=True,
                              text=True, check=False)
        return done.returncode, done.stderr, path.read_bytes()

    def test_formats_the_covered_file_that_was_written_or_edited(self):
        for tool in ("Write", "Edit"):
            with self.subTest(tool=tool):
                self.assertEqual(self.edit(self.root / "solver" / "src" / "a.cpp", tool), (0, "", b"int f();\n"))

    def test_leaves_what_formatting_does_not_cover(self):
        cases = ((self.root / "build" / "b.cpp", "Write"),
                 (self.root / "tests" / "third_party" / "googletest" / "src" / "c.cpp", "Write"),
                 (self.root / "notes.txt", "Write"), (self.base / "outside.cpp", "Write"),
                 (self.root / "solver" / "src" / "d.cpp", "Read"))
        for path, tool in cases:
            with self.subTest(path=path.name, tool=tool):
                self.assertEqual(self.edit(path, tool), (0, "", UNFORMATTED))

    def test_hands_a_refusal_back(self):
        refused = self.root / "solver" / "src" / "e.hpp"
        try:
            code, errors, written = self.edit(refused)
        finally:
            refused.unlink()
        self.assertEqual((code, written), (2, UNFORMATTED))
        self.assertIn("refused: C++ files are .h and .cpp: solver/src/e.hpp", errors)
        self.assertIn("format: INCOMPLETE", errors)


if __name__ == "__main__":
    unittest.main()
