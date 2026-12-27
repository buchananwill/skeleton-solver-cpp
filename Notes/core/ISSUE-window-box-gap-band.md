---
title: "A notch tip held about 1e-8 short of a wall fails between the held window and the held box"
type: issue
area: core
status: open
date: 2026-12-24
---

# A notch tip held about 1e-8 short of a wall fails between the held window and the held box

A reflex tip held short of a facing wall solves at every gap tried but a band, from a perpendicular gap of 1e-8 in unit
space to under 2e-8, where the solve completes with a causality violation or fails a step. The band is the space between
two of upstream's held bars, both 1e-8, and this library is to reproduce it until parity (scope 25). Today it
refuses both exhibits as `outline_touches_itself`. From its unit on, the
[self-contact check](./self-contact-check-decisions.md) lets these shapes through and the parity check compares them by bits.

The same band is silent and wrong between nearly collinear walls, with no tip and no contact:
[the lost collapse](./ISSUE-collinear-walls-lost-collapse.md) (SSC.F184).

## Exhibit

Each is solved with every option at its default. The tip is written in full because it must land in the band.

The tip 1.2e-8 of unit space short of the wall from (38, -12) to (-4, -36), which completes with causality violations:

```json
[[38, -12], [-4, -36], [-30, -18], [-32, 14], [16.999999618965294, -23.999999333189265], [4, 32], [28, 24]]
```

The same gap short of the wall from (28, 14) to (32, -12), which fails a step:

```json
[[32, -12], [8, -30], [-8, -34], [-32, -14], [29.999999240930535, 0.9999998832200825], [-34, 20], [-10, 38], [8, 30], [28, 14]]
```

## What the pin returns

Measured on 2026-12-24 at upstream `6ae0121` on Node 22.24, in scratch. Failures of 780, over 60 star shapes in 13 views, by
the tip's perpendicular distance from the wall in unit space:

| 9.8e-9 | 1.02e-8 | 1.1e-8 | 1.2e-8 | 1.4e-8 | 1.6e-8 | 1.72e-8 | 1.8e-8 | 2e-8 |
|---|---|---|---|---|---|---|---|---:|
| 0 | 770 | 750 | 589 | 227 | 57 | 13 | 4 | 0 |

At 1.02e-8, of 150 shapes, 94 complete with `causality-violation` and 56 fail a step. Scaling the shapes by 0.76, 1.38, 3.1
and 8 leaves the counts the same at every gap but 1e-8 itself, so the band follows unit space and not the side.

## The trace

`HELD_SIMULTANEITY_WINDOW` and `ARITHMETIC_SAME_POINT_BOX` in `constants.ts`, moved one at a time in a scratch copy, over 60
shapes:

| Bar moved | Failures run from | To about |
|---|---|---|
| none | 1e-8 | 1.6e-8 |
| window to 1e-9 | 1e-9 | 1.6e-8 |
| window to 1e-7 | no failures | |
| box to 1e-9 | no failures | |
| box to 1e-7 | 1e-8 | 1.5e-7 |

`POINT_ON_RAY_SINE_BAR` and `ZERO_RATE_SINE_BAR` moved either way change nothing. So the window sets the bottom of the band:
below it the events are one layer. The box sets the top: at the top edge the nearest new node is a component box of 1e-8 to
1.15e-8 from the tip, so above it the new node is a node of its own. Between them the events are separate layers but `findOrAddNode`
still joins the later one onto the tip's node. `constants.ts` describes that failure where it explains why the two bars are
one matched pair. Why the bottom edge reads the perpendicular gap, sharp to eight digits across shapes, rather than the
split's own arrival was not derived. The keyhole families show no band: 0 failures of 100 at each of ten gaps from 5e-9 to
5e-8, on both forms. Other near contacts were not swept in it.

## Correct result

Each exhibit returns a complete result with no diagnostic, whose maximum offset continues the shape's values either side of
the band: within 1e-6 of 11.88366 for the first and of 12.51742 for the second.

## The tests

[The self-contact check's unit](./self-contact-check-decisions.md), decision 54, adds them, red from that unit on:

- `skeleton.solve_contact.gap_band.causality`
- `skeleton.solve_contact.gap_band.step_failure`

## The cure

None is designed. Upstream's stated target moves both bars together to arithmetic bars, and three such moves are recorded
there as measured stops. After parity it is this repository's to try, in node 14 at the latest (scope 25).
