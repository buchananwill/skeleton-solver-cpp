"""A C++ source as the text rules, the branch check and the waivers' reader see it: comments and literals apart.

Lint decision 53.
"""

from __future__ import annotations

import re
from bisect import bisect_right
from collections.abc import Callable
from typing import NamedTuple

DIGRAPH = "%:"  # of `#`
DIRECTIVE = r"^[ \t]*#"  # where a preprocessor directive starts, in a text whose digraphs are spelt out
DIGRAPH_DIRECTIVE = re.compile(rf"^([ \t]*){DIGRAPH}", re.MULTILINE)
INCLUDE_PREFIX = re.compile(rf"^[ \t]*(?:#|{DIGRAPH})[^\S\n]*include[^\S\n]*", re.MULTILINE)
# A comment or a raw literal that is never closed runs to the end of the text, so that each is scanned once.
TOKEN = re.compile(
    r"""(?P<comment>//(?:\\\n|[^\n])*|/\*.*?(?:\*/|\Z))"""
    r"""|(?P<literal>R"(?P<delimiter>[^()\\\s]{0,16})\(.*?(?:\)(?P=delimiter)"|\Z)"""
    r"""|"(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*')"""
    r"""|(?P<number>(?<!\w)\.?\d(?:[eEpP][+-]|'?[\w.])*)""",
    re.DOTALL)


class Source(NamedTuple):
    text: str
    uncommented: str  # comments blanked
    code: str  # comments and literal contents blanked; include paths kept
    comments: list[tuple[int, str]]  # each comment, with the line it starts on


def line_of(text: str, offset: int) -> int:
    return text.count("\n", 0, offset) + 1


def line_finder(text: str) -> Callable[[int], int]:
    """The line of any offset in the text, from one pass over it, for a caller that asks many times."""
    line_starts = [newline.end() for newline in re.finditer("\n", text)]

    def line_at(offset: int) -> int:
        return bisect_right(line_starts, offset) + 1

    return line_at


def blank(text: str) -> str:
    return re.sub(r"[^\n]", " ", text)


def scan(text: str) -> Source:
    uncommented = list(text)
    code = list(text)
    comments = []
    line_at = line_finder(text)
    include_literals = {prefix.end() for prefix in INCLUDE_PREFIX.finditer(text)}
    for match in TOKEN.finditer(text):
        start, end = match.span()
        if match["comment"]:
            uncommented[start:end] = code[start:end] = blank(match[0])
            comments.append((line_at(start), match[0]))
        elif match["literal"] and start not in include_literals:
            inside = start + re.search(r"[\"']", match[0]).end()
            closing = end - 1 if match[0][-1] in "\"'" else end  # a literal left open has no closing quote
            code[inside:closing] = blank(text[inside:closing])
    # A directive spelt with the digraph is read as one.
    directives = [DIGRAPH_DIRECTIVE.sub(r"\1 #", "".join(each)) for each in (uncommented, code)]
    return Source(text, directives[0], directives[1], comments)
