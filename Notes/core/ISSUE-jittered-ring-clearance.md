---
title: "A jittered ring completes with a node past its clearance"
type: issue
area: core
status: open
date: 2026-12-21
---

# A jittered ring completes with a node past its clearance

A 32-gon whose vertices are jittered off a circle completes at its own place, reports complete, and places one
interior node where the wavefront had already passed, so that the clearance oracle reports it. It is neither the
[far translation](./ISSUE-far-translation-causality.md) defect, which needs the shape moved far from the origin, nor
the [samples just off an edge](./ISSUE-near-floor-jitter-backwards.md) defect, which needs vertices sampled along an
edge; the offset and direction oracles find nothing here. Ruled an issue of its own by
[node 7's decision spec](./single-loop-proof-decisions.md), decision 18. **Node 7 ports it.**

## Exhibit

The committed corpus case `sweep_ladder/ladder_10x_s4`, upstream's `ladder:10x:s4`: its near-regular 32-gon, jittered by
the sweep's `jitterCell` at multiple 10 and seed 4. A single loop of 32 vertices, solved with every
option at its default and every weight 1.

```json
{
  "outline": [
    [447.11781747865643, 270.7364416803335], [438.58191317676705, 242.59746005569764],
    [424.72042588521634, 216.66446555687094], [406.06599182147136, 193.9340112537331],
    [383.335542275189, 175.27956960354518], [357.40253094352965, 161.41806227222764],
    [329.26356225211384, 152.88223049201937], [300.00000172612624, 150.00001460076936],
    [270.7364470023417, 152.88220736652488], [242.59749930004517, 161.41809596670322],
    [216.66449381947882, 175.27955643526332], [193.93397369924412, 193.93400010744588],
    [175.27954431334737, 216.664480179575], [161.41807177765816, 242.59747571738885],
    [152.88220529094326, 270.736422349935], [149.99999912709322, 300.000002401221],
    [152.88222376858172, 329.2635240243093], [161.41808855965184, 357.40250910777155],
    [175.27954793985612, 383.33553778396754], [193.93395645486547, 406.0660246032713],
    [216.6644517448106, 424.72044525486325], [242.59746395449946, 438.5819570925203],
    [270.736472852047, 447.1178173368782], [299.9999910016307, 449.9999811708804],
    [329.2635578237044, 447.1177919801859], [357.4024889056611, 438.5819459036776],
    [383.33556234510155, 424.7204120929479], [406.0660160774886, 406.06604148117384],
    [424.72045313423115, 383.3355382571288], [438.581958852459, 357.4025022018842],
    [447.1178081027298, 329.2635400106782], [449.9999978803901, 300.00001208514]
  ]
}
```

## What the pin returns

Read from the committed record of `tests/oracle/cases/sweep_ladder/ladder_10x_s4.case`, which upstream at `6ae0121`
produced under Node 24.6.0. Node ids are the solver's, and every length is in unit space.

- **`complete: true`**, with the 32 vertices kept and no vertex removed.
- One diagnostic, `causality-violation`, clearance oracle: node 49 lies **1.7317890259604951e-6** short of its
  clearance, beyond the solve's perceptual floor.

## Correct result

The input completes with **no causality violation**: every interior node lies at least as far from the boundary as the
slowest wall's front had travelled by its date, within the perceptual floor.

## Where it is pinned

- `skeleton.solve_sound.corpus.sweep_ladder_ladder_10x_s4` is its known-red row, which asserts that correct result
  (node 7's decision spec, decision 17). The row and its manifest line land with node 7's suite unit, and the invariant
  that finds the node is `find_unsoundness`'s clearance oracle in `tests/solve_invariants.h`.
- No step row exists for this case, as upstream records it signalling (decisions 7 and 17). The node and its shortfall
  are *(measured)* from the committed record; that no other corpus cell shares the cause is *(unmeasured)*.
