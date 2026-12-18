"""What a test run is judged by: the manifest, the executable's list and the reports (foundation decisions 21, 29, 30, 41).

Nothing here runs a program. A run holds when the three name the same tests, each unmarked test completed without
failure, and each known red failed and has an issue note that names it.
"""

from __future__ import annotations

import re
import xml.etree.ElementTree as ElementTree
from collections import Counter
from collections.abc import Iterable, Mapping, Sequence
from pathlib import Path
from typing import NamedTuple

import programs
from programs import Refusal

MANIFEST = Path("tests") / "test_manifest.txt"
LEAK_TEXT = "floating-point environment leaked"  # what the environment listener fails a test with (decision 39)
TEST_NAME = re.compile(r"skeleton(\.[a-z0-9_]+){2,}")
FILTER = re.compile(r"skeleton(\.[a-z0-9_]+)*")
LINE = re.compile(r"(?P<name>\S+)(?: known_red (?P<issue>\S+))?")


class ReportedCase(NamedTuple):
    name: str
    ran: bool
    skipped: bool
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


def read_manifest(root: Path) -> dict[str, str | None]:
    path = root / MANIFEST
    if not path.is_file():
        raise Refusal(f"no manifest: {path}")
    return parse_manifest(path.read_text(encoding="utf-8"))


# -- selection ---------------------------------------------------------------------------------------------------------


def require_filter(filter_: str) -> None:
    if not FILTER.fullmatch(filter_):
        raise Refusal(f"not the leading components of a test name: {filter_}")


def selects(filter_: str | None, name: str) -> bool:
    return filter_ is None or name == filter_ or name.startswith(f"{filter_}.")


def suite_of(name: str) -> str:
    return ".".join(name.split(".")[:2])


def gtest_filter(filter_: str) -> str:
    return f"{filter_}:{filter_}.*"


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


def case_of(suite: str, element: ElementTree.Element) -> ReportedCase:
    failures = tuple(failure.get("message", "") for failure in element.findall("failure"))
    skipped = element.get("result") == "skipped" or element.find("skipped") is not None
    return ReportedCase(f"{suite}.{element.get('name')}", element.get("status") == "run", skipped, failures)


def parse_report(text: str) -> list[ReportedCase]:
    tree = ElementTree.fromstring(text)
    return [case_of(suite.get("name", ""), case) for suite in tree.iter("testsuite") for case in suite.iter("testcase")]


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
    for path in directory.glob("*.xml"):
        path.unlink()


# -- the judgement -----------------------------------------------------------------------------------------------------


def duplicates(names: Iterable[str]) -> list[str]:
    return [name for name, count in Counter(names).items() if count > 1]


def name_problems(selected: Sequence[str], listed: Sequence[str], reported: Sequence[str]) -> list[str]:
    problems = [f"named twice in the executable's list: {name}" for name in duplicates(listed)]
    problems += [f"reported twice: {name}" for name in duplicates(reported)]
    wanted = set(selected)
    problems += [f"in the manifest, not in the executable: {name}" for name in selected if name not in set(listed)]
    problems += [f"in the executable, not in the manifest: {name}" for name in dict.fromkeys(listed) if name not in wanted]
    problems += [f"no report: {name}" for name in selected if name not in set(reported)]
    problems += [f"reported, not in the manifest: {name}" for name in dict.fromkeys(reported) if name not in wanted]
    return problems


def issue_problem(root: Path, name: str, issue: str) -> str | None:
    path = root / issue
    if not programs.is_inside(path, [root]) or not path.is_file():
        return f"{name}: no issue note at {issue}"
    return None if name in path.read_text(encoding="utf-8") else f"{name}: {issue} does not name it"


def case_problems(root: Path, name: str, issue: str | None, case: ReportedCase) -> list[str]:
    if case.skipped:
        return [f"{name}: skipped"]
    if not case.ran:
        return [f"{name}: did not run"]
    if any(LEAK_TEXT in failure for failure in case.failures):
        return [f"{name}: leaked the floating-point environment"]
    if issue is None:
        return [f"{name}: failed: {case.failures[0]}"] if case.failures else []
    if not case.failures:
        return [f"{name}: a known red that passes"]
    return [problem for problem in [issue_problem(root, name, issue)] if problem]


def judge(root: Path, manifest: Mapping[str, str | None], filter_: str | None, listed: Sequence[str],
          reported: Sequence[ReportedCase]) -> Judgement:
    selected = [name for name in manifest if selects(filter_, name)]
    if not selected:
        return Judgement(0, (), (f"the filter selects no test of the manifest: {filter_}",))
    problems = name_problems(selected, [name for name in listed if selects(filter_, name)], [c.name for c in reported])
    problems += [f"disabled: {name}" for name in listed if selects(filter_, name) and "DISABLED_" in name]
    cases = {case.name: case for case in reported}
    present = [name for name in selected if name in cases]
    for name in present:
        problems += case_problems(root, name, manifest[name], cases[name])
    red = tuple(name for name in present if manifest[name] is not None and cases[name].failures)
    passed = sum(manifest[name] is None and cases[name].ran and not cases[name].skipped and not cases[name].failures
                 for name in present)
    return Judgement(passed, red, tuple(problems))
