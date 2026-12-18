"""A C++ source as the text rules, the branch check and the waivers' reader see it: comments and literals apart.

Lint decisions 53, 80 and 81.
"""

from __future__ import annotations

import re
from bisect import bisect_right
from collections.abc import Callable, Sequence
from itertools import accumulate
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
# GCC and clang splice a backslash, blanks and a newline too, with a warning.
LINE_CONTINUATION = re.compile(r"\\[ \t]*\n")


class Source(NamedTuple):
    text: str
    uncommented: str  # comments blanked
    code: str  # comments and literal contents blanked; include paths kept
    comments: list[tuple[int, str]]  # each comment, with the offset it starts at


def line_finder(text: str) -> Callable[[int], int]:
    """The line of any offset in the text, from one pass over it however often it is asked."""
    line_starts = [newline.end() for newline in re.finditer("\n", text)]

    def line_at(offset: int) -> int:
        return bisect_right(line_starts, offset) + 1

    return line_at


class Splice(NamedTuple):
    text: str
    original_offset: Callable[[int], int]  # where an offset in the spliced text stands in the text it was spliced from


def splice(text: str) -> Splice:
    """The text with each backslash-newline removed, as translation phase 2 splices it."""
    pieces = LINE_CONTINUATION.split(text)
    spliced_starts = list(accumulate((len(piece) for piece in pieces[:-1]), initial=0))
    removed_before = list(accumulate((len(found[0]) for found in LINE_CONTINUATION.finditer(text)), initial=0))

    def original_offset(offset: int) -> int:
        # The piece holding the offset starts after the continuations before it, which took what they spanned.
        return offset + removed_before[bisect_right(spliced_starts, offset) - 1]

    return Splice("".join(pieces), original_offset)


def without_comment_breaks(view: str, comments: Sequence[tuple[int, str]]) -> str:
    """A view with each comment on one line, as translation phase 3 makes a comment one space; offsets are kept."""
    pieces: list[str] = []
    at = 0
    for start, comment in comments:
        end = start + len(comment)
        pieces += (view[at:start], view[start:end].replace("\n", " "))
        at = end
    return "".join((*pieces, view[at:]))


def blank(text: str) -> str:
    return re.sub(r"[^\n]", " ", text)


def scan(text: str) -> Source:
    uncommented = list(text)
    code = list(text)
    comments = []
    include_literals = {prefix.end() for prefix in INCLUDE_PREFIX.finditer(text)}
    for match in TOKEN.finditer(text):
        start, end = match.span()
        if match["comment"]:
            uncommented[start:end] = code[start:end] = blank(match[0])
            comments.append((start, match[0]))
        elif match["literal"] and start not in include_literals:
            inside = start + re.search(r"[\"']", match[0]).end()
            closing = end - 1 if match[0][-1] in "\"'" else end  # a literal left open has no closing quote
            code[inside:closing] = blank(text[inside:closing])
    # A directive spelt with the digraph is read as one.
    directives = [DIGRAPH_DIRECTIVE.sub(r"\1 #", "".join(each)) for each in (uncommented, code)]
    return Source(text, directives[0], directives[1], comments)
