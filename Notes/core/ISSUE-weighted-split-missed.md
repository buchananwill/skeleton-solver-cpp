---
title: "Weighted splits are missed, and edges run backwards in time"
type: issue
area: core
status: open
date: 2026-12-17
---

# Weighted splits are missed, and edges run backwards in time

On weighted input the solver misses split events. A solve then completes with interior edges that end earlier than
they start, or fails. Upstream's note suggests two mechanisms, both rules that hold only at unit weights: a secondary
reflex bisector is never asked for a split, and reflexness is read from the weighted bisector's direction rather than
from the corner's turn. Recorded under the [reference retirement spec](./reference-retirement-decisions.md), decision
21. **Nodes 7 and 8 port it.**

## Exhibit

Five inputs, the cases of upstream's `weighted-time-order.test.ts`. Each is solved with the holes and weights shown
and every other option at its default. A missing `weights` key means unit weights, and a missing `holes` key none.

Fuzz 199:

```json
{
  "outline": [
    [4.644951381349675, -6.755622066955957], [-4.676706086567728, -1.8051107689625472],
    [-5.856314077244432, 4.453583238847551], [-7.110811353116291, 6.3960198401196955],
    [-4.502168286839199, 5.304885333975109]
  ],
  "holes": [
    {
      "vertices": [
        [-2.3583155490914054, -0.9530021836380875], [-3.4866321902198325, -0.4669003737703935],
        [-4.160980778008071, -1.220304781069897], [-2.7476422531883373, -1.851482057156852],
        [-2.1273971586308535, -1.3570563212188393]
      ],
      "weights": [
        1.3717782009392976, 0.8257213525474071, 0.9963533831760287, 1.449862015619874, 0.7138404082506895
      ]
    }
  ]
}
```

Fuzz 800:

```json
{
  "outline": [
    [-6.602335913977526, -6.668006139997473], [-3.9093524745943293, -3.878506030517579],
    [-2.9418017942056904, 7.4402662313086765], [7.43598864339516, 4.6463272407510114],
    [8.884075923577859, 0.19246328079157604]
  ],
  "holes": [
    {
      "vertices": [
        [0.2036690305547324, 1.9084273014829778], [0.46946680657551365, 2.3683546680153773],
        [-1.1255716930776942, 2.8056253542568053], [-1.4397061894934629, 2.8790860196263273],
        [0.26703867470469356, 1.4037669775484787]
      ],
      "weights": [
        0.9728379851207136, 1.2841023184359073, 1.1056124160066247, 0.8931953536346554, 1.1638014920055866
      ]
    }
  ]
}
```

Fuzz 139:

```json
{
  "outline": [
    [7.77980530363758, -4.37250839351537], [-2.0839613812627804, -9.418724644114338],
    [-4.0776719242663475, -5.033886572358891], [-5.669201715626355, -1.0269455579234053],
    [-7.625427329999916, 0.8879481266712327], [-7.972155331377354, 2.062775843180972],
    [-6.117117137536095, 5.299566350670847], [8.60694939356697, 0.5832995238042615]
  ],
  "holes": [
    {
      "vertices": [
        [-5.510333638428296, 2.958206949707184], [-5.57826028224894, 3.1355792519887378],
        [-5.718861317723843, 3.0875843365772186], [-6.085686817520632, 3.0113902513344666],
        [-6.1481470210383, 2.78184923994022]
      ],
      "weights": [
        0.9488593719899654, 1.1206445002928376, 0.7394697891548275, 0.8585677253082394, 0.997987462207675
      ]
    },
    {
      "vertices": [
        [-0.8471440851927066, -5.228484662841618], [-1.885711451656845, -4.2538578999393515],
        [-2.271765642524117, -4.353280087751914], [-3.4228926739023375, -4.480785690271183],
        [-3.313875482078866, -5.135688543205228], [-1.6332965112443547, -7.112023584187958]
      ],
      "weights": [
        1.3525788301602006, 1.3293772913515567, 1.3454960988834501, 0.869056830741465, 1.0938364401459695,
        0.8600298138335347
      ]
    }
  ]
}
```

Fuzz 147:

```json
{
  "outline": [
    [5.923079498004734, -0.1713378555338003], [2.401883588600462, -1.2806078059524135],
    [1.3022974957801552, -1.5867918178415665], [3.0108975486652887, -7.76956801766187],
    [-2.6442745993218235, -8.964820521275756], [0.09005796436641586, 2.595975424656179],
    [6.619116675708805, 4.326486552930545]
  ],
  "weights": [
    1.4820723602548243, 1.1649640571326016, 1.1237987250089645, 1.059144739806652, 1.4333649205043912,
    0.9666668130084872, 1.438003096729517
  ]
}
```

Fuzz 138:

```json
{
  "outline": [
    [0.15787535625951496, -4.804208917022127], [-2.062023612171879, -1.9386386163760727],
    [-8.41758414381089, -1.955849803234976], [-7.195861956604123, 4.411866299047293],
    [1.7786980909564174, 4.557528821571131], [0.7720089168703295, 1.896508598321967],
    [2.7148462647050873, 2.5401482210520556], [6.936145514102714, 3.894288976340948]
  ],
  "weights": [
    0.7998054536059498, 0.9329725854098796, 1.3161114612594247, 0.9600393081083893, 1.4540400480851532,
    1.1018779234960676, 1.2871540801599621, 1.3080091727897525
  ]
}
```

## What the pin returns

Measured on 2026-12-17 at upstream `206b78d9c5604c3f42eea67ad9ea30da7d26be00`, core's source transpiled without type
checking, under Node 24.6.0. All five cases are red in upstream's test file. Edge and node ids are the solver's. `T` is
a node's time as that file defines it: its distance from a parent wall's line, divided by that wall's weight.

| Case | `complete` | What comes back |
|---|---|---|
| 199 | false | Edges 26 and 29 run backwards, from `T` 0.960 and 0.994 to 0.787. Two `causality-violation` diagnostics of the offset oracle, two of the direction oracle and two `holed-time-order-violation` name those edges |
| 800 | false | `step-failure`, "Unable to generate any collisions from graph context"; edges 15, 22, 26 and 28 unresolved |
| 139 | false | `step-failure` and `multi-ring-step-refused`: a ring's polygon crosses itself at time 0.0242, so it cannot be classed as outer or inner; 19 interior edges unresolved |
| 147 | **true** | Edges 16 and 17 run backwards, from `T` 1.699 and 1.706 to 0.671. Two `causality-violation` diagnostics of the offset oracle and two of the direction oracle |
| 138 | false | `step-failure`, "Unable to generate any collisions from graph context"; edges 10, 16, 18 and 19 unresolved |

At that pin case 147 is the one reported complete, and case 199 is stopped by upstream's guard on holed solves; case 199
is cured since (see "After the reflex fix").

## Correct result

Every case completes, and **no interior edge runs backwards in time**: for every interior edge with a target,
`T(target) >= T(source) - 1e-9 * extent`, where `extent` is the largest absolute outline coordinate, or 1 if smaller.

## Upstream's note and tests

- `docs/notes/ISSUE-skeleton-weighted-edge-runs-backwards-in-time.md`.
- `packages/core/tests/straight-skeleton/weighted-time-order.test.ts`, red by design: the five cases above.
- `packages/core/tests/straight-skeleton/holed-guard.test.ts`, which at `6ae0121` names scan 2072 as the guard's weighted
  time-order specimen and holds case 199 in its sound block.

## After the reflex fix

Upstream's `6ae0121` reads reflexness from the walls' turn where the weights differ (SSC.D354, SSC.D366). Case 199 then
solves soundly and is cured; its test there moved to the guard's sound block, and the C++ port carries the rule. Cases
800, 139, 147 and 138 are measured only at the earlier pin above, and upstream's reproducers 2a, 2b, 3a and 3b stay red.

## Family cases with the same symptom

Five cases of the family `weighted_rosters`, the clean single fixtures under weights cycling 1, 1.5, 2, 1.25 from edge
0, show this note's symptom in upstream's records at `6ae0121`, which carry the reflex fix. **That they share a cause
with the five inputs above is not established.** Their inputs are the committed cases under
`tests/oracle/solve/weighted_rosters/`, and each should complete with no edge running backwards in time.

| Case | `complete` | What the record holds |
|---|---|---|
| `missing_edge_at_node_11` | true | Offset and direction `causality-violation` on edges 19 and 20 |
| `premature_split_octagon` | true | Offset and direction `causality-violation` on edges 19 and 20 |
| `premature_bisector_split_fails` | true | Offset and direction `causality-violation` on edges 88 and 91 |
| `premature_bisector_split_passes` | true | Offset and direction `causality-violation` on edges 88 and 91 |
| `slightly_deformed_peanut_1` | false | `step-failure`; edges 82, 87, 90 and 91 have no target |

## Where it is pinned

Each row asserts the correct result above and is a known red, except `holed_specimens_scan_2072`'s, which asserts
soundness alone: scan 2072 is the guard's weighted time-order specimen, no exhibit of this note (SSC.D368, SSC.D532).
Each is predicted from upstream's committed records by the soundness rules of
[node 7's decision spec](./single-loop-proof-decisions.md), decision 9; the built suite decides.

- `skeleton.solve_sound_roster.family.exhibits_fuzz_147`
- `skeleton.solve_sound_roster.family.exhibits_fuzz_138`
- `skeleton.solve_sound_weighted_rosters.family.weighted_rosters_missing_edge_at_node_11`
- `skeleton.solve_sound_weighted_rosters.family.weighted_rosters_premature_split_octagon`
- `skeleton.solve_sound_weighted_rosters.family.weighted_rosters_premature_bisector_split_fails`
- `skeleton.solve_sound_weighted_rosters.family.weighted_rosters_premature_bisector_split_passes`
- `skeleton.solve_sound_weighted_rosters.family.weighted_rosters_slightly_deformed_peanut_1`
- `skeleton.solve_sound_holed_exhibits.family.holed_exhibits_fuzz_800`
- `skeleton.solve_sound_holed_exhibits.family.holed_exhibits_fuzz_139`
- `skeleton.solve_sound_holed_specimens.family.holed_specimens_scan_2072`
