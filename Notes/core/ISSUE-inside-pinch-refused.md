---
title: "An outline pinched on its inside is refused although splitting at the contact solves it"
type: issue
area: core
status: open
date: 2026-12-24
---

# An outline pinched on its inside is refused although splitting at the contact solves it

A single loop that touches itself exactly, or passes through its own wall by under the floor, so that its interior narrows
to a point, such as a notch tip landing on the far wall or two lobes sharing a corner, is refused as
`outline_touches_itself`. A tip held short of the wall is not this note's: it follows upstream (SSC.D588). The region it encloses is sound: it is two pieces
joined at a point, and each piece solves. The user ruled on 2026-12-24 that it stays refused by name until it is cured
(SSC.D576), so this note holds the defect under [DIFF-03 and DIFF-73](./difference-register.md), and upstream's behaviour
on these shapes is not followed: upstream solves them whole, and fails or flags most of them. A loop that also crosses
itself anywhere, such as an inner loop wound alike, is `ambivalent_winding_order` and no part of this note (SSC.D586).

## Exhibit

Each is solved with every option at its default. The coordinates are exact.

Two lobes at a corner:

```json
[[0, 0], [-8, -6], [-8, 6], [0, 0], [8, 6], [8, -6]]
```

A notch tip on the far wall, its tip (17, -24) the midpoint of the edge from (38, -12) to (-4, -36):

```json
[[38, -12], [-4, -36], [-30, -18], [-32, 14], [17, -24], [4, 32], [28, 24]]
```

## What the pin returns

Measured on 2026-12-24 at upstream `6ae0121` on Node 22.24. Both exhibits return `complete: false` with a `step-failure`
and `unresolved-edges`. Each of their two pieces solved alone is complete with no diagnostics. Over 500 seeded notch tips,
287 fail a step, 1 is complete but flagged and 212 are clean (SSC.F162); all 500 are clean as two pieces (SSC.F163).

## Correct result

`solve_skeleton` returns a complete result with no blocking diagnostic, whose maximum offset is the greater of the pieces':
3 for the lobes, each a triangle of area 48 and semi-perimeter 16, and 11.883661706000668 for the notch tip.

## The tests

[The self-contact check's unit](./self-contact-check-decisions.md), decision 40, adds them, red from that unit on:

- `skeleton.solve_contact.inside_pinch.two_lobes`
- `skeleton.solve_contact.inside_pinch.notch_tip`

## The cure

Splitting at the contact, after parity, in node 13's scope, with node 14 the fallback (SSC.D576). Why some shapes reach
upstream's throw in `algorithm-complex-cases.ts` was not traced, and joining the pieces' graphs at the contact has not been
tried (SSC.F163).
