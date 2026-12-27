---
title: "A straight bisector between collinear walls breaks the skeleton"
type: issue
area: core
status: open
date: 2026-12-17
---

# A straight bisector between collinear walls breaks the skeleton

Where two walls are collinear and face the same way, the solver can bear a straight bisector between them. That
bisector is correct, and the one-ring steps that follow can mishandle it: they leave a zero-length self-loop that is
not culled, meet a ring of two or three straight bisectors that the pair or triangle handler cannot close, or, on
rotated input, misplace nodes. Recorded under the [reference retirement spec](./reference-retirement-decisions.md),
decision 21. **Nodes 7 and 8 port it.** A far worse symptom on the same precondition, a grossly wrong and silent
skeleton, has [its own note](./ISSUE-collinear-walls-lost-collapse.md) (SSC.F176); a shared cause is inferred.

## Exhibit

Six inputs. Each is solved with the holes shown, unit weights and every other option at its default. The first four
fail on the solve itself. The last two are stopped by upstream's guard on holed solves.

Seed 795, a single loop:

```json
{
  "outline": [
    [0, 1300], [300, 1300], [300, 1200], [800, 1200], [800, 1100], [1200, 1100], [1200, 900], [1700, 900],
    [1700, 300], [1200, 300], [1200, 100], [600, 100], [600, 600], [300, 600], [300, 400], [0, 400]
  ]
}
```

Seed 10, two holes in an outline with two wings:

```json
{
  "outline": [
    [1500, 400], [900, 400], [900, 0], [100, 0], [100, 1800], [1500, 1800], [1500, 1600], [2300, 1600], [2300, 500],
    [1500, 500]
  ],
  "holes": [
    {"vertices": [[500, 700], [1100, 700], [1100, 1300], [500, 1300]]},
    {"vertices": [[1500, 800], [1700, 800], [1700, 1200], [1500, 1200]]}
  ]
}
```

Three holes in a row:

```json
{
  "outline": [[0, 0], [0, 250], [950, 250], [950, 0]],
  "holes": [
    {"vertices": [[100, 100], [300, 100], [300, 200], [100, 200]]},
    {"vertices": [[400, 100], [650, 100], [650, 200], [400, 200]]},
    {"vertices": [[750, 100], [850, 100], [850, 200], [750, 200]]}
  ]
}
```

Grid draw uniform-1-129:

```json
{
  "outline": [[0, 0], [0, 1300], [900, 1300], [900, 500], [1100, 500], [1100, 200], [900, 200], [900, 0]],
  "holes": [
    {"vertices": [[100, 200], [600, 200], [600, 500], [100, 500]]},
    {"vertices": [[350, 650], [600, 650], [600, 750], [350, 750]]}
  ]
}
```

K2, three holes in a turned rectangle:

```json
{
  "outline": [
    [-778.2175857176126, -390.7012999936986], [-1333.2755067593791, 185.41561894619156],
    [-829.1732026869752, 671.0912998577373], [-274.1152816452086, 94.97438091784716]
  ],
  "holes": [
    {
      "vertices": [
        [-559.5413663778883, -41.157724605329065], [-698.30584663833, 102.87150512964348],
        [-914.3496912407887, -105.27521526101901], [-775.585210980347, -249.30444499599156]
      ]
    },
    {
      "vertices": [
        [-981.0995566337441, 108.13625460417438], [-1050.481796763965, 180.15086947166066],
        [-1122.4964116314513, 110.7686293414398], [-1053.1141715012304, 38.75401447395353]
      ]
    },
    {
      "vertices": [
        [-765.0557120312853, 316.2829749948369], [-903.8201922917269, 460.3122047298094],
        [-975.8348071592131, 390.9299645995886], [-837.0703268987716, 246.90073486461603]
      ]
    }
  ]
}
```

K2's rotated sibling, two holes turned by 1.4643 rad about the origin:

```json
{
  "outline": [
    [0, 0], [-397.7338494803327, 42.518054724505326], [-302.0682263501957, 937.419216055254],
    [95.66562313013699, 894.9011613307487]
  ],
  "holes": [
    {
      "vertices": [
        [-46.28589396445152, 507.79682553154225], [-35.656380283325184, 607.2302879016254],
        [-135.08984265340837, 617.8598015827517], [-145.7193563345347, 518.4263392126686]
      ]
    },
    {
      "vertices": [
        [-78.17443500783051, 209.49643842129268], [-67.54492132670418, 308.92990079137587],
        [-166.97838369678735, 319.55941447250217], [-177.6078973779137, 220.125952102419]
      ]
    }
  ]
}
```

## What the pin returns

Measured on 2026-12-17 at upstream `206b78d9c5604c3f42eea67ad9ea30da7d26be00`, core's source transpiled without type
checking, under Node 24.6.0. Edge and node ids are the solver's.

| Input | `complete` | What comes back |
|---|---|---|
| Seed 795 | **true** | No diagnostic. Interior edge 43 is a self-loop at node 23 and is not culled |
| Seed 10 | false | `step-failure`, "Unable to generate any collision from last two edges", on edges 53 and 57, both unresolved |
| Three in a row | false | `step-failure`, "Failed to collide interior edges in triangle", on edges 50, 51 and 56, all unresolved, with a `coaxial-completion` |
| Grid 129 | false | `step-failure`, "Unable to generate any collision from last two edges", on edges 44 and 49, both unresolved |
| K2 | false | `holed-equal-time-violation` at node 30 and three `holed-planarity-violation` |
| Rotated sibling | false | Node 21 is misplaced: two `causality-violation` (clearance and direction), one `holed-equal-time-violation` and three `holed-planarity-violation` |

## Correct result

**Every input completes and its skeleton is sound:** `complete` is true, no diagnostic is raised beyond the
informational ones, no interior edge that is not culled ends at its own source, and no two arcs cross or overlap.

## Upstream's note and tests

- `docs/notes/ISSUE-skeleton-straight-bisector-between-collinear-walls.md`, the umbrella note, and
  `docs/notes/ISSUE-skeleton-grid-draw-straight-bisector-pair.md` for draw 129.
- `packages/core/tests/straight-skeleton/straight-bisector.test.ts`, red by design: seed 795, seed 10 and the three
  holes in a row.
- `apps/building-shell/tests/holed-grid-fuzz.test.ts`, red by design for draw 129, as upstream's note states; it was
  not run here.
- `packages/core/tests/straight-skeleton/holed-guard.test.ts`, green on the guard for K2 and its rotated sibling.

## Where it is pinned

Each row asserts the correct result above and is a known red. It is predicted from upstream's committed records by
the soundness rules of [node 7's decision spec](./single-loop-proof-decisions.md), decision 9; the built suite
decides.

- `skeleton.solve_sound_roster.family.exhibits_seed_795`
- `skeleton.solve_sound_holed_exhibits.family.holed_exhibits_seed_10`
- `skeleton.solve_sound_holed_exhibits.family.holed_exhibits_three_holes_in_a_row`
- `skeleton.solve_sound_holed_exhibits.family.holed_exhibits_grid_129`
- `skeleton.solve_sound_holed_exhibits.family.holed_exhibits_k2`
- `skeleton.solve_sound_holed_exhibits.family.holed_exhibits_k2_rotated`
