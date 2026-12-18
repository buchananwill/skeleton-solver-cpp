#!/usr/bin/env python3
"""Claude Code PostToolUse hook: format a C++ file as an agent writes it (foundation decision 60).

After a Write or Edit of a C++ file that formatting covers, runs `python Scripts/dev.py format` on that file alone. If
the command does not pass, exits 2 with its output on stderr, so that Claude Code hands the refusal back to the agent.
It is a no-op for every other tool or file, those outside the repository, ignored or vendored among them. A file that a
shell command wrote is caught by `check`.
"""

import json
import subprocess
import sys
from pathlib import Path

# .claude/hooks/format-cpp.py -> repo root is two levels up from .claude/hooks/.
REPO_ROOT = Path(__file__).resolve().parents[2]
SCRIPTS_DIR = REPO_ROOT / "Scripts"


def main() -> int:
    try:
        payload = json.load(sys.stdin)
    except (json.JSONDecodeError, OSError):
        return 0

    if payload.get("tool_name") not in ("Write", "Edit"):
        return 0

    file_path = (payload.get("tool_input") or {}).get("file_path", "")
    sys.path.insert(0, str(SCRIPTS_DIR))
    import lint_files

    path = REPO_ROOT / file_path
    if not lint_files.is_cpp(file_path) or not lint_files.covers(REPO_ROOT, path):
        return 0

    command = [sys.executable, "-B", str(SCRIPTS_DIR / "dev.py"), "format", str(path)]
    done = subprocess.run(command, capture_output=True, text=True, check=False)
    if done.returncode == 0:
        return 0
    print(done.stdout + done.stderr, file=sys.stderr)
    return 2


if __name__ == "__main__":
    sys.exit(main())
