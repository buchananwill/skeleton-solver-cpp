"""What a test run is judged by: the manifest, the executable's list and the reports (foundation decisions 21, 29, 30, 41).

Nothing here runs a program. A run holds when the three name the same tests, each unmarked test completed without
failure, and each known red failed and has an issue note that names it.
"""

from __future__ import annotations

import re
import xml.etree.ElementTree as ElementTree
from collections import Counter
from collections.abc import Iterable, Mapping, Sequence
from enum import Enum, auto
from pathlib import Path
from typing import NamedTuple

import programs
from programs import Refusal

MANIFEST = Path("tests") / "test_manifest.txt"
REPORT_DIRECTORY = "test_reports"  # under a preset's build directory, where run_suite.cmake publishes <suite>.xml
REPORT_PATTERNS = ("*.xml", "*.xml.pending")
LEAK_TEXT = "floating-point environment leaked"  # what the environment listener fails a test with (decision 39)
COMPONENT = r"[a-z0-9_]+"
TEST_NAME = re.compile(rf"skeleton(\.{COMPONENT}){{2,}}")
FILTER = re.compile(rf"skeleton(\.{COMPONENT})*")
LINE = re.compile(r"(?P<name>\S+)(?: known_red (?P<issue>\S+))?")
ISSUE_NOTE = re.compile(r"Notes/(?:[^/\s]+/)*ISSUE-[^/\s]+\.md")


class CaseState(Enum):
    RAN = auto()
    SKIPPED = auto()
    NOT_RUN = auto()


class ReportedCase(NamedTuple):
    name: str
    state: CaseState
    failures: tuple[str, ...]


class Judgement(NamedTuple):
    passed: int
    red: tuple[str, ...]
    problems: tuple[str, ...]


# -- the manifest ------------------------------------------------------------------------------------------------------


def parse_manifest(text: str) -> dict[str, str | None]:
    """Each test name with its issue note, or None when it is not a known red, in the manifest's order."""
    manifest: dict[str, str | None] = {}
    for number, raw in enumerate(text.splitlines(), 1):
        line = raw.split("#", 1)[0].strip()
        if not line:
            continue
        parsed = LINE.fullmatch(line)
        if not parsed or not TEST_NAME.fullmatch(parsed["name"]):
            raise Refusal(f"{MANIFEST}:{number}: not a test line: {line}")
        if parsed["name"] in manifest:
            raise Refusal(f"{MANIFEST}:{number}: {parsed['name']} is listed twice")
        manifest[parsed["name"]] = parsed["issue"]
    return manifest


def read_manifest_text(path: Path) -> dict[str, str | None]:
    if not path.is_file():
        raise Refusal(f"no manifest: {path}")
    return parse_manifest(path.read_text(encoding="utf-8"))


def read_manifest(root: Path) -> dict[str, str | None]:
    return read_manifest_text(root / MANIFEST)


# -- selection ---------------------------------------------------------------------------------------------------------


def require_filter(filter_: str) -> None:
    if not FILTER.fullmatch(filter_):
        raise Refusal(f"not the leading components of a test name: {filter_}")


def select(filter_: str | None, names: Iterable[str]) -> list[str]:
    """The names a filter of leading components selects, in their order; every name for no filter."""
    return [name for name in names if filter_ is None or name == filter_ or name.startswith(f"{filter_}.")]


def suite_of(name: str) -> str:
    return ".".join(name.split(".")[:2])


# -- the executable's list and the reports -----------------------------------------------------------------------------


def listed_names(output: str) -> list[str]:
    """The full names `--gtest_list_tests` prints: a suite line ends in a dot, and its tests follow, indented."""
    names: list[str] = []
    suite = ""
    for line in output.splitlines():
        text = line.split("#", 1)[0].strip()
        if line.startswith(" "):
            names.append(f"{suite}{text}")
        elif text.endswith("."):
            suite = text
    return names


def state_of(element: ElementTree.Element) -> CaseState:
    if element.get("result") == "skipped" or element.find("skipped") is not None:
        return CaseState.SKIPPED
    return CaseState.RAN if element.get("status") == "run" else CaseState.NOT_RUN


def case_of(suite: str, element: ElementTree.Element) -> ReportedCase:
    failures = tuple(failure.get("message", "") for failure in element.findall("failure"))
    return ReportedCase(name=f"{suite}.{element.get('name')}", state=state_of(element), failures=failures)


def parse_report(text: str) -> list[ReportedCase]:
    tree = ElementTree.fromstring(text)
    return [case_of(suite.get("name", ""), case) for suite in tree.iter("testsuite") for case in suite.iter("testcase")]


def report_directory(build_directory: Path) -> Path:
    return build_directory / REPORT_DIRECTORY


def read_reports(directory: Path) -> tuple[list[ReportedCase], list[str]]:
    """Every case of every report in the directory, and a problem for each report that cannot be read."""
    cases: list[ReportedCase] = []
    problems: list[str] = []
    for path in sorted(directory.glob("*.xml")):
        try:
            cases += parse_report(path.read_text(encoding="utf-8"))
        except (ElementTree.ParseError, OSError, UnicodeDecodeError) as error:
            problems.append(f"{path.name} cannot be read: {error}")
    return cases, problems


def clear_reports(directory: Path) -> None:
    """Delete every old report (decision 29)."""
    for path in [found for pattern in REPORT_PATTERNS for found in directory.glob(pattern)]:
        path.unlink()


# -- the judgement -----------------------------------------------------------------------------------------------------


def duplicates(names: Iterable[str]) -> list[str]:
    return [name for name, count in Counter(names).items() if count > 1]


def name_problems(selected: Sequence[str], listed: Sequence[str], reported: Sequence[str]) -> list[str]:
    wanted, in_list, in_reports = set(selected), set(listed), set(reported)
    problems = [f"named twice in the executable's list: {name}" for name in duplicates(listed)]
    problems += [f"reported twice: {name}" for name in duplicates(reported)]
    problems += [f"in the manifest, not in the executable: {name}" for name in selected if name not in in_list]
    problems += [f"in the executable, not in the manifest: {name}" for name in dict.fromkeys(listed) if name not in wanted]
    problems += [f"no report: {name}" for name in selected if name not in in_reports]
    problems += [f"reported, not in the manifest: {name}" for name in dict.fromkeys(reported) if name not in wanted]
    return problems


def issue_problem(root: Path, name: str, issue: str) -> str | None:
    """Why the note at the path is no issue note that names the test, or None when it is one."""
    path = root / issue
    is_note = ISSUE_NOTE.fullmatch(issue) and programs.is_inside(path, [root / "Notes"]) and path.is_file()
    if not is_note:
        return f"{name}: no issue note at {issue}"
    try:
        text = path.read_text(encoding="utf-8")
    except (OSError, UnicodeDecodeError) as error:
        return f"{name}: {issue} cannot be read: {error}"
    names_it = re.search(rf"(?<![A-Za-z0-9_.]){re.escape(name)}(?![A-Za-z0-9_]|\.[a-z0-9_])", text)
    return None if names_it else f"{name}: {issue} does not name it"


def case_problem(root: Path, name: str, issue: str | None, case: ReportedCase) -> str | None:
    """The first way the case does not hold, or None when it does."""
    if case.state is CaseState.SKIPPED:
        return f"{name}: skipped"
    if case.state is CaseState.NOT_RUN:
        return f"{name}: did not run"
    if any(LEAK_TEXT in failure for failure in case.failures):
        return f"{name}: leaked the floating-point environment"
    if issue is None:
        return f"{name}: failed: {case.failures[0]}" if case.failures else None
    if not case.failures:
        return f"{name}: a known red that passes"
    return issue_problem(root, name, issue)


def judge(root: Path, manifest: Mapping[str, str | None], selected: Sequence[str], listed: Sequence[str],
          reported: Sequence[ReportedCase]) -> Judgement:
    """The selected manifest names against the executable's list of them and the reports."""
    problems = name_problems(selected, listed, [case.name for case in reported])
    problems += [f"disabled: {name}" for name in listed if "DISABLED_" in name]
    cases = {case.name: case for case in reported}
    passed = 0
    red: list[str] = []
    for name in (name for name in selected if name in cases):
        problem = case_problem(root, name, manifest[name], cases[name])
        if problem:
            problems.append(problem)
        elif manifest[name] is None:
            passed += 1
        else:
            red.append(name)
    return Judgement(passed=passed, red=tuple(red), problems=tuple(problems))
