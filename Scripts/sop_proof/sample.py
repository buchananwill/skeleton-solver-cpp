"""Summarise the closed outlines in a text file: one "x,y" point per line, a blank line between outlines."""

from __future__ import annotations

import math
import struct
import sys
from pathlib import Path

Point = tuple[float, float]


def read_outlines(lines: list[str]) -> list[list[Point]]:
    outlines: list[list[Point]] = [[]]
    for line in lines:
        if line.strip():
            fields = line.split(",")
            if len(fields) == 2:
                try:
                    point = (float(fields[0]), float(fields[1]))
                    if point not in outlines[-1]:
                        outlines[-1].append(point)
                except ValueError:
                    print(f"skipped: {line}", file=sys.stderr)
        else:
            outlines.append([])
    return [outline for outline in outlines if outline]


def next_point(outline: list[Point], index: int) -> Point:
    return outline[(index + 1) % len(outline)]


def previous_point(outline: list[Point], index: int) -> Point:
    return outline[(index - 1) % len(outline)]


def signed_area(outline: list[Point]) -> float:
    twice_area = 0.0
    for index, (x, y) in enumerate(outline):
        after = next_point(outline, index)
        twice_area += x * after[1] - after[0] * y
    return twice_area / 2.0


def reflex_corners(outline: list[Point]) -> int:
    winding = math.copysign(1.0, signed_area(outline))
    corners = 0
    for index, (x, y) in enumerate(outline):
        before = previous_point(outline, index)
        after = next_point(outline, index)
        turn = (x - before[0]) * (after[1] - y) - (y - before[1]) * (after[0] - x)
        if turn * winding < 0.0:
            corners += 1
    return corners


def longest_edge(outline: list[Point]) -> float:
    longest = 0.0
    for index, point in enumerate(outline):
        length = math.dist(point, next_point(outline, index))
        if length > longest:
            longest = length
    return longest


def mirrored(outline: list[Point]) -> list[Point]:
    return [(-x, y) for x, y in reversed(outline)]


def summarise(path: Path) -> list[str]:
    rows = []
    for outline in read_outlines(path.read_text(encoding="utf-8").splitlines()):
        count = 2 * len(outline)
        words = struct.unpack(f"<{count}Q", struct.pack(f"<{count}d", *(value for point in outline for value in point)))
        fingerprint = 0
        for word in words:
            fingerprint = ((fingerprint << 5) ^ (fingerprint >> 59) ^ word) & 0xFFFFFFFFFFFFFFFF
        rows.append(f"{fingerprint:016x} points={len(outline)} area={abs(signed_area(outline)):.3f} "
                    f"reflex={reflex_corners(outline)} longest={longest_edge(outline):.3f}")
    return rows


def main() -> int:
    # get the rows for the file named on the command line
    rows = summarise(Path(sys.argv[1]))
    # print each row
    for row in rows:
        print(row)
    # return zero
    return 0


if __name__ == "__main__":
    sys.exit(main())
