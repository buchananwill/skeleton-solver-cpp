"""The pictures `skeleton_svg` draws of the committed oracle: the picture check and the page `render` writes
(headless demo decisions 15, 16, 33 and 34).

Nothing here starts a program: the caller says how `skeleton_svg` runs, and is told what does not hold.
"""

from __future__ import annotations

import html
import shutil
import xml.etree.ElementTree as ElementTree
from collections.abc import Callable, Sequence
from pathlib import Path
from typing import NamedTuple

from programs import Refusal

ORACLE = "tests/oracle"
INDEX = f"{ORACLE}/index.txt"
ROSTER_SUITES = ("single", "weighted", "holed")
ROSTER_COUNT = 93
SVG_ROOT = "{http://www.w3.org/2000/svg}svg"
PAGE = "index.html"  # what `render` shows the pictures on
# What `skeleton_svg` exits with.
WRITTEN, UNREAD, USAGE, UNWRITTEN = 0, 1, 2, 3

Run = Callable[..., int]  # `skeleton_svg` with these arguments, to its exit code; paths are repository-relative


class Case(NamedTuple):
    suite: str
    name: str
    roster: str
    title: str

    @property
    def case_id(self) -> str:
        return f"{self.suite}_{self.name}"

    @property
    def path(self) -> str:
        return f"{ORACLE}/cases/{self.suite}/{self.name}.case"

    @property
    def picture(self) -> str:
        return f"{self.case_id}.svg"


# -- the cases ---------------------------------------------------------------------------------------------------------


def read_cases(root: Path) -> list[Case]:
    """Every case the committed index names."""
    index = root / INDEX
    if not index.is_file():
        raise Refusal(f"no committed oracle: {INDEX}")
    cases = []
    for line in index.read_text(encoding="utf-8").splitlines():
        if line.startswith("case "):
            _, suite, name, _authority, roster, title = line.split(" ", 5)
            cases.append(Case(suite=suite, name=name, roster=roster, title=title))
    return cases


def roster_cases(cases: Sequence[Case]) -> list[Case]:
    return [case for case in cases if case.suite in ROSTER_SUITES]


def select_cases(cases: Sequence[Case], case_id: str | None) -> list[Case]:
    """The one case named, of any suite, or the roster's."""
    if case_id is None:
        return roster_cases(cases)
    named = [case for case in cases if case.case_id == case_id]
    if not named:
        raise Refusal(f"no case named {case_id}")
    return named


# -- drawing -----------------------------------------------------------------------------------------------------------


def remove_directory(directory: Path) -> None:
    if directory.exists():
        shutil.rmtree(directory)


def empty_directory(directory: Path) -> None:
    remove_directory(directory)
    directory.mkdir(parents=True)


def picture_problem(path: Path) -> str | None:
    """Why the file is no picture, or None when it is one."""
    if not path.is_file():
        return "wrote no file"
    try:
        root = ElementTree.fromstring(path.read_bytes())
    except ElementTree.ParseError as error:
        return f"wrote a file that XML does not read: {error}"
    return None if root.tag == SVG_ROOT else f"wrote a file whose root is {root.tag}, not svg"


def draw_cases(run: Run, root: Path, directory: str, cases: Sequence[Case]) -> list[str]:
    """Each case drawn into the directory, and a problem for each that was not."""
    problems = []
    for case in cases:
        output = f"{directory}/{case.picture}"
        code = run(case.path, output)
        problem = f"exit {code}, not {WRITTEN}" if code != WRITTEN else picture_problem(root / output)
        if problem:
            problems.append(f"{case.case_id}: {problem}")
    return problems


def exit_problems(run: Run, root: Path, directory: str, case: Case) -> list[str]:
    """One call for each non-zero exit; unread input and a wrong usage touch no output."""
    unread = f"{directory}/unread.svg"
    misused = f"{directory}/misused.svg"
    calls = (("unread input", UNREAD, (f"{directory}/absent.case", unread), unread),
             ("wrong usage", USAGE, (case.path, misused, "surplus"), misused),
             ("unwritten output", UNWRITTEN, (case.path, f"{directory}/absent/picture.svg"), None))
    problems = []
    for name, expected, arguments, untouched in calls:
        code = run(*arguments)
        if code != expected:
            problems.append(f"{name}: exit {code}, not {expected}")
        if untouched and (root / untouched).exists():
            problems.append(f"{name}: wrote {untouched}")
    return problems


def check_problems(run: Run, root: Path, directory: str, cases: Sequence[Case]) -> list[str]:
    """The picture check of one preset: the roster drawn and each exit seen."""
    roster = roster_cases(cases)
    if len(roster) != ROSTER_COUNT:
        return [f"the index names {len(roster)} roster cases, not {ROSTER_COUNT}"]
    return [*draw_cases(run, root, directory, roster), *exit_problems(run, root, directory, roster[0])]


def compare_problems(reference: Path, other: Path, cases: Sequence[Case]) -> list[str]:
    """Each case whose two pictures are not byte for byte the same."""
    problems = []
    for case in cases:
        expected, drawn = reference / case.picture, other / case.picture
        missing = [file for file in (expected, drawn) if not file.is_file()]
        if missing:
            problems.append(f"{case.case_id}: no picture at {missing[0]}")
        elif expected.read_bytes() != drawn.read_bytes():
            problems.append(f"{case.case_id}: {drawn} differs from {expected}")
    return problems


# -- the page ----------------------------------------------------------------------------------------------------------


def index_page(cases: Sequence[Case]) -> str:
    """One page that shows what was drawn, each picture under its id, title and roster."""
    sections = [f"<h2>{html.escape(case.case_id)}</h2>\n"
                f"<p>{html.escape(case.title)} (roster: {html.escape(case.roster)})</p>\n"
                f'<img loading="lazy" src="{html.escape(case.picture)}" alt="{html.escape(case.case_id)}">\n'
                for case in cases]
    return ('<!DOCTYPE html>\n<html lang="en">\n<meta charset="utf-8">\n<title>skeleton_svg</title>\n'
            f"{''.join(sections)}</html>\n")
