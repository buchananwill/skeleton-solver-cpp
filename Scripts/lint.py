"""Formatting, text rules and clang-tidy over every C++ file the repository tracks or has not ignored.

Foundation decisions 45 to 57. `solver/` neither names nor needs either tool.
"""

from __future__ import annotations

import os
import re
import tempfile
from collections.abc import Callable, Sequence
from concurrent.futures import ThreadPoolExecutor
from functools import partial
from pathlib import Path
from typing import NamedTuple

import toolchains
from lint_waivers import Waiver
from toolchains import TARGETS, Refusal, Toolchain

VENDORED = "tests/third_party/googletest/"
NOT_LINTED = frozenset({
    "tests/smoke/unity_smoke.cpp",
    "tests/probes/pun_field.cpp",
    "tests/probes/pun_parameter.cpp",
    "tests/probes/pun_missed_field.cpp",
    "tests/probes/planted_results_main.cpp",
    "tests/probes/planted_faults_main.cpp",
})
GUARD = "solver/src/fp_guard.h"
GUARD_END = "solver/src/fp_guard_end.h"
GUARDS = (GUARD, GUARD_END)
SUFFIXES = (".h", ".cpp")
OTHER_SUFFIXES = frozenset({".hpp", ".hh", ".hxx", ".h++", ".cc", ".cxx", ".c++", ".cp", ".cppm", ".ixx", ".inl",
                            ".ipp", ".tpp", ".txx"})
FORMAT_CONFIG = ".clang-format"
TIDY_CONFIG = ".clang-tidy"
CONFIG_NAMES = frozenset({FORMAT_CONFIG, TIDY_CONFIG, "_clang-format", ".clang-format-ignore"})
UNWAIVABLE = frozenset({"format", "skeleton-suppression", "refused-configuration", "refused-extension"})

# The clang set of the warning spec, §1.
WARNINGS = (
    "-Wall", "-Wextra", "-Wpedantic", "-Wconversion", "-Wsign-conversion", "-Wshadow", "-Wdouble-promotion",
    "-Wold-style-cast", "-Wcast-qual", "-Wnon-virtual-dtor", "-Woverloaded-virtual", "-Wundef", "-Wformat=2",
    "-Wimplicit-fallthrough", "-Wnull-dereference", "-Wmissing-declarations", "-Wzero-as-null-pointer-constant",
    "-Wextra-semi", "-Wswitch-enum", "-Wmissing-prototypes", "-Wshadow-all", "-Wimplicit-int-float-conversion",
    "-Wcomma", "-Wcast-align", "-Wunreachable-code-aggressive", "-Wconditional-uninitialized", "-Wloop-analysis",
    "-Wunused-macros", "-Wglobal-constructors", "-Wexit-time-destructors",
)


class Finding(NamedTuple):
    path: str  # repository-relative, with forward slashes
    line: int
    check: str
    message: str


# -- which files -------------------------------------------------------------------------------------------------------


def listed_files(root: Path) -> list[str]:
    """Every tracked or unignored file that exists; `ue-src/` is closed even if an ignore rule were lost."""
    listed = toolchains.git(root, "ls-files", "-z", "--cached", "--others", "--exclude-standard", "--", ".",
                            ":(exclude,top)ue-src")
    return sorted({name for name in listed.split("\0") if name and (root / name).is_file()})


def is_cpp(path: str) -> bool:
    suffix = Path(path).suffix
    return suffix in (".C", ".H") or suffix in SUFFIXES or suffix.lower() in OTHER_SUFFIXES | set(SUFFIXES)


def cpp_files(listed: Sequence[str]) -> list[str]:
    return [name for name in listed if is_cpp(name) and not name.startswith(VENDORED)]


def relative_to_root(root: Path, path: str | Path) -> str | None:
    real = Path(os.path.realpath(path))
    real_root = Path(os.path.realpath(root))
    return real.relative_to(real_root).as_posix() if real.is_relative_to(real_root) else None


def covers(root: Path, path: str | Path) -> bool:
    """Whether the path names a C++ file that formatting and lint take."""
    return relative_to_root(root, path) in cpp_files(listed_files(root))


def select(root: Path, covered: Sequence[str], paths: Sequence[str]) -> list[str]:
    """The covered files the paths name, a directory naming those beneath it; all of them for no paths."""
    if not paths:
        return list(covered)
    selected: set[str] = set()
    for path in paths:
        name = relative_to_root(root, path)
        prefix = "" if name == "." else f"{name}/"
        named = [file for file in covered if name is not None and (file == name or file.startswith(prefix))]
        if not named:
            raise Refusal(f"no covered C++ file at: {path}")
        selected.update(named)
    return sorted(selected)


def tree_findings(listed: Sequence[str]) -> list[Finding]:
    configs = [Finding(name, 1, "refused-configuration", "only the two root configurations may exist")
               for name in listed
               if Path(name).name.lower() in CONFIG_NAMES and name not in (FORMAT_CONFIG, TIDY_CONFIG)]
    extensions = [Finding(name, 1, "refused-extension", "C++ files are .h and .cpp")
                  for name in cpp_files(listed) if Path(name).suffix not in SUFFIXES]
    return configs + extensions


# -- formatting --------------------------------------------------------------------------------------------------------


def formatted(toolchain: Toolchain, root: Path, relative: str) -> bytes:
    """The file as the formatter would write it, read on standard input so that no ignore file applies."""
    command = [toolchain.clang_format, f"--style=file:{root / FORMAT_CONFIG}", f"--assume-filename={root / relative}"]
    done = toolchains.run(command, toolchain.environment, data=(root / relative).read_bytes())
    if done.returncode != 0 or done.stderr:
        raise Refusal(f"clang-format failed on {relative}: {toolchains.text_of(done.stderr).strip()}")
    return done.stdout


def format_findings(toolchain: Toolchain, root: Path, relative: str) -> list[Finding]:
    original = (root / relative).read_bytes()
    wanted = formatted(toolchain, root, relative)
    if original == wanted:
        return []
    if b"\r" in original:
        return [Finding(relative, 1, "format", "CRLF line endings; run dev.py format")]
    pairs = zip(original.split(b"\n"), wanted.split(b"\n"))
    line = next((number for number, (old, new) in enumerate(pairs, 1) if old != new), original.count(b"\n") + 1)
    return [Finding(relative, line, "format", "not formatted; run dev.py format")]


def format_files(toolchain: Toolchain, root: Path, paths: Sequence[str]) -> list[str]:
    """Format the selected files in place and return those that changed."""
    selected = select(root, cpp_files(listed_files(root)), paths)
    refused = [name for name in selected if Path(name).suffix not in SUFFIXES]
    if refused:
        raise Refusal(f"C++ files are .h and .cpp: {', '.join(refused)}")
    changed = []
    for name in selected:
        wanted = formatted(toolchain, root, name)
        if wanted != (root / name).read_bytes():
            (root / name).write_bytes(wanted)
            changed.append(name)
    return changed


# -- text rules --------------------------------------------------------------------------------------------------------


def everywhere(_path: str) -> bool:
    return True


def in_solver(path: str) -> bool:
    return path.startswith("solver/")


def in_tests(path: str) -> bool:
    return path.startswith("tests/")


def in_production(path: str) -> bool:
    return not in_tests(path)


def outside_guard(path: str) -> bool:
    return path not in GUARDS


class Rule(NamedTuple):
    check: str
    applies: Callable[[str], bool]
    pattern: re.Pattern[str]  # where it has a group named `hit`, only a match of that group counts


def rule(name: str, applies: Callable[[str], bool], pattern: str, flags: int = 0) -> Rule:
    return Rule(f"skeleton-{name}", applies, re.compile(pattern, re.MULTILINE | flags))


HOST_MACROS = "check|verify|ensure|min|max|near|far|small|interface"
MATH = "a?(?:sin|cos|tan)h?|atan2|exp|exp2|expm1|log|log2|log10|log1p|pow|hypot|cbrt|erf|erfc|lgamma|tgamma"

# Read code with comments and literal contents blanked.
CODE_RULES = (
    rule("host-macro-name", everywhere, rf"(?<!::)\b(?:{HOST_MACROS})\b|::(?:min|max)\b(?!\s*\))"),
    rule("enum-class", everywhere, r"\benum\b(?!\s+class\b)"),
    rule("implicit-capture", everywhere, r"\[\s*[&=]\s*[,\]]"),
    rule("bool-parameter", everywhere,
         r"[(,]\s*(?P<hit>bool)(?:\s+const)?\s+[a-z_]\w*\s*(?:[,)]|=\s*(?:true|false)\s*[,)])"),
    rule("new-delete", everywhere, r"=\s*delete\b|<new>|(?P<hit>\bnew\b|\bdelete\b)"),
    rule("anonymous-namespace", everywhere, r"\bnamespace\s*\{"),
    rule("mutable-static", everywhere,
         r"\bthread_local\b|^[ \t]*(?:(?:inline|constinit)\s+)*static\s+"
         r"(?![^;={(]*(?:\bconstexpr\b|\bconst\b(?![^;={(]*\*)))[^;={(]+[;={]"),
    rule("forced-inline", everywhere, r"\b__forceinline\b|\bforceinline\b|\balways_inline\b"),
    rule("float-type", in_solver, r"\bfloat\b|\blong\s+double\b"),
    rule("unstable-sort", in_solver,
         r"\bstd::(?:ranges::)?(?:sort|stable_sort|partial_sort|partial_sort_copy|nth_element|sort_heap)\b|\bqsort\b"),
    rule("ambient-header", in_solver,
         r"^[ \t]*#[ \t]*include[ \t]*[<\"](?:chrono|ctime|time\.h|random|locale|clocale|locale\.h|thread|future"
         r"|execution)[>\"]"),
    rule("test-seam", in_production,
         r"(?<![A-Za-z0-9])(?:for_testing|test_seam|test_only|test_hook)|\bFRIEND_TEST\b", re.IGNORECASE),
    rule("static-registration", in_tests,
         r"\b(?:(?:GTEST_)?TEST(?:_F|_P)?|TYPED_TEST\w*|INSTANTIATE_\w+|REGISTER_TYPED_TEST\w*)\s*\("),
    rule("hidden-red", in_tests,
         r"\bGTEST_SKIP\b|\bDISABLED_|\b(?:EXPECT|ASSERT)_(?:NON)?FATAL_FAILURE|gtest-spi\.h"
         r"|\bScopedFakeTestPartResultReporter\b"),
    rule("hidden-tolerance", in_tests, r"\b(?:EXPECT|ASSERT)_(?:DOUBLE|FLOAT)_EQ\b"),
    rule("platform-math", everywhere, rf"\bstd::(?:{MATH})[fl]?\b|(?<![\w.:>])(?:::)?(?:{MATH})[fl]?\s*\("),
    rule("suppression", everywhere,
         r"__clang_analyzer__|__clang_tidy__|\b(?:clang|gsl)::suppress\b"
         r"|\[\[\s*using\s+(?:clang|gsl)\s*:[^\]]*\bsuppress\b|__attribute__\s*\(\(\s*(?:__)?suppress"
         r"|\bno_sanitize|\b_Pragma\b|\b__pragma\b"),
    rule("suppression", outside_guard, r"^[ \t]*#[ \t]*pragma\b(?![ \t]+once[ \t]*$)"),
)
# Read each comment that has its line to itself.
COMMENT_RULES = (
    rule("section-comment", everywhere, r"\A(?://|/\*)[ \t]*(?:[-=*#~_/]{3,}|(?:end)?region\b)"),
    rule("commented-code", everywhere, r"\A(?://.*[;{}][ \t]*|/\*[\s\S]*[;{}]\s*\*/)\Z"),
)
# Read the source as it stands, as each of these acts from inside a comment or a literal.
SOURCE_RULES = (
    rule("suppression", everywhere, r"NOLINT|clang-format[ \t]+(?:off|on)|IWYU[ \t]+pragma"),
)
PRAGMA_ONCE = re.compile(r"^[ \t]*#[ \t]*pragma[ \t]+once\b", re.MULTILINE)
PATH_PART = re.compile(r"[a-z][a-z0-9_]*(?:\.h|\.cpp)?")
TOKEN = re.compile(
    r"""(?P<comment>//(?:\\\n|[^\n])*|/\*.*?\*/)"""
    r"""|(?P<literal>R"(?P<delimiter>[^()\\\s]{0,16})\(.*?\)(?P=delimiter)"|"(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*')"""
    r"""|(?P<number>(?<!\w)\.?\d(?:[eEpP][+-]|'?[\w.])*)""",
    re.DOTALL)


class Source(NamedTuple):
    uncommented: str  # comments blanked
    code: str  # comments and literal contents blanked; include paths kept
    comments: list[tuple[int, str]]  # each comment that has its line to itself, with its line number


def blank(text: str) -> str:
    return re.sub(r"[^\n]", " ", text)


def scan(text: str) -> Source:
    uncommented = list(text)
    code = list(text)
    comments = []
    for match in TOKEN.finditer(text):
        start, end = match.span()
        line_start = text.rfind("\n", 0, start) + 1
        before = text[line_start:start]
        if match["comment"]:
            uncommented[start:end] = code[start:end] = blank(match[0])
            if not before.strip():
                comments.append((text.count("\n", 0, start) + 1, match[0]))
        elif match["literal"] and not re.fullmatch(r"\s*#\s*include\s*", before):
            inside = start + re.search(r"[\"']", match[0]).end()
            code[inside:end - 1] = blank(text[inside:end - 1])
    return Source("".join(uncommented), "".join(code), comments)


def matched_lines(found: Rule, text: str) -> list[int]:
    grouped = "hit" in found.pattern.groupindex
    starts = [match.start("hit") if grouped else match.start() for match in found.pattern.finditer(text)]
    return [text.count("\n", 0, start) + 1 for start in starts if start >= 0]


def pragma_once_findings(relative: str, code: str) -> list[Finding]:
    """Every header includes once but the two guards, which each source of a unity build applies again."""
    if not relative.endswith(".h"):
        return []
    guarded = PRAGMA_ONCE.search(code)
    if relative in GUARDS:
        if not guarded:
            return []
        line = code.count("\n", 0, guarded.start()) + 1
        return [Finding(relative, line, "skeleton-pragma-once", "a guard carries no include guard")]
    return [] if guarded else [Finding(relative, 1, "skeleton-pragma-once", "a header needs #pragma once")]


def text_findings(relative: str, text: str) -> list[Finding]:
    text = text.replace("\r\n", "\n")
    source = scan(text)
    found = [Finding(relative, line, each.check, "refused by a text rule")
             for rules, read in ((CODE_RULES, source.code), (SOURCE_RULES, text))
             for each in rules if each.applies(relative)
             for line in matched_lines(each, read)]
    found += [Finding(relative, line, each.check, "refused by a text rule")
              for line, comment in source.comments
              for each in COMMENT_RULES if each.pattern.search(comment)]
    found += pragma_once_findings(relative, source.code)
    if not all(PATH_PART.fullmatch(part) for part in relative.split("/")):
        found.append(Finding(relative, 1, "skeleton-file-name", "files and directories are snake_case"))
    return found


# -- compiled views ----------------------------------------------------------------------------------------------------


def compile_flags(root: Path, relative: str, target: str) -> list[str]:
    flags = ["--no-default-config", f"--target={target}", "-std=c++20", *WARNINGS, "-fno-exceptions", "-fno-rtti",
             "-D_HAS_EXCEPTIONS=0", "-I", str(root / "solver" / "include")]
    if not in_solver(relative):
        flags += ["-I", str(root), "-I", str(root / "solver" / "src"), "-I", str(root / "tests"), "-isystem",
                  str(root / VENDORED / "include")]
    if relative.endswith(".h"):
        flags += ["-x", "c++-header"]
    if relative == GUARD_END:
        flags += ["-include", str(root / GUARD)]
    return flags


class Branch(NamedTuple):
    line: int
    number: int


def mark_branches(uncommented: str) -> tuple[str, list[Branch]]:
    """Put a marker after each conditional directive and name the branches that hold code of their own."""
    marked: list[str] = []
    opened: list[int] = []  # the line of each branch's directive
    holds_code: set[int] = set()
    enclosing: list[int] = []
    pending = ""
    first = 1  # the line on which the pending logical line starts
    for number, line in enumerate(uncommented.split("\n"), 1):
        marked.append(line)
        first = number if not pending else first
        pending += line
        if pending.rstrip().endswith("\\"):
            pending = pending.rstrip()[:-1]
            continue
        directive = re.match(r"\s*#\s*(if\w*|elif\w*|else|endif)\b", pending)
        if directive and directive[1] == "endif":
            enclosing = enclosing[:-1]
        elif directive:
            if not directive[1].startswith("if"):
                enclosing = enclosing[:-1]
            enclosing.append(len(opened))
            marked.append(f"#pragma lint_branch {len(opened)}")
            opened.append(first)
        elif enclosing and pending.strip() and not re.match(r"\s*#(?!\s*define\b)", pending):
            holds_code.add(enclosing[-1])
        pending = ""
    return "\n".join(marked), [Branch(opened[index], index) for index in sorted(holds_code)]


def unreached_findings(toolchain: Toolchain, root: Path, relative: str) -> list[Finding]:
    """A branch holding code that neither target compiles, which clang-tidy therefore never reads."""
    text = (root / relative).read_text(encoding="utf-8", errors="replace")
    marked, branches = mark_branches(scan(text).uncommented)
    if not branches:
        return []
    reached: set[int] = set()
    with tempfile.TemporaryDirectory() as folder:
        copy = Path(folder) / Path(relative).name
        copy.write_text(marked, encoding="utf-8")
        for target in TARGETS:
            command = [toolchain.clang, *compile_flags(root, relative, target), "-iquote", (root / relative).parent,
                       "-Wno-everything", "-E", copy]
            done = toolchains.run(command, toolchain.environment)
            if done.returncode != 0:
                return [Finding(relative, 1, "clang-diagnostic-error", toolchains.text_of(done.stderr).strip())]
            output = toolchains.text_of(done.stdout)
            reached |= {int(number) for number in re.findall(r"#pragma lint_branch (\d+)", output)}
    return [Finding(relative, branch.line, "skeleton-unreached-branch", "neither lint target compiles this branch")
            for branch in branches if branch.number not in reached]


DIAGNOSTIC = re.compile(r"^(?P<path>.+?):(?P<line>\d+):\d+: (?:warning|error|fatal error): (?P<message>.*) "
                        r"\[(?P<checks>[\w.,+=-]+)\]$", re.MULTILINE)


def tidy_findings(toolchain: Toolchain, root: Path, relative: str) -> list[Finding]:
    found: set[Finding] = set()
    for target in TARGETS:
        command = [toolchain.clang_tidy, "--quiet", f"--config-file={root / TIDY_CONFIG}", root / relative, "--",
                   *compile_flags(root, relative, target)]
        done = toolchains.run(command, toolchain.environment)
        output = toolchains.text_of(done.stdout) + toolchains.text_of(done.stderr)
        diagnostics = list(DIAGNOSTIC.finditer(output))
        if done.returncode != 0 and not diagnostics:
            raise Refusal(f"clang-tidy failed on {relative} for {target}: {output.strip()}")
        for diagnostic in diagnostics:
            path = relative_to_root(root, diagnostic["path"]) or diagnostic["path"]
            check = diagnostic["checks"].split(",")[0]
            found.add(Finding(path, int(diagnostic["line"]), check, diagnostic["message"]))
    return sorted(found)


# -- lint --------------------------------------------------------------------------------------------------------------


def file_findings(toolchain: Toolchain, root: Path, relative: str) -> list[Finding]:
    """Everything lint says of one .h or .cpp file, waivers aside."""
    found = format_findings(toolchain, root, relative)
    if relative in NOT_LINTED:
        return found
    text = (root / relative).read_text(encoding="utf-8", errors="replace")
    return (found + text_findings(relative, text) + unreached_findings(toolchain, root, relative)
            + tidy_findings(toolchain, root, relative))


def source_line(root: Path, finding: Finding) -> str:
    lines = (root / finding.path).read_text(encoding="utf-8", errors="replace").split("\n")
    return lines[finding.line - 1].strip() if 0 < finding.line <= len(lines) else ""


def apply_waivers(root: Path, findings: Sequence[Finding], waivers: Sequence[Waiver]) -> list[Finding]:
    """Drop what each waiver names, and report a waiver that cannot stand."""
    remaining = list(findings)
    for waiver in waivers:
        if waiver.check in UNWAIVABLE or waiver.check.startswith("clang-diagnostic-"):
            remaining.append(Finding(waiver.path, 0, "waiver", f"{waiver.check} cannot be waived"))
            continue
        named = [each for each in remaining
                 if each.path == waiver.path and each.check == waiver.check and source_line(root, each) == waiver.line]
        lines = {each.line for each in named}
        if len(lines) == 1:
            remaining = [each for each in remaining if each not in named]
        else:
            problem = "stale" if not lines else "ambiguous"
            remaining.append(Finding(waiver.path, 0, "waiver",
                                     f"{problem}: {waiver.check} matches {len(lines)} lines reading: {waiver.line}"))
    return remaining


def lint(toolchain: Toolchain, root: Path, paths: Sequence[str], waivers: Sequence[Waiver]) -> list[Finding]:
    """Formatting, text rules and clang-tidy over the selected files; for no paths, over the whole tree."""
    listed = listed_files(root)
    covered = cpp_files(listed)
    selected = select(root, covered, paths)
    with ThreadPoolExecutor(os.cpu_count()) as pool:
        each_file = pool.map(partial(file_findings, toolchain, root),
                             [name for name in selected if Path(name).suffix in SUFFIXES])
        found = tree_findings(listed) + [finding for findings in each_file for finding in findings]
    in_scope = [waiver for waiver in waivers if not paths or waiver.path in selected]
    return sorted(set(apply_waivers(root, found, in_scope)))
