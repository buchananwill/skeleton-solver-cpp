---
title: "Inside pinches: exhibits for node 13's sanitiser"
type: commentary
area: core
status: active
date: 2026-12-26
---

# Inside pinches: exhibits for node 13's sanitiser

An outline that touches itself exactly from its inside, or is past by a hair, is refused as `outline_touches_itself`.
That refusal is the solve's contract and no defect (SSC.D608), so it has no failing test. The cure is node 13's explicit
sanitiser: it cuts at the contact, and each region is solved alone. These two exhibits are exit tests of that node.

## Exhibits

Each is solved with every option at its default. The coordinates are exact.

Two lobes at a corner:

```json
[[0, 0], [-8, -6], [-8, 6], [0, 0], [8, 6], [8, -6]]
```

A notch tip on the far wall, its tip (17, -24) the midpoint of the edge from (38, -12) to (-4, -36):

```json
[[38, -12], [-4, -36], [-30, -18], [-32, 14], [17, -24], [4, 32], [28, 24]]
```

## What node 13 owes on them

Sanitised, each gives two regions. Each region solves complete with no blocking diagnostic, and the greater maximum
offset of the two is 3 for the lobes, each a triangle of area 48 and semi-perimeter 16, and 11.883661706000668 for the
notch tip.

## What is known

At upstream `6ae0121` both wholes return `complete: false` with a step failure. Cut at the contact, both pieces were
shown right on 301 of 301 exact waists and 3,900 of 3,900 notch tips, and their nodes are the whole's wherever the whole
is shown right (SSC.F191). A tip past the wall is a crossing, so its repair needs a tolerance, which is the caller's to
ask for (scope 66).
