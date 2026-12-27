---
title: "Difference Register"
type: technical-reference
area: core
status: active
date: 2026-12-17
---

# Difference Register

The library's deliberate deviations from upstream, and the candidate changes held for after parity. Its rules are the
[reference retirement spec](./reference-retirement-decisions.md), decisions 1 to 10. "Scope n" cites the
[scope spec](./standalone-solver-scope-decisions.md). "Upstream" is the TypeScript solver at
the pin, `6ae0121522a3c5b3b97389ca10457d404b31f8b6` since SSC.D366. Earlier rows were read at
`206b78d9c5604c3f42eea67ad9ea30da7d26be00`, whose solver differs in `solver-context.ts` alone.

- **A difference has one row and one id**, which is never renumbered or reused. A new row takes the next free id, which
  is **DIFF-76**.
- **A deviation** differs deliberately, on the authority named. **A candidate** changes nothing before parity, and its
  change is held for a decision after it.
- **A correction** is a deviation that fixes an objective error of upstream's, and may land before parity (SSC.D602).
  Where a difference is ambiguous, upstream is followed.
- **A candidate that is adopted** becomes a deviation under its id and cites the decision that adopted it, and one that
  is rejected keeps its row with that ruling, so that it is not proposed again.
- **A difference ruled to follow upstream** has no row here: it stays in the retirement spec.
- **A test of a deviation** carries `diff_nn` inside the feature part of `skeleton.<suite>.<feature>`. A differential
  test excuses a mismatch only by naming a deviation's id, and only for the inputs that row describes.
- **Until** names the event that ends the row's hold, and reads "none set" where no decision ends it.

## Deviations

| Id | Difference | Upstream | This library | Ruling | Authority | Until |
|---|---|---|---|---|---|---|
| DIFF-75 | A collapse between walls that face the same way and are nearly collinear | Can discard it and complete with no diagnostic and a wrong skeleton ([the issue](./ISSUE-collinear-walls-lost-collapse.md), SSC.F176, SSC.F183) | A correction, ruled and not yet built: the true skeleton. Its inputs are fixed by its spec, and until then it excuses no case from parity | deviation | SSC.D602 | upstream adopts it |
| DIFF-01 | Refusal transport | Throws, from the stepped entry too | Returns the refusal with upstream's kind and fields, and no snapshot when stepped | deviation | scope 21 | none set |
| DIFF-02 | A single loop that crosses itself | Decomposes, merges and can report complete, with a lobe lost and culled flags dropped | Refuses as `self_intersecting` where upstream finds its first crossing, stepped or not. A crossing at a contact, which upstream does not find, is DIFF-03's `ambivalent_winding_order` (SSC.D583, SSC.D586) | deviation | scope 8, 21 | none set |
| DIFF-03 | An outline with no visible area, with an inside pinch at exact contact or past it, or crossing at a contact | With no holes, solves it, sometimes as complete | Refuses as `outline_without_area`, `outline_touches_itself` or, where branches alternate at a contact, `ambivalent_winding_order`; an outline whose every contact separates the outside or stops short of the wall within the floor follows upstream ([self-contact check](./self-contact-check-decisions.md)), failures included; an input upstream already refuses keeps upstream's refusal | deviation | scope 21, SSC.D44, SSC.D576, SSC.D583, SSC.D586, SSC.D588 | none set; DIFF-73, if adopted, ends it for an inside pinch |
| DIFF-04 | Invalid options | An infinite floor gives a complete wrong answer, NaN fails a step, and 0 and −1 are refused as `weight-ratio` | Refuses them as invalid options | deviation | scope 21 | none set |
| DIFF-05 | Input too large to index | No check in the entry or boundary stage | Refuses | deviation | scope 21 | none set |
| DIFF-06 | An unsupported floating-point environment | No check; the language fixes the arithmetic | Refuses the solve, and refuses every entry of the geometry layer, whose own sources' fusion probes join the check; `compute_strip_area`, `compute_ring_area` and `compute_boundary_scale` check nothing, and their bits are guaranteed only in a supported environment (amended by SSC.D281, SSC.D345) | deviation | scope 21, 29, geometry 3, 10 | none set |
| DIFF-07 | The step loop's bound | `driveSteps` has none | Bounded, reporting `step_failure` on exhaustion; the bound cuts no solve of the oracle's that terminates | deviation | scope 21 | none set |
| DIFF-08 | Parcel area far from the origin | An absolute shoelace: relative error 1.6 at 1e9 and 1 at 1e11 on a rectangle | Computed relative to the parcel | deviation | scope 21 | none set |
| DIFF-09 | The arrival error model and per-pair window | Computes budgets that no solve decision reads; the comparison is marked not for porting | Not ported | deviation | scope 10 | none set |
| DIFF-10 | Legacy entries | Two deprecated entries and the refusal kind `holes-on-legacy-entry` | Not ported, the kind included | deviation | scope 10 | none set |
| DIFF-11 | Regions, trees and spines | Present, with `requireSingleLoopResult` serving the tree consumers | Out of the first release | deviation | scope 9 | the first release |
| DIFF-12 | Detail strings and the formatting of numbers in them | Upstream's wording | No part of the contract | deviation | scope 20 | none set |
| DIFF-13 | Logarithm, sine and cosine in Parcels | The JavaScript runtime's | The library's own, compared by report | deviation | scope 47, 51 | none set |
| DIFF-14 | Public area and scale helpers | None exported for a strip's area, a ring's area or the boundary's scale | Offered, as additions that change no result | deviation | scope 55 | none set |
| DIFF-66 | An outline of coincident points | Three or four coincident points return complete: the area rule, area < floor·perimeter/2, is false at zero perimeter, and the contact rule finds nothing | Refuses as `outline_without_area` | deviation | SSC.D74, read with scope 21 | none set |
| DIFF-67 | The permutation of a sort of 64 items or more whose comparator is inconsistent on them; shorter lists and consistent comparators are not this row's | The pinned runtime's permutation | That of a textbook stable merge sort, so an input whose solve makes such a sort may differ from upstream | deviation | SSC.D112 | none set |
| DIFF-68 | A square or other outline whose extent the normalisation cannot scale: a side not finite, subnormal or above the exponent ceiling of 1022, and not zero; and, amended by SSC.D613 and unbuilt, any longest side outside 2^-256 to 2^256 that is not zero, which upstream solves in unit space | Solves it in caller space with the normalisation as the identity (`degenerate_extent`), or fails a step, or refuses it under another kind | Refuses as `extent_out_of_range`, after the refusals upstream makes in the boundary stage and before the outline rules of DIFF-02, DIFF-03 and DIFF-66, so an input only those rules refuse takes this kind | deviation | SSC.D147, SSC.D613, read with scope 21 | none set |
| DIFF-69 | A hand-built result of the geometry layer with an id or count out of range, a non-finite position, basis component, exterior weight or present `max_offset`, or a loop table that does not tile the exterior ids | Reads past its arrays as `undefined`: each read skips or throws a `TypeError`, a table that does not tile drops strips silently, an empty one by a named throw, and a NaN or infinite value computes through | Refuses as `malformed_result` after the environment, `complete` and argument checks, before the layer reads the graph; the loop table alone is checked later, by `compute_strips` only, after its empty-graph return (geometry 9). No entry has undefined behaviour or computes on a non-finite value, and no solve produces such a result unless it keeps node 7's known NaN `max_offset` (events 14). Node 7 returns an unbounded `max_offset` absent (DIFF-70), so its results never carry an infinite one and pass; the layer reads no edge `max_offset` for any result, its largest offset being the largest node time (geometry 19), so a present non-finite one in a hand-built graph is still refused; and node 10's tests read node 7's recorded results through the same reading of a recorded `inf` as absent (amended by SSC.D290, SSC.D300) | deviation | geometry 14, SSC.D229, SSC.D281, SSC.D290, SSC.D300 | none set |
| DIFF-70 | A negative zero in a public double of the result or of a snapshot, or a `max_offset` of +infinity. The corpus shows negative zero only in an edge's basis. All 144 infinite bounds in 44 corpus cases occurred on rays that exited through a vertex and had a parallel non-parent wall (SSC.F116, SSC.F119) | Keeps the sign its arithmetic gives a zero, and a +infinity `max_offset`, in the result and in every snapshot | After denormalising and after the causality check reads the graph, the last pass sets every public `-0` to +0 and every `max_offset` of +infinity absent in the result and in every snapshot. The solve itself is unchanged. Comparing against +infinity leaves finite arrivals unchanged but can mark a non-finite arrival `out_of_bounds` (events 28). An absent bound skips that comparison (amended by SSC.D263, SSC.D300) | deviation | SSC.D258, SSC.D263, SSC.D300, read with scope 21, 47 | none set |
| DIFF-71 | The bound of the walk of cuts in a struck segment, on an input whose walk passes more than 64 cuts. One is the 202-vertex comb: (0,8), (670,8), (670,0), then (10i+2,0), (10i,1), (10i-2,0) for i = 66 down to 1, then (0,0), with the first five vertices moved to the end (SSC.F124) | Stops after 64 hops, so the comb ends incomplete, refused as `multi_ring_step_refused` with 4 unresolved edges | Takes at most as many hops as the layer records cuts. A sound walk passes each cut once, so it ends on every input upstream completes, with the same pieces, and a cycle of broken links still ends it | deviation | SSC.D330 | none set |
| DIFF-72 | `subdivide_recursively` on a root upstream's node would hold NaN or infinity for | A failed root with NaN drift on a non-finite vertex or an area of 0, and NaN drift at side 2^513 and above, drift being 0 to 2^511 | Refuses a non-finite root as `non_finite_vertex` and a bounding side above 2^500 as `extent_out_of_range` before any node exists, and sets the drift to +0 where the area is 0. Amended by SSC.D613: the limit is DIFF-68's, 2^-256 to 2^256, in place of 2^500, so recursion refuses no extent that the solve accepts | deviation | scope 47, SSC.D577, SSC.D613 | none set |

## Candidates

| Id | Difference | Upstream | This library | Ruling | Authority | Until |
|---|---|---|---|---|---|---|
| DIFF-74 | Where a crossing stops being `ambivalent_winding_order` and becomes `self_intersecting` | Finds a crossing away from both ends and decomposes it; does not recognise one at a contact | As DIFF-02 and DIFF-03 until parity: the two kinds part at about the floor off a vertex, and a vertex on two straight branches is `self_intersecting`, as canonicalisation removes it first. Held: whether one kind should take every crossing, since the three readings of SSC.D583 apply to both | candidate | SSC.D586 | parity (node 12) |
| DIFF-73 | An outline pinched on its inside at exact contact | Solves it whole, failing a step on more than half of a seeded family (SSC.F162) | Refused under DIFF-03 as the solve's contract. The change held here, splitting at the contact inside the solve, is rejected: [the cure](./inside-pinch-sanitiser-exhibits.md) is node 13's explicit sanitiser (SSC.D608) | candidate, rejected | SSC.D576, SSC.D608 | none set |
| DIFF-15 | Culling a shared-source pair | Not marked culled: edges 27 and 33 of `Offset Cross Junction` end unmarked at their source | As upstream until parity; held: marking both culled | candidate | scope 23 | parity (node 12) |
| DIFF-16 | The normalisation exponent | `round(log2(side))`, halves towards +infinity; it differs from exact rounding up to 251 ulps from a half step, in 341,982 doubles, both figures computed from the table | As upstream until parity, by table; held: exact rounding | candidate | scope 24 | parity (node 12) |
| DIFF-17 | The space of offsets, strips and slicing | The caller's, so the absolute bars are in caller units | As upstream until parity; held: computing in unit space, to be adopted at node 12 (SSC.D615) | candidate | scope 26, SSC.D615 | parity (node 12) |
| DIFF-18 | The loop on a `weight-ratio` refusal | None | As upstream until parity; held: naming the loop of the fastest edge | candidate | scope 19 | parity (node 12) |
| DIFF-19 | A check of a hand-built strip's weights | None; a missing weight reads as 1 | As upstream until parity; held: requiring each weight finite and at least 1 | candidate | scope 49 | parity (node 12) |
| DIFF-20 | `groupLoopsByNesting` | Exported, and never called by the solver | As upstream until parity; held: whether to keep it beside node 13's sanitiser, which returns regions | candidate | scope 7, 64 | parity (node 12) |
| DIFF-21 | Debug geometry helpers | Four exported functions | As upstream until parity; held: whether to keep them | candidate | scope 7 | parity (node 12) |
| DIFF-22 | Logging | Named loggers, with no result depending on them | No result depends on a log; held: a logging hook | candidate | scope 12 | parity (node 12) |
| DIFF-23 | An observer inside a solve | A process-wide installer, used by tests | Stepped output serves until parity; held: a public observer | candidate | scope 49, SSC.D75 | parity (node 12) |
