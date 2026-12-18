"""A C++ source as the text rules, the branch check and the waivers' reader see it: comments and literals apart.

Foundation decision 53.
"""

from __future__ import annotations

import re
from typing import NamedTuple

DIGRAPH = "%:"  # of `#`
DIRECTIVE = r"^[ \t]*#"  # where a preprocessor directive starts, in a text whose digraphs are spelt out
DIGRAPH_DIRECTIVE = re.compile(rf"^([ \t]*){DIGRAPH}", re.MULTILINE)
TOKEN = re.compile(
    r"""(?P<comment>//(?:\\\n|[^\n])*|/\*.*?\*/)"""
    r"""|(?P<literal>R"(?P<delimiter>[^()\\\s]{0,16})\(.*?\)(?P=delimiter)"|"(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*')"""
    r"""|(?P<number>(?<!\w)\.?\d(?:[eEpP][+-]|'?[\w.])*)""",
    re.DOTALL)


class Source(NamedTuple):
    text: str
    uncommented: str  # comments blanked
    code: str  # comments and literal contents blanked; include paths kept
    comments: list[tuple[int, str]]  # each comment, with the line it starts on


def line_of(text: str, offset: int) -> int:
    return text.count("\n", 0, offset) + 1


def blank(text: str) -> str:
    return re.sub(r"[^\n]", " ", text)


def scan(text: str) -> Source:
    uncommented = list(text)
    code = list(text)
    comments = []
    for match in TOKEN.finditer(text):
        start, end = match.span()
        before = text[text.rfind("\n", 0, start) + 1:start]
        if match["comment"]:
            uncommented[start:end] = code[start:end] = blank(match[0])
            comments.append((line_of(text, start), match[0]))
        elif match["literal"] and not re.fullmatch(rf"\s*(?:#|{DIGRAPH})\s*include\s*", before):
            inside = start + re.search(r"[\"']", match[0]).end()
            code[inside:end - 1] = blank(text[inside:end - 1])
    # A directive spelt with the digraph is read as one.
    directives = [DIGRAPH_DIRECTIVE.sub(r"\1 #", "".join(each)) for each in (uncommented, code)]
    return Source(text, directives[0], directives[1], comments)
