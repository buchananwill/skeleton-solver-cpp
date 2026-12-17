"""Rule serials: the ruleset registry, the statement and detail grammar, citation checks and ruleset verification.

A rule id is `<CODE>.R<n>`. A statement is a list item opening `**[<CODE>.R<n> <label>]**`, optionally followed by
`*(enforced)*`, `*(retired)*` or `*(retired: <CODE>.R<m>)*`; its extent is the item and everything indented under it.
A detail block is a heading whose text is exactly `[<CODE>.R<n> <label>]`, running to the next heading of the same or a
higher level. A ruleset's files are its skill's SKILL.md plus every .md under its references/.
"""

from __future__ import annotations

import re
from collections.abc import Iterator
from dataclasses import dataclass, field
from pathlib import Path

from journal_model import JournalError

RULESET_REGISTRY = Path("Notes") / "meta" / "ruleset-registry.md"
CLANG_RULES = Path("Source") / ".clang-rules"
CLANG_STYLE_RULESET = "skeleton-solver-style"

_CODE = r"[A-Z]{2,5}"
RULE_ID = re.compile(rf"^(?P<code>{_CODE})\.R(?P<num>\d+)$")
LABEL = re.compile(r"^[a-z0-9]+(?:-[a-z0-9]+)*$")
MAX_LABEL_WORDS = 4
STATEMENT = re.compile(
    rf"^(?P<indent>\s*)[-*+] \*\*\[(?P<code>{_CODE})\.R(?P<num>\d+) (?P<label>[^\]\s]+)\]\*\*"
    rf"(?:\s+\*\((?P<flag>enforced|retired)(?::\s*(?P<successor>{_CODE}\.R\d+))?\)\*)?"
)
DETAIL = re.compile(rf"^(?P<hashes>#{{1,6}}) \[(?P<code>{_CODE})\.R(?P<num>\d+) (?P<label>[^\]\s]+)\]\s*$")
HEADING = re.compile(r"^(?P<hashes>#{1,6}) ")
FENCE = re.compile(r"^\s*(```|~~~)")
CITATION = re.compile(rf"(?<![\w.])(?P<code>{_CODE})\.R(?P<num>\d+)\b(?:[ \t]+(?P<label>[a-z0-9]+(?:-[a-z0-9]+)*))?")
REGISTRY_ROW = re.compile(rf"^\|\s*(?P<code>{_CODE})\s*\|\s*(?P<skill>[a-z0-9-]+)\s*\|\s*(?P<scope>project|user)\s*\|"
                          r"\s*(?P<path>[^|]+?)\s*\|\s*$")
SENTENCE_END = re.compile(r"(?<=[.!?])\s")
NESTED_ITEM = re.compile(r"^(?:[-*+]|\d+\.)\s")


@dataclass
class RulesetRow:
    code: str
    skill: str
    scope: str
    path: str

    def directory(self, repo_root: Path) -> Path:
        path = Path(self.path).expanduser()
        return path if path.is_absolute() else repo_root / path


@dataclass
class Statement:
    code: str
    number: int
    label: str
    flag: str | None
    successor: str | None
    path: Path
    start: int
    lines: list[str]

    @property
    def id(self) -> str:
        return f"{self.code}.R{self.number}"

    @property
    def retired(self) -> bool:
        return self.flag == "retired"

    @property
    def enforced(self) -> bool:
        return self.flag == "enforced"

    def first_sentence(self) -> str:
        """The statement's opening sentence, joined across its wrapped lines and stopping at a nested item."""
        m = STATEMENT.match(self.lines[0])
        words = [self.lines[0][m.end() if m else 0:].strip()]
        for line in self.lines[1:]:
            stripped = line.strip()
            if not stripped or NESTED_ITEM.match(stripped):
                break
            words.append(stripped)
        text = " ".join(w for w in words if w)
        parts = SENTENCE_END.split(text, maxsplit=1)
        return parts[0] if parts else text


@dataclass
class Detail:
    code: str
    number: int
    label: str
    path: Path
    start: int
    lines: list[str]


@dataclass
class Ruleset:
    row: RulesetRow
    directory: Path
    statements: list[Statement] = field(default_factory=list)
    details: list[Detail] = field(default_factory=list)
    foreign: list[tuple[Path, int, str]] = field(default_factory=list)  # anchors naming another ruleset's code

    def files(self) -> list[Path]:
        skill = self.directory / "SKILL.md"
        references = sorted((self.directory / "references").rglob("*.md")) if (self.directory / "references").is_dir() \
            else []
        return ([skill] if skill.is_file() else []) + references

    def by_number(self) -> dict[int, list[Statement]]:
        found: dict[int, list[Statement]] = {}
        for statement in self.statements:
            found.setdefault(statement.number, []).append(statement)
        return found

    def statement(self, number: int) -> Statement | None:
        hits = self.by_number().get(number)
        return hits[0] if hits else None

    def detail(self, number: int) -> Detail | None:
        return next((d for d in self.details if d.number == number), None)

    def next_number(self) -> int:
        return max((s.number for s in self.statements), default=0) + 1


# -- the registry ---------------------------------------------------------------------------------------------------


def parse_ruleset_registry(text: str) -> list[RulesetRow]:
    return [RulesetRow(m["code"], m["skill"], m["scope"], m["path"]) for line in text.splitlines()
            if (m := REGISTRY_ROW.match(line))]


class Rules:
    """Every registered ruleset, parsed on first use."""

    def __init__(self, repo_root: Path, meta_dir: Path | None = None):
        self.repo_root = repo_root
        registry = (meta_dir / RULESET_REGISTRY.name) if meta_dir else repo_root / RULESET_REGISTRY
        self.registry_path = registry
        self.rows = parse_ruleset_registry(registry.read_text(encoding="utf-8")) if registry.is_file() else []
        self._parsed: dict[str, Ruleset] = {}

    def codes(self) -> set[str]:
        return {row.code for row in self.rows}

    def row(self, code: str) -> RulesetRow:
        row = next((r for r in self.rows if r.code == code), None)
        if row is None:
            raise JournalError(f"no ruleset is registered as {code} in {RULESET_REGISTRY.as_posix()}")
        return row

    def ruleset(self, code: str) -> Ruleset:
        if code not in self._parsed:
            row = self.row(code)
            directory = row.directory(self.repo_root)
            if not directory.is_dir():
                raise JournalError(f"ruleset {code} ({row.skill}, {row.scope} scope) is registered at {row.path}, "
                                   f"which is missing here: {directory}")
            self._parsed[code] = parse_ruleset(row, directory)
        return self._parsed[code]

    def resolve(self, token: str) -> tuple[Statement, Ruleset]:
        m = RULE_ID.match(token.strip())
        if not m:
            raise JournalError(f"'{token}' is not a rule id such as UCS.R12")
        ruleset = self.ruleset(m["code"])
        statement = ruleset.statement(int(m["num"]))
        if statement is None:
            raise JournalError(f"{token}: {m['code']} holds no R{m['num']} (next free is "
                               f"{m['code']}.R{ruleset.next_number()})")
        return statement, ruleset

    def check_citation(self, rule_id: str, label: str | None) -> str | None:
        """Why a citation is wrong, or None. A retired rule is not an error here; `retired_note` reports it."""
        try:
            statement, _ = self.resolve(rule_id)
        except JournalError as exc:
            return str(exc)
        if label is None:
            return f"{rule_id} is cited without its label ({statement.label})"
        if label != statement.label:
            return f"{rule_id} is labelled '{label}', but its label is '{statement.label}'"
        return None

    def retired_note(self, rule_id: str) -> str | None:
        try:
            statement, _ = self.resolve(rule_id)
        except JournalError:
            return None
        if not statement.retired:
            return None
        return f"{rule_id} {statement.label} is retired" + (f"; its successor is {statement.successor}"
                                                            if statement.successor else "")


# -- parsing --------------------------------------------------------------------------------------------------------


def parse_ruleset(row: RulesetRow, directory: Path) -> Ruleset:
    ruleset = Ruleset(row, directory)
    for path in ruleset.files():
        lines = path.read_text(encoding="utf-8").splitlines()
        for item in parse_file(path, lines):
            if item.code != row.code:
                ruleset.foreign.append((path, item.start, item.code))
            elif isinstance(item, Statement):
                ruleset.statements.append(item)
            else:
                ruleset.details.append(item)
    return ruleset


def unfenced(lines: list[str]) -> list[bool]:
    """For each line, whether it sits outside a fenced code block (a fence line itself counts as inside)."""
    outside: list[bool] = []
    fenced = False
    for line in lines:
        if FENCE.match(line):
            fenced = not fenced
            outside.append(False)
            continue
        outside.append(not fenced)
    return outside


def parse_file(path: Path, lines: list[str]) -> Iterator[Statement | Detail]:
    outside = unfenced(lines)
    for i, line in enumerate(lines):
        if not outside[i]:
            continue
        if m := STATEMENT.match(line):
            end = statement_end(lines, outside, i, len(m["indent"]))
            yield Statement(m["code"], int(m["num"]), m["label"], m["flag"], m["successor"], path, i, lines[i:end])
        elif m := DETAIL.match(line):
            level = len(m["hashes"])
            end = i + 1
            while end < len(lines):
                h = HEADING.match(lines[end]) if outside[end] else None
                if h and len(h["hashes"]) <= level:
                    break
                end += 1
            while end > i + 1 and not lines[end - 1].strip():
                end -= 1
            yield Detail(m["code"], int(m["num"]), m["label"], path, i, lines[i:end])


def statement_end(lines: list[str], outside: list[bool], start: int, indent: int) -> int:
    end = start + 1
    last = start + 1
    while end < len(lines):
        line = lines[end]
        if not line.strip():
            end += 1
            continue
        if outside[end] and (HEADING.match(line) or len(line) - len(line.lstrip()) <= indent):
            break
        end += 1
        last = end
    return last


# -- citations ------------------------------------------------------------------------------------------------------


@dataclass
class Citation:
    line: int
    rule_id: str
    label: str | None


def citations(text: str) -> list[Citation]:
    """Every rule citation in a text, skipping a statement's own anchor and flag and a detail heading's anchor."""
    found: list[Citation] = []
    for i, line in enumerate(text.splitlines()):
        if m := STATEMENT.match(line):
            line = line[m.end():]
        elif DETAIL.match(line):
            continue
        for c in CITATION.finditer(line):
            found.append(Citation(i + 1, f"{c['code']}.R{c['num']}", c["label"]))
    return found


def cite_check(rules: Rules, path: Path) -> tuple[list[str], list[str]]:
    """(errors, notes) for one file: unknown ids, wrong or missing labels; retired citations are notes."""
    errors: list[str] = []
    notes: list[str] = []
    for c in citations(path.read_text(encoding="utf-8")):
        if problem := rules.check_citation(c.rule_id, c.label):
            errors.append(f"{path}:{c.line}: {problem}")
        elif note := rules.retired_note(c.rule_id):
            notes.append(f"{path}:{c.line}: {note}")
    return errors, notes


# -- verification ---------------------------------------------------------------------------------------------------


def clang_rule_names(repo_root: Path) -> tuple[set[str], set[str]]:
    """(every rule Name under `Rules:`, the rule names listed in the skeleton-solver-style ruleset)."""
    path = repo_root / CLANG_RULES
    if not path.is_file():
        return set(), set()
    names: set[str] = set()
    style: set[str] = set()
    section = None
    in_style = False
    for line in path.read_text(encoding="utf-8").splitlines():
        if m := re.match(r"^([A-Za-z]\w*):", line):
            section = m[1]
            in_style = False
            continue
        if section == "Rules" and (m := re.match(r"^- Name:\s*(\S+)", line)):
            names.add(m[1])
        elif section == "Rulesets":
            if m := re.match(r"^- Name:\s*(\S+)", line):
                in_style = m[1] == CLANG_STYLE_RULESET
            elif in_style and (m := re.match(r"^\s+-\s+(\S+)\s*$", line)):
                style.add(m[1])
    return names, style


def verify(rules: Rules, arc_codes: set[str]) -> tuple[list[str], list[str]]:
    """(failures, information) across every registered ruleset."""
    failures: list[str] = []
    info: list[str] = []
    clang_names, clang_style = clang_rule_names(rules.repo_root)
    enforced_labels: set[str] = set()
    for row in rules.rows:
        if row.code in arc_codes:
            failures.append(f"{row.code}: the code is also an arc code in the arc registry")
        try:
            ruleset = rules.ruleset(row.code)
        except JournalError as exc:
            failures.append(str(exc))
            continue
        failures += verify_ruleset(rules, ruleset, clang_names)
        enforced_labels |= {s.label for s in ruleset.statements if s.enforced}
    uncited = sorted(clang_style - enforced_labels)
    if uncited:
        info.append(f"{CLANG_STYLE_RULESET} rules no *(enforced)* statement cites: {', '.join(uncited)}")
    return failures, info


def verify_ruleset(rules: Rules, ruleset: Ruleset, clang_names: set[str]) -> list[str]:
    code = ruleset.row.code
    failures: list[str] = []
    numbers = ruleset.by_number()
    for number, hits in sorted(numbers.items()):
        if len(hits) > 1:
            where = ", ".join(f"{h.path.name}:{h.start + 1}" for h in hits)
            failures.append(f"{code}.R{number} has {len(hits)} statements: {where}")
    if numbers:
        gaps = [n for n in range(1, max(numbers) + 1) if n not in numbers]
        if gaps:
            failures.append(f"{code} numbering has gaps: {', '.join(f'R{n}' for n in gaps)}")
    labels: dict[str, list[Statement]] = {}
    for s in ruleset.statements:
        labels.setdefault(s.label, []).append(s)
        if not LABEL.match(s.label):
            failures.append(f"{s.id} label '{s.label}' is not kebab-case")
        elif not s.enforced and len(s.label.split("-")) > MAX_LABEL_WORDS:
            failures.append(f"{s.id} label '{s.label}' has more than {MAX_LABEL_WORDS} words")
        if s.enforced and s.label not in clang_names:
            failures.append(f"{s.id} is *(enforced)* but '{s.label}' is not a rule Name in {CLANG_RULES.as_posix()}")
        if s.successor:
            try:
                rules.resolve(s.successor)
            except JournalError as exc:
                failures.append(f"{s.id} is retired to {s.successor}, which does not resolve: {exc}")
    for label, hits in sorted(labels.items()):
        if len(hits) > 1:
            failures.append(f"{code} label '{label}' is used by {', '.join(h.id for h in hits)}")
    seen_details: dict[int, Detail] = {}
    for d in ruleset.details:
        statement = ruleset.statement(d.number)
        if d.number in seen_details:
            failures.append(f"{code}.R{d.number} has a second detail block at {d.path.name}:{d.start + 1}")
        seen_details[d.number] = d
        if statement is None:
            failures.append(f"detail block {code}.R{d.number} at {d.path.name}:{d.start + 1} matches no statement")
        elif statement.label != d.label:
            failures.append(f"detail block {code}.R{d.number} at {d.path.name}:{d.start + 1} is labelled '{d.label}', "
                            f"but the statement's label is '{statement.label}'")
    for path, start, other in ruleset.foreign:
        failures.append(f"{path.name}:{start + 1} anchors a {other} rule inside ruleset {code}")
    return failures
