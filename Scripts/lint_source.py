"""A C++ source as the text rules, the branch check and the waivers' reader see it: comments and literals apart.

Lint decisions 53, 80 and 81.
"""

from __future__ import annotations

import re
from bisect import bisect_right
from collections.abc import Callable, Iterable, Iterator, Sequence
from itertools import accumulate
from typing import NamedTuple

DIGRAPH = "%:"  # of `#`
DIRECTIVE = r"^[ \t]*#"  # where a preprocessor directive starts, in a text whose digraphs are spelt out
# Two of them are the digraph of `##`, which starts no directive.
DIGRAPH_DIRECTIVE = re.compile(rf"^([ \t]*){DIGRAPH}(?!{DIGRAPH})", re.MULTILINE)
INCLUDE_PREFIX = re.compile(rf"^[ \t]*(?:#|{DIGRAPH})[^\S\n]*include[^\S\n]*", re.MULTILINE)
CONTINUED_LINE = r"(?:\\\n|[^\n])*"  # the rest of a line, and of each line that a backslash joins to it
# A directive, with the lines that its continuations join to it, in a `Source.code` text.
DIRECTIVE_WITH_CONTINUATIONS = re.compile(rf"{DIRECTIVE}{CONTINUED_LINE}", re.MULTILINE)
# A comment or a raw literal that is never closed runs to the end of the text, so that each is scanned once.
TOKEN = re.compile(
    rf"""(?P<comment>//{CONTINUED_LINE}|/\*.*?(?:\*/|\Z))"""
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


def without_continuations(text: str, continuations: Sequence[tuple[int, int]]) -> Splice:
    """The text with those of its spans removed, which are in order."""
    starts = [0, *(end for _, end in continuations)]
    ends = [*(start for start, _ in continuations), len(text)]
    pieces = [text[start:end] for start, end in zip(starts, ends)]
    spliced_starts = list(accumulate((len(piece) for piece in pieces[:-1]), initial=0))
    removed_before = [start - spliced for start, spliced in zip(starts, spliced_starts)]

    def original_offset(offset: int) -> int:
        # The piece holding the offset starts after the continuations before it, which took what they spanned.
        return offset + removed_before[bisect_right(spliced_starts, offset) - 1]

    return Splice("".join(pieces), original_offset)


def raw_literal_spans(text: str, continuations: Sequence[tuple[int, int]]) -> Iterator[tuple[int, int]]:
    """Where each raw literal stands in the text, from its initial double quote. Its opening is read with the
    continuations removed, and its end as the file has it, since translation reverts them between its quotes."""
    spliced = without_continuations(text, continuations)
    ends = [end for _, end in continuations]
    removed_by = list(accumulate((end - start for start, end in continuations), initial=0))
    at = 0
    while token := TOKEN.search(spliced.text, at):
        at = token.end()
        if token["delimiter"] is None:
            continue
        start = spliced.original_offset(token.start() + token[0].index('"'))
        closing = f'){token["delimiter"]}"'
        found = text.find(closing, start)
        end = len(text) if found == -1 else found + len(closing)
        yield start, end
        at = end - removed_by[bisect_right(ends, end)]


def splice(text: str) -> Splice:
    """The text with each backslash-newline removed, as translation phase 2 splices it, but within a raw literal."""
    continuations = [found.span() for found in LINE_CONTINUATION.finditer(text)]
    raw = list(raw_literal_spans(text, continuations))
    raw_starts = [start for start, _ in raw]

    def reverted(start: int) -> bool:
        before = bisect_right(raw_starts, start)
        return before > 0 and start < raw[before - 1][1]

    return without_continuations(text, [span for span in continuations if not reverted(span[0])])


def with_spans_replaced(text: str, spans: Iterable[tuple[int, int]], replacement: Callable[[str], str]) -> str:
    """The text with what each span holds replaced, in one pass however the spans are ordered and nest."""
    pieces: list[str] = []
    at = 0
    for start, end in sorted(spans):
        if end > at:
            start = max(start, at)
            pieces += (text[at:start], replacement(text[start:end]))
            at = end
    return "".join((*pieces, text[at:]))


def on_one_line(text: str) -> str:
    return text.replace("\n", " ")


def without_comment_breaks(view: str, comments: Sequence[tuple[int, str]]) -> str:
    """A view with each comment on one line, as translation phase 3 makes a comment one space; offsets are kept."""
    return with_spans_replaced(view, [(start, start + len(comment)) for start, comment in comments], on_one_line)


class Translation(NamedTuple):
    source: Source  # the views of the text as translation phases 2 and 3 leave it
    line_at: Callable[[int], int]  # the line of the file on which an offset in a view stands


def translate(text: str) -> Translation:
    spliced = splice(text)
    read = scan(spliced.text)
    joined = read._replace(uncommented=without_comment_breaks(read.uncommented, read.comments),
                           code=without_comment_breaks(read.code, read.comments))
    line_of_original = line_finder(text)

    def line_at(offset: int) -> int:
        return line_of_original(spliced.original_offset(offset))

    return Translation(joined, line_at)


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
