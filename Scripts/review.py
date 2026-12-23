"""Build a code review finding by finding, then render the findings that stood.

    review.py open <report> --reviewer <agent> --receipt <hash> --skills cpp-style,cpp-safety [--title "..."]
              [--file <path>]...
    review.py add <report> --at <path>:<line>[-<end>] [--at ...] (--rule "<id> <label>" | --statement "<text>")
              [--clause "<text>"] [--fragment "<code>"] [--unconfirmed]
    review.py revise <report> <n> [any add option]      replace finding n's fields; the old version stays in the draft
    review.py withdraw <report> <n> --reason "<text>"
    review.py merge <report> <from> <into>              move from's locations onto into, and withdraw from
    review.py list <report>                             standing findings, with draft numbers, for the curation pass
    review.py rank <report> <n>...                      these first, in this order; the rest grouped by file
    review.py render <report>                           write the report from the standing findings
    review.py export <report> --json [--draft]          one JSON record per rendered finding (--draft: every one)
    review.py unconfirmed <report>                      the report's unconfirmed findings only

The draft is `<report>.draft.md` beside the report. It is the reviewer's working memory; the report never names it.
Every command takes the report path first: parallel reviewers share a worktree, so there is no pointer file.
"""

from __future__ import annotations

import argparse
import datetime
import json
import re
import sys
from pathlib import Path

from journal_model import JournalError, find_notes_root
from journal_rules import RULE_ID, Rules
from role import ROLE_SKILLS, RoleError, current_receipt

FRAGMENT_WINDOW = 3
REVIEW_SKILL = "review-format"
LOCATION = re.compile(r"^(?P<path>.+?):(?P<line>\d+)(?:-(?P<end>\d+))?$")
STATE_BLOCK = re.compile(r"```json\n(?P<body>.*?)\n```", re.DOTALL)
UNCONFIRMED_LINE = re.compile(r"^F\d+\? ")


class ReviewError(Exception):
    pass


# -- the draft ------------------------------------------------------------------------------------------------------


def draft_path(report: Path) -> Path:
    return report.with_name(report.name.removesuffix(".md") + ".draft.md")


def load(report: Path) -> dict:
    path = draft_path(report)
    if not path.is_file():
        raise ReviewError(f"no draft at {path}; start one with `review.py open {report}`")
    m = STATE_BLOCK.search(path.read_text(encoding="utf-8"))
    if not m:
        raise ReviewError(f"{path} holds no state block")
    return json.loads(m["body"])


def save(report: Path, state: dict) -> None:
    body = json.dumps(state, indent=2, ensure_ascii=False)
    text = (f"# Review draft: {state['title']}\n\nWorking memory for `review.py`; read it with `review.py list`. "
            f"Never cited, never read beyond its work unit.\n\n```json\n{body}\n```\n")
    draft_path(report).write_bytes(text.encode("utf-8"))


def standing(state: dict) -> list[dict]:
    return [f for f in state["findings"] if f["status"] == "standing"]


def finding(state: dict, number: int) -> dict:
    hit = next((f for f in state["findings"] if f["number"] == number), None)
    if hit is None:
        raise ReviewError(f"the draft holds no finding {number}")
    return hit


# -- checks ---------------------------------------------------------------------------------------------------------


class Checker:
    def __init__(self, repo_root: Path, skills: list[str], rules: Rules):
        self.repo_root = repo_root
        self.skills = skills
        self.rules = rules

    def location(self, text: str) -> dict:
        m = LOCATION.match(text.strip())
        if not m:
            raise ReviewError(f"'{text}' is not a location such as Source/Foo.cpp:142 or Source/Foo.cpp:142-150")
        path = m["path"].replace("\\", "/")
        file = self.repo_root / path
        if not file.is_file():
            raise ReviewError(f"{path} does not exist relative to the repository root")
        count = len(file.read_text(encoding="utf-8", errors="replace").splitlines())
        line = int(m["line"])
        end = int(m["end"]) if m["end"] else line
        if line < 1 or end < line:
            raise ReviewError(f"{text}: the line range is empty")
        if end > count:
            raise ReviewError(f"{text}: {path} has only {count} lines")
        return {"path": path, "line": line, "end": end}

    def fragment(self, fragment: str, locations: list[dict]) -> None:
        for loc in locations:
            lines = (self.repo_root / loc["path"]).read_text(encoding="utf-8", errors="replace").splitlines()
            lo = max(0, loc["line"] - 1 - FRAGMENT_WINDOW)
            hi = min(len(lines), loc["end"] + FRAGMENT_WINDOW)
            if any(fragment in lines[i] for i in range(lo, hi)):
                return
        where = []
        for loc in locations:
            lines = (self.repo_root / loc["path"]).read_text(encoding="utf-8", errors="replace").splitlines()
            hits = [str(i + 1) for i, text in enumerate(lines) if fragment in text]
            where.append(f"{loc['path']}: {', '.join(hits) if hits else 'nowhere'}")
        raise ReviewError(f"the fragment does not occur within {FRAGMENT_WINDOW} lines of any location; it occurs at "
                          + "; ".join(where))

    def rule(self, citation: str) -> dict:
        parts = citation.split()
        if len(parts) != 2 or not RULE_ID.match(parts[0]):
            raise ReviewError(f"'{citation}' is not a citation such as \"UCS.R12 default-then-poke\"")
        rule_id, label = parts
        if problem := self.rules.check_citation(rule_id, label):
            raise ReviewError(problem)
        skill = self.rules.row(rule_id.split(".")[0]).skill
        if skill not in self.skills:
            raise ReviewError(f"{rule_id} belongs to {skill}, which this review did not load "
                              f"(loaded: {', '.join(self.skills)})")
        return {"id": rule_id, "label": label}

    def complete(self, item: dict) -> None:
        if not item["at"]:
            raise ReviewError("a finding needs at least one --at location")
        if (item["rule"] is None) == (item["statement"] is None):
            raise ReviewError("a finding takes exactly one of --rule and --statement")
        if item["fragment"]:
            self.fragment(item["fragment"], item["at"])


# -- rendering ------------------------------------------------------------------------------------------------------


def location_text(loc: dict) -> str:
    return f"{loc['path']}:{loc['line']}" + (f"-{loc['end']}" if loc["end"] != loc["line"] else "")


def finding_line(fid: str, item: dict) -> str:
    head = f"{fid}{'?' if item['unconfirmed'] else ''} {', '.join(location_text(l) for l in item['at'])}"
    body = f"{item['rule']['id']} {item['rule']['label']}" if item["rule"] else item["statement"]
    tail = " ".join(p for p in [f"`{item['fragment']}`" if item["fragment"] else "", item["clause"] or ""] if p)
    return f"{head} {body}" + (f" — {tail}" if tail else "")


def rendered_order(state: dict) -> list[dict]:
    items = standing(state)
    by_number = {f["number"]: f for f in items}
    first = [by_number[n] for n in state["rank"] if n in by_number]
    rest = [f for f in items if f["number"] not in state["rank"]]
    files: list[str] = []
    for f in rest:
        if f["at"][0]["path"] not in files:
            files.append(f["at"][0]["path"])
    rest.sort(key=lambda f: (files.index(f["at"][0]["path"]), state["findings"].index(f)))
    return first + rest


# -- commands -------------------------------------------------------------------------------------------------------


class Context:
    def __init__(self, args: argparse.Namespace):
        self.args = args
        self.repo_root = Path(args.root) if args.root else find_notes_root(Path.cwd()).parent
        report = Path(args.report)
        self.report = report if report.is_absolute() else Path.cwd() / report
        self._rules: Rules | None = None

    @property
    def rules(self) -> Rules:
        if self._rules is None:
            self._rules = Rules(self.repo_root, Path(self.args.meta) if self.args.meta else None)
        return self._rules

    def checker(self, state: dict) -> Checker:
        return Checker(self.repo_root, state["skills"], self.rules)


def item_from_args(ctx: Context, state: dict, base: dict | None) -> dict:
    a = ctx.args
    check = ctx.checker(state)
    item = dict(base) if base else {"at": [], "rule": None, "statement": None, "clause": None, "fragment": None,
                                    "unconfirmed": False}
    if a.at:
        item["at"] = [check.location(text) for text in a.at]
    if a.rule:
        item["rule"], item["statement"] = check.rule(a.rule), None
    if a.statement:
        item["statement"], item["rule"] = a.statement.strip(), None
    if a.clause is not None:
        item["clause"] = a.clause.strip() or None
    if a.fragment is not None:
        item["fragment"] = a.fragment or None
    if a.unconfirmed:
        item["unconfirmed"] = True
    if getattr(a, "confirmed", False):
        item["unconfirmed"] = False
    check.complete(item)
    for loc in item["at"]:
        if loc["path"] not in state["files"]:
            state["files"].append(loc["path"])
    return item


def check_reviewer(ctx: Context, skills: list[str]) -> None:
    reviewer, given = ctx.args.reviewer, ctx.args.receipt
    if given != current_receipt(ctx.repo_root, reviewer):
        script = (ctx.repo_root / "Scripts" / "role.py").as_posix()
        raise ReviewError(f"--receipt {given} is stale or wrong for {reviewer} in {ctx.repo_root}; "
                          f"run `python {script} {reviewer}` and pass its receipt")
    allowed = ROLE_SKILLS[reviewer]
    if REVIEW_SKILL not in allowed:
        raise ReviewError(f"{reviewer} writes no review; its role does not load {REVIEW_SKILL}")
    beyond = [skill for skill in skills if skill not in allowed]
    if beyond:
        raise ReviewError(f"{reviewer} does not load {', '.join(beyond)}; its skills are: {', '.join(allowed)}")


def cmd_open(ctx: Context) -> int:
    if draft_path(ctx.report).exists():
        raise ReviewError(f"{draft_path(ctx.report)} already exists; a review is opened once")
    skills = [s.strip() for chunk in ctx.args.skills for s in chunk.split(",") if s.strip()]
    check_reviewer(ctx, skills)
    files = []
    for name in ctx.args.file or []:
        path = name.replace("\\", "/")
        if not (ctx.repo_root / path).is_file():
            raise ReviewError(f"{path} does not exist relative to the repository root")
        files.append(path)
    ctx.report.parent.mkdir(parents=True, exist_ok=True)
    state = {"title": ctx.args.title or ctx.report.stem, "reviewer": ctx.args.reviewer,
             "receipt": ctx.args.receipt, "skills": skills, "files": files,
             "opened": datetime.date.today().isoformat(), "findings": [], "rank": [], "rendered": None}
    save(ctx.report, state)
    print(f"opened {draft_path(ctx.report)}")
    return 0


def cmd_add(ctx: Context) -> int:
    state = load(ctx.report)
    item = item_from_args(ctx, state, None)
    number = max((f["number"] for f in state["findings"]), default=0) + 1
    state["findings"].append({"number": number, "status": "standing", "history": [], **item})
    save(ctx.report, state)
    print(number)
    return 0


def cmd_revise(ctx: Context) -> int:
    state = load(ctx.report)
    target = finding(state, ctx.args.number)
    if target["status"] != "standing":
        raise ReviewError(f"finding {ctx.args.number} is {target['status']}; only a standing finding is revised")
    fields = ("at", "rule", "statement", "clause", "fragment", "unconfirmed")
    before = {k: target[k] for k in fields}
    after = item_from_args(ctx, state, before)
    target["history"].append(before)
    target.update(after)
    save(ctx.report, state)
    print(f"revised {ctx.args.number}")
    return 0


def cmd_withdraw(ctx: Context) -> int:
    state = load(ctx.report)
    target = finding(state, ctx.args.number)
    if target["status"] != "standing":
        raise ReviewError(f"finding {ctx.args.number} is already {target['status']}")
    target["status"] = "withdrawn"
    target["reason"] = ctx.args.reason
    save(ctx.report, state)
    print(f"withdrew {ctx.args.number}")
    return 0


def cmd_merge(ctx: Context) -> int:
    state = load(ctx.report)
    source, target = finding(state, ctx.args.source), finding(state, ctx.args.target)
    if source is target:
        raise ReviewError("a finding is not merged into itself")
    for item in (source, target):
        if item["status"] != "standing":
            raise ReviewError(f"finding {item['number']} is {item['status']}; only standing findings merge")
    for loc in source["at"]:
        if loc not in target["at"]:
            target["at"].append(loc)
    source["status"] = "merged"
    source["reason"] = f"merged into {target['number']}"
    save(ctx.report, state)
    print(f"merged {source['number']} into {target['number']}")
    return 0


def cmd_list(ctx: Context) -> int:
    state = load(ctx.report)
    items = standing(state)
    for item in items:
        print(finding_line(str(item["number"]), item))
    print(f"{len(items)} standing, {len(state['findings']) - len(items)} withdrawn or merged")
    return 0


def cmd_rank(ctx: Context) -> int:
    state = load(ctx.report)
    for number in ctx.args.numbers:
        if finding(state, number)["status"] != "standing":
            raise ReviewError(f"finding {number} is not standing")
    state["rank"] = list(dict.fromkeys(ctx.args.numbers))
    save(ctx.report, state)
    print(f"ranked {', '.join(map(str, state['rank']))} first")
    return 0


def cmd_render(ctx: Context) -> int:
    state = load(ctx.report)
    if "receipt" not in state:
        raise ReviewError(f"{draft_path(ctx.report)} was opened without a receipt; open a new review")
    order = rendered_order(state)
    lines = [f"# Review: {state['title']}", "", f"**Reviewer:** {state['reviewer']}",
             f"**Receipt:** {state['receipt']}", f"**Skills loaded:** {', '.join(state['skills']) or 'none'}", "",
             "**Files reviewed:**", ""]
    lines += [f"- {path}" for path in state["files"]] or ["- none"]
    lines += ["", "## Findings", ""]
    snapshot = []
    for i, item in enumerate(order, start=1):
        fid = f"F{i}"
        lines.append(finding_line(fid, item))
        snapshot.append({"id": fid, **{k: item[k] for k in ("at", "rule", "statement", "clause", "fragment",
                                                             "unconfirmed")}})
    if not order:
        lines.append("No findings.")
    unconfirmed = sum(1 for item in order if item["unconfirmed"])
    count = f"{len(order)} findings, {unconfirmed} unconfirmed"
    lines += ["", count, ""]
    ctx.report.write_bytes("\n".join(lines).encode("utf-8"))
    state["rendered"] = snapshot
    save(ctx.report, state)
    print(f"{ctx.report}")
    print(count)
    return 0


def cmd_export(ctx: Context) -> int:
    state = load(ctx.report)
    if ctx.args.draft:
        for item in state["findings"]:
            print(json.dumps(item, ensure_ascii=False))
        return 0
    if state["rendered"] is None:
        raise ReviewError("the report has not been rendered")
    for item in state["rendered"]:
        print(json.dumps({"id": item["id"], "locations": [location_text(l) for l in item["at"]],
                          "rule": item["rule"]["id"] if item["rule"] else None,
                          "label": item["rule"]["label"] if item["rule"] else None,
                          "statement": item["statement"], "unconfirmed": item["unconfirmed"],
                          "clause": item["clause"]}, ensure_ascii=False))
    return 0


def cmd_unconfirmed(ctx: Context) -> int:
    if not ctx.report.is_file():
        raise ReviewError(f"no report at {ctx.report}")
    hits = [line for line in ctx.report.read_text(encoding="utf-8").splitlines() if UNCONFIRMED_LINE.match(line)]
    for line in hits:
        print(line)
    if not hits:
        print("no unconfirmed findings")
    return 0


# -- entry point ----------------------------------------------------------------------------------------------------


def add_finding_options(p: argparse.ArgumentParser) -> None:
    p.add_argument("--at", action="append", help="path:line or path:line-end, relative to the repository root")
    which = p.add_mutually_exclusive_group()
    which.add_argument("--rule", help='a rule citation, "UCS.R12 default-then-poke"')
    which.add_argument("--statement", help="what is wrong, for a finding no rule covers")
    p.add_argument("--clause", help="only where the citation does not settle the fix")
    p.add_argument("--fragment", help="code that must occur within three lines of a location")
    p.add_argument("--unconfirmed", action="store_true", help="evidence in the code, conclusion not confirmable")


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--root", help="repository root (default: found from the working directory)")
    parser.add_argument("--meta", help="directory holding ruleset-registry.md (default Notes/meta)")
    sub = parser.add_subparsers(dest="command", required=True)

    def add(name: str, func, help_text: str) -> argparse.ArgumentParser:
        p = sub.add_parser(name, help=help_text)
        p.add_argument("report")
        p.set_defaults(func=func)
        return p

    p = add("open", cmd_open, "start a review's draft")
    p.add_argument("--reviewer", required=True)
    p.add_argument("--receipt", required=True, help="the hash `role.py <reviewer>` ends in")
    p.add_argument("--skills", action="append", required=True, help="comma-separated skill names loaded")
    p.add_argument("--title")
    p.add_argument("--file", action="append", help="a file under review, relative to the repository root")
    p = add("add", cmd_add, "append one finding")
    add_finding_options(p)
    p = add("revise", cmd_revise, "replace fields of one finding")
    p.add_argument("number", type=int)
    add_finding_options(p)
    p.add_argument("--confirmed", action="store_true", help="clear the unconfirmed flag")
    p = add("withdraw", cmd_withdraw, "withdraw one finding")
    p.add_argument("number", type=int)
    p.add_argument("--reason", required=True)
    p = add("merge", cmd_merge, "fold one finding's locations into another")
    p.add_argument("source", type=int)
    p.add_argument("target", type=int)
    add("list", cmd_list, "standing findings with draft numbers")
    p = add("rank", cmd_rank, "set the rendered order")
    p.add_argument("numbers", type=int, nargs="+")
    add("render", cmd_render, "write the report")
    p = add("export", cmd_export, "JSON records")
    p.add_argument("--json", action="store_true", required=True)
    p.add_argument("--draft", action="store_true", help="every draft finding, for research only")
    add("unconfirmed", cmd_unconfirmed, "the report's unconfirmed findings")
    return parser


def main(argv: list[str] | None = None) -> int:
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")
    args = build_parser().parse_args(argv)
    try:
        return args.func(Context(args))
    except (ReviewError, JournalError, RoleError) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
