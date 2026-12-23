"""The plants against the window's checks (interactive demo exit decision 10): a wrong hash, a failed assertion of the
frame check and a tidy violation.
"""

from __future__ import annotations

import re

import builds
import lint
import programs
import sessions
from gate_sites import (SNAPSHOT, WORK, build_directory, build_target, first_replaced, on, planted, require,
                        require_built, require_fails)
from lint_files import VIEWER_PRESET
from sessions import Session

FRAME_SOURCE = SNAPSHOT / "tests" / "viewer_check" / "main.cpp"
HIDDEN_WINDOW = "!has_window_flag(window.host, SDL_WINDOW_HIDDEN)"  # which a tooling test holds to the tree


def prove_wrong_hash(session: Session) -> None:
    lists = SNAPSHOT / "demo" / "third_party" / "CMakeLists.txt"
    directory = SNAPSHOT / "build" / "wrong_hash"
    edit = lambda text: re.sub(r"SHA256=[0-9a-f]{64}", "SHA256=" + "0" * 64, text, count=1)
    with planted([lists], edit):
        done = builds.run_cmake(session, "-S", str(SNAPSHOT), "--preset", VIEWER_PRESET, "-B", str(directory))
        require(done.returncode != 0 and "hash" in programs.output_of(done).casefold(), "undetected: a wrong hash",
                *sessions.tail_of(done))


def prove_frame_assertion(session: Session) -> None:
    with planted([FRAME_SOURCE], first_replaced(HIDDEN_WINDOW, HIDDEN_WINDOW.removeprefix("!"))):
        require_built("the planted frame check", build_target(session, builds.FRAME_TARGET))
        program = builds.find_target(session, build_directory(SNAPSHOT, VIEWER_PRESET), builds.FRAME_TARGET)
        image = WORK / "planted_frame.png"
        image.parent.mkdir(parents=True, exist_ok=True)
        done = builds.run_built(session, program, str(SNAPSHOT / builds.frame_case().path), str(image))
        require_fails("a failed assertion of the frame check", done, "shown")


def prove_window_tidy(session: Session) -> None:
    with planted([FRAME_SOURCE], lambda text: f"{text}\nint PlantedName();\n"):
        report = lint.window_report(session.toolchain, SNAPSHOT, ())
        require(any(finding.check == "readability-identifier-naming" for finding in report.findings),
                "undetected: a tidy violation in the window's sources")


def prove_window(session: Session) -> str:
    host = on(session, VIEWER_PRESET)
    prove_frame_assertion(host)
    prove_window_tidy(host)
    prove_wrong_hash(host)
    return "a wrong hash, a failed assertion and a tidy violation each fail"
