---
title: "Node 8 Seam with Node 7: Report"
type: commentary
area: core
status: active
date: 2026-12-19
---

# Node 8's seam with node 7: report

This report lists every place where node 7's approved specs, or the unit plan in
[node7-solver-units.md](./node7-solver-units.md), would have to change, or are ambiguous, for node 8 to "add paths and
rewrite none" ([single-loop](./single-loop-decisions.md) decision 2, line 207). Each item is a question
for the lead, with the node 7 decision or unit it touches and the units among 15 to 18 that it would force to change.
It amends no spec. Node 8's proposed specs are
[holed-solver-decisions.md](./holed-solver-decisions.md) ("node 8 n") and
[holed-solver-proof-decisions.md](./holed-solver-proof-decisions.md)
("node 8 proof n"), on `docs/holed-solver-spec`; their §1 cites these items as "seam Sn".

It was written read-only from `e3df45a`, against the TypeScript at `206b78d9`, the merged unit 1 headers in `solver/src`,
and the data branch `feature/single-loop-vectors` at `a25b787`. "Node 7 n", "events n" and "node 7 proof n" cite the
three approved node 7 specs.

Since the writing, node 8's specs were approved (SSC.D536), and the items that needed a ruling were ruled by SSC.D275,
SSC.D323, SSC.D328 and SSC.D534. What follows records what was asked.

## Summary

| Item | Subject | Touches | Forces among 15 to 18 |
|---|---|---|---|
| S1 | `whole_merge` has no placement across rings and no third front | events §1 `whole_events.h`; unit 15 | 15, 18 |
| S2 | No `bear_whole_merge`: unit 18 would call the ring bearing directly | events §1; units 15, 18 | 15, 18 |
| S3 | Runs, gaps and `bear_gaps` are undeclared, so file-local | events §1; unit 15 | 15 |
| S4 | Events 64 defines "whole" as every merge on one ring | events 64; unit 15 | 15 |
| S5 | Events 63's phase list has no third-front or refusal phase | events 63; unit 18 | 18 |
| S6 | The layer's ladder phase has no ring check | events 63, 77; unit 18 | 18 |
| S7 | `order_child_steps` types its groups as rings and reads `births.outgoing` | events §1, 71; unit 17 | 17 (and 18, its caller) |
| S8 | The children phase lacks the final event set and the step's members | events 63, 71; unit 18 | 18 |
| S9 | Where a refusal's diagnostic is pushed | node 7 4, 22, 24; units 1, 19 | none |
| S10 | Node 7 §4 says node 8 retires `several_rings`; upstream keeps it | node 7 4, §4; unit 19 | none |
| S11 | The driver's dispatch of several rings | node 7 27; unit 19 | none |
| S12 | `step_failure_kind` gains twenty-one enumerators | node 7 22 to 24; units 1, 19 | none |
| S13 | The pipeline must run the holed guard before denormalising | node 7 7, 40 to 42; unit 20 | none |
| S14 | Snapshots, trace, state and public result | node 7 43, §1; units 1, 19, 20 | none (no change found) |
| S15 | `find_unsoundness`'s tree rule fails every sound holed result | node 7 proof 9; unit 21 | none |
| S16 | The 21 `several_rings` rows and the `awaiting` count | node 7 proof 11, 24, 25; units 22, 23 | none |
| S17 | `vertexAtOffset` is planned as file-local | unit 6 | none |
| S18 | No bare find-or-add of a node is declared | node 7 16, §1 `graph_edits.h`; unit 1 | none |
| S19 | The struck piece's striker ring is the instigator's alone | events 60; unit 14 | none |
| S20 | Events 71's child rule speaks of rings only | events 71; unit 17 | 17 (wording) |
| S21 | Node 9's frame check expects holed stubs until node 8 | interactive-demo-exit 6 | none |
| S22 | The unit plan's list of unported sites mixes node 8's with nobody's | units file, "Rules for every unit" | none |
| S23 | Two consolidation traps a unit brief should name | node 6's `is_degenerate_ring`; node 7 38; units 2, 21 | none |

## Items

**S1. Should unit 15 declare `whole_merge` with upstream's full shape now?** Events §1 declares
`struct whole_merge { coincident_merge merge; wavefront_ring ring; }` with the comment "node 8 adds the placement across
rings". Upstream's `WholeMerge` is `{merge, placement: {ring} | {cross runs}, thirdFront?}` (`whole-events.ts`). Adding
the two fields later rewrites unit 15's construction in `find_whole_events` and every reader of `.ring` in unit 18's
whole resolution. Recommendation: unit 15 declares `merge_placement placement` as a variant whose second alternative,
`cross_ring_runs`, is declared as a type only, and `std::optional<third_front> meeting`, always empty on node 7. That
needs the two type headers (node 8 §1's `cross_ring_runs.h` types and `third_fronts.h`'s two structs) to exist with
unit 15. Forces 15, 18.

**S2. Who dispatches a whole merge's bearing?** Upstream's `resolveWholeMerge` calls `bisectionsOfWholeMerge`, which
chooses the on-wall cut, the cross-ring gaps or the ring bearing. Events §1 has only `bear_merge(state, layer,
ring_arrivals, source)`, and the plan has unit 18 resolve whole merges, so unit 18 would call `bear_merge` with the ring
and node 8 would rewrite that call. The two inputs also differ: the ring bearing reads the unaccepted arrivals, while
the cross and on-wall bearings read runs over every member, taken at the layer's start (node 8 14, 21). Recommendation:
unit 15 declares `bear_whole_merge(state, layer, whole_merge const&, merge_termination const&)`, with
`merge_termination { merge_arrivals arrivals; node_id node; }`, implementing the ring alternative only, and unit 18
calls it. Forces 15, 18.

**S3. Should unit 15 declare the runs, the gaps and `bear_gaps`?** Unit 15 ports `contiguousRuns`, `mergeGaps` and
`bearGap(s)`, but events §1 declares none, so CPS.R72 makes them file-local in `vertex_event.cpp`. Node 8 calls all
three from other files: the cross-ring bearing, the third front's runs and gaps, the on-wall bearing of clear gaps, and
`crossRingRuns`. Recommendation: unit 15 declares `merge_run`, `find_contiguous_runs`, `make_merge_gaps` and
`bear_gaps` in `vertex_event.h`, as node 8 §1 assumes. Forces 15.

**S4. Does events 64 bind node 8?** It reads "Whole means every merge on one ring and no edge in two merges". On a step
of several rings upstream also counts a merge of one run on each of two rings as whole (`asWholeEvents`). Unit 15 can
write `find_whole_events` with the cross path absent, and node 8 adds it inside the same function, so the code is an
added path; the decision's text is what would then be wrong. Recommendation: amend events 64 to "on a step of one ring"
when node 8 is approved. Forces 15 (wording only).

**S5. Should events 63 and unit 18 name node 8's two phases?** Upstream's `handleInteriorNGon` runs, between the
resolution and the first event resolved, `withThirdFronts` (several rings and a whole resolution only) and
`refuseUnsettledLayer` (several rings only). Events 63 lists "events, window, ladder if there is none, whole or narrowed
resolution, every event resolved, births, children". If unit 18 writes the phases inline in `handle_layer`, node 8 edits
its body in two places. Recommendation: unit 18 writes each of upstream's eight phases as a named call, with the
resolution phase returning the final event set and resolution together, so node 8 adds two calls between named phases.
Forces 18.

**S6. Where does the ladder's ring check go?** Upstream's `terminalLadderLayer` refuses a step of several rings with no
event before the first rung (node 8 10). Unit 18 calls unit 10's ladder from the layer. The check belongs before that
call, inside the layer's ladder phase, and leaves the ladder itself unchanged. Recommendation: unit 18 keeps the layer's
ladder phase as its own function (upstream's `terminalLadderLayer`), so node 8 adds one guard there. Forces 18.

**S7. Can `order_child_steps` take components?** Events §1 declares `order_child_steps(std::span<wavefront_ring const>
groups, layer_births const& births)`. On several rings a group is a component, its outer ring's members followed by its
inner rings' (upstream's `componentsAsChildren`), which is not one clockwise ring, and the outgoing list must leave out
the ids of closed flat rings. Wrapping a component as a `wavefront_ring` misnames it (CPS.R70's purpose), and a modified
copy of `layer_births` is the only way to pass the shortened outgoing list. Recommendation: unit 17 types the groups as
`std::span<std::vector<edge_id> const>` (or a neutral `child_group`), and takes `outgoing` and the partition births as
separate spans. Forces 17, and 18 as its caller.

**S8. Does the children phase see what node 8 needs?** Upstream's `childrenOfSeveralRings` reads the step's members,
the final event set (for the layer's time), the outgoing list and the partition births. If unit 18's children phase
receives only `layer_births`, node 8 widens it. Recommendation: unit 18's children phase keeps the final event set and
the step input in scope, which S5's structure gives. Forces 18.

**S9. Where is a refusal's diagnostic pushed?** Node 7 4 says "the kind is pushed, the step fails as `several_rings`";
node 7 22's table has the refusal's diagnostic changed before it; node 7 24 shares the detail. Node 7 has one refusal
site, the driver. Node 8 has refusals at the driver, the layer's ladder phase, the unsettled-layer phase, the flat rings
and the components, with two diagnostic kinds. Upstream pushes the diagnostic and throws at once, and nothing runs
between the throw and `stepAlgorithm`'s catch. Question: does unit 19 push a refusal's diagnostic centrally, from a
mapping `find_refusal_diagnostic(step_failure_kind) -> std::optional<diagnostic_kind>` in `step_failure.h`, when a
failure reaches `advance_steps`, or does each site call a `refuse_step` helper? Recommendation: the mapping, declared by
unit 1's follow-up or unit 19, so node 8 adds enumerators and cases and touches no call site (node 8 6). Forces none of
15 to 18.

**S10. Is node 7 §4's retirement right?** It says "`several_rings` and its one refusal, by node 8". Upstream's
`handleAlgorithmStepInput` keeps a refusal of a step of several rings that holds a ring of fewer than three bisectors,
under `multi-ring-step-refused`. Node 8 narrows the refusal and keeps the kind (node 8 4). Recommendation: amend node 7
§4 to "narrowed by node 8 to a ring under three", and node 7 4's "until node 8 replaces that one refusal" likewise.
Forces none.

**S11. Is the dispatch branch node 8's to rewrite?** Node 7 27 sends several rings "to the refusal". Node 8 replaces
that branch: a ring under three is refused, any other step of several rings goes to the layer. This is the one rewrite
node 7 4 anticipates. Recommendation: unit 19 writes the several-ring branch as one statement that node 8 replaces, and
its stage row `driver.several_rings` names the ring count only, so it survives with its expectation changed to a ring
under three. Forces none.

**S12. Does appending enumerators rewrite anything?** Node 8 appends twenty-one kinds to the merged `step_failure_kind`
and their sentences to `describe_step_failure` (node 8 §1). Any node 7 `switch` over the kind without a `default`
(the form node 6's `is_blocking` uses) then fails to compile until cased, which is intended. Question: is that switch
form the house form for `describe_step_failure` and the mapping of S9, so the compiler finds every site? Forces none.

**S13. Can unit 20's pipeline place the holed guard?** Upstream's `verifySolvedGraph` runs the guard on the unit-space
graph before `denormaliseContext`, because the caller's rounding far from the origin exceeds the floor
(`holed-guard.ts`); `summarise` pushes its findings after `unresolved-edges`, only when nothing blocks and an interior
edge exists, and reads `complete` after them. Node 7 7 lists "the solve in unit space, the one crossing back to caller
space, the causality check and the summary", node 7 41 ends the diagnostics with `unresolved_edges`, and node 7 42 reads
`complete`. Recommendation: unit 20 writes `solve_observed` as upstream's three named stages (solve in unit space;
verify, with the crossing back inside; summarise), so node 8 adds the guard's call before the crossing and its push
after `unresolved_edges`, and node 7 41 is read as "then the holed guard's findings" once node 8 is approved. Forces
none of 15 to 18.

**S14. Do the snapshots, the trace, `solver_state`, `step_input` or the public result need a field?** No. A holed step
is observed like any other, the trace grammar already lists inputs of any ids, `solver_state` holds everything node 8
reads, and the public result already carries holes, loop maps and the five holed diagnostic kinds. No holed case records
more than 12 snapshots, so DIFF-07's limit cuts none *(measured)*. Forces none.

**S15. Does unit 21's soundness check hold for a sound holed result?** Node 7 proof 9's rule "the arcs, one per node
pair, culled edges left out, form one tree that reaches every exterior node" is false for every sound holed result,
whose arcs have one cycle round each hole. Recommendation: unit 21 writes the rule as "one connected graph whose cycle
rank is the hole count", which on one loop is the same tree, so node 8 adds rows and rewrites no rule (node 8 proof 9).
Forces none of 15 to 18.

**S16. Who retires node 7's holed rows?** Node 7 proof 11's 21 rows of `skeleton.single_loop.several_rings` assert node
7's refusal and turn red the moment node 8's driver branch lands, and node 7 proof 24, 25's `awaiting` count ends then.
Recommendation: node 8's driver change removes those 21 manifest lines and the `awaiting` field in the same commit (node
8 proof 15, 20). Unit 22 and 23 should register those rows from one list, so the removal is one edit. Forces none.

**S17. Is `vertexAtOffset` shared?** Unit 6 ports `vertexAtOffset` inside split validation. Node 8's
`wavefrontVertexAt` reads a ring's polygon by the same construction against the bisector's clockwise parent.
Recommendation: unit 6 declares it in `split_validation.h`, for example
`vector2 find_vertex_at_offset(graph const&, edge_id bisector, wall_basis wall, perpendicular_distance distance)`.
Forces none.

**S18. Is a bare find-or-add of a node declared?** Node 7 16 states the rule, and merged `graph_edits.h` declares only
`terminate_edges_at_point`. Closing a flat ring finds or adds a node at a seed with no edge to terminate there.
Calling `terminate_edges_at_point` with no ids is equivalent bit for bit (an empty addition leaves `in_edges` as sorted)
but reads as a mistake (LE.R10). Recommendation: node 8 hoists unit 1's helper as `find_or_add_node` in `graph_edits.h`;
or unit 1's follow-up does so now. Forces none.

**S19. Can unit 14's struck piece take another striker?** Events 60 chooses a cut segment's piece "by the instigator's
ring first". Upstream's `struckPiece` takes the striker's ring as an argument: `linkSplit` passes the ring through the
instigator, and `linkMergeGapOnWall` the union of the rings through the last arrival and the first departure. If unit 14
computes the instigator's ring inside the helper, node 8 rewrites it. Recommendation: unit 14's helper takes the striker
set from its caller, as upstream's does, and keeps `cutSegment` a helper of `layer_links.cpp` that node 8's
`link_merge_gap_on_wall` calls. Forces none of 15 to 18 (unit 14).

**S20. Does events 71 need a clause for several rings?** It states the child rule over "each ring among them". On
several rings the child is a component (upstream's `orderChildren` comment: "A group is a ring on a step of one ring and
a component on a step of several"). Recommendation: amend events 71 to "on a step of one ring" with node 8's approval;
the code change is S7's. Forces 17 (wording only).

**S21. Who changes node 9's frame check?** `interactive-demo-exit-decisions.md` 6 asserts that "a holed solve draws
`unresolved` stubs and no `skeleton` until node 8", and `interactive-demo-decisions.md` 14 says node 8 then changes no
file of node 9. Node 8's landing turns the frame check's holed roster case into a solved one, so that assertion's colour
class changes. Question: is that row's expectation written as "until node 8" with both branches, or amended by node 8's
implementing change (node 8 proof 25)? Forces none.

**S22. Is the plan's list of unported sites node 8's scope?** The plan's "Upstream sites that no unit ports" lists
`checkSharedParents`, `linkInitialRing`, the two primary-bisector lookups, `loopNeighbours` and `chargeSitingResidual`
beside node 8's sites. A search of every caller finds none of the first four in any solve, holed or not, and
`chargeSitingResidual` writes only DIFF-09's budgets, so node 8 ports none of them (node 8 2). Recommendation: split the
list into node 8's sites and the sites node 7 3 retires. Forces none.

**S23. Should the unit briefs name two consolidation traps?** (a) Node 6's `is_degenerate_ring` tests
`abs(area) < bar`; upstream's ring components test `!(abs(area) > bar)`, which differs at the bar and on NaN (node 8
25), so a reviewer's LE.R8 finding that merges them changes bits. (b) Node 7 38's antiparallel test for the causality
rate uses `compute_hypotenuse_slow`; `wallsAreAntiparallel` uses `are_directions_same` (node 8 43). Recommendation: unit
2's
brief and node 8's units' briefs cite these two as deliberate pairs (LE.R6). Forces none.
