---
title: "Reference Retirement: Fixed Design Decisions"
type: decision-spec
area: core
status: completed
date: 2026-12-17
part_of: [standalone-solver-roadmap.md]
verified_by: []
---

# Reference Retirement

This spec traverses node 2, Retire the C++ reference, of the [roadmap](./standalone-solver-roadmap.md) under the
[scope spec](./standalone-solver-scope-decisions.md), cited as "scope n". It fixes the documents the node leaves (§1)
and, in §2, the rules for them, a proposed ruling on each difference between the reference C++ and upstream, the
capabilities a replacement must cover, the defects that get issue notes, and what holds before the user moves
`ue-src` out.

**Evidence.**

- **Every statement about the reference C++ is the bootstrap audits' claim.** None was re-checked, and none can be:
  `ue-src` is closed (SSC.D51). `P:` cites an item of the parity audit and `C:` one of the coupling audit, §2.
- **Every statement about upstream was read at the pin**, `206b78d9c5604c3f42eea67ad9ea30da7d26be00`, unless it is
  marked otherwise.
- **A claim that upstream lacks something rests on a search.** Exports: `index.ts`, read whole. The culled flag's
  writers and the error budgets' readers: a search of core's `src` for their names. A missing check: the files named
  in the row, read whole. An absence in the reference C++ rests on the audits' searches.
- *[M]* was also run, on 2026-12-17, on a scratch copy of the pin under this machine's Node.
- *[N]* is stated by an upstream note and was not re-run. *[I]* is inferred.
- Upstream file names are relative to `packages/core/src/straight-skeleton`, and test names to
  `packages/core/tests/straight-skeleton`.

Upstream's 78 skeleton test files ran 5,923 tests on that copy, transpiled without type checking: 5,915 passed and
8 failed, which are the five cases of `weighted-time-order` and three of `straight-bisector` *[M]*.

**The self-contact check that this completed spec describes is not built** (SSC.D629): where it states that check's rule
or the refusals it narrows, it states the approved rule and not the code, which refuses any contact as
`outline_touches_itself`.

## 1. Type Roster

**Documents**

- `Notes/core/difference-register.md` — the living register: `technical-reference`, `active`, holding only deliberate
  deviations and candidate changes.
- `Notes/core/ISSUE-<slug>.md` — one note for each row of §2.5, by the slug given there: `issue`, `open`, area `core`.
- `Notes/core/reference-retirement-decisions.md` — this spec, and the only record of the differences ruled follow
  upstream.

**The register's row**

```text
| Id      | Difference | Upstream | This library | Ruling                 | Authority                   | Until |
| DIFF-nn | one line   | one line | one line     | deviation or candidate | scope n, or a journal entry | event |
```

## 2. Decisions / Specification

### 2.1 The register

1. **A difference has one row and one id, `DIFF-nn`**, and an id is never renumbered or reused, so a citation keeps its
   meaning after the row leaves the register.
2. **A ruling is one of three.** **Follow** means the library does what upstream does and drops the reference's
   difference. **Deviation** means the library differs deliberately, on the authority named. **Candidate** means nothing
   changes before parity and the change is held for a decision after it.
3. **Every row of §2.2 carries one of those three rulings**, and none is left open.
4. **A deviation that changes a compared outcome before parity is one of scope 21's eight**, and any other needs the
   user's decision and a new row. What another scope decision leaves out of the surface or out of the comparison cites
   that decision instead.
5. **The register is created holding the rows ruled deviation or candidate**, with the same ids, and is from then on
   the authority for them. A follow row stays here alone, because a completed spec is kept.
6. **A new row takes the next free id**, which is above every id in this spec and in the register.
7. **A candidate that is adopted becomes a deviation under its id and cites the decision that adopted it**, and one that
   is rejected keeps its row with that ruling, so that it is not proposed again.
8. **A later spec cites a row as `DIFF-nn`**, linked to the register for a deviation or candidate and to this spec for a
   follow row.
9. **A test of a deviation carries the id in its name**, as `diff_nn` inside the feature part of
   `skeleton.<suite>.<feature>`. A differential test excuses a mismatch only by naming a deviation's id, and only for
   the inputs that row describes.
10. **The register carries no reference identifier, no reference file or line and no audit text**: each row is worded in
    upstream's or the standard library's terms.

### 2.2 The rulings

11. **The proposed rulings are the four tables that follow**: 15 deviations, 9 candidates and 42 follow.

**Deviations: scope 21's eight.**

| Id | Difference | Upstream | This library | Reference C++ (audit's claim) | Authority |
|---|---|---|---|---|---|
| DIFF-01 | Refusal transport | Throws, from the stepped entry too | Returns the refusal with upstream's kind and fields, and no snapshot when stepped | Returns an empty result with a blocking diagnostic (P:D11, A5; C:D10, D19) | scope 21 |
| DIFF-02 | A single loop that crosses itself | Decomposes, merges and can report complete, with a lobe lost and culled flags dropped *[M]* | Refuses as `self_intersecting` where upstream finds its first crossing, stepped or not; a crossing at a contact is DIFF-03's (SSC.D583, SSC.D586) | Refuses with an empty graph (P:G1, A6; C:D9) | scope 8, 21 |
| DIFF-03 | An outline with no visible area, with an inside pinch at exact contact or past it, or crossing at a contact | With no holes, solves it, sometimes as complete *[M]* | Refuses by scope 21's three names, and follows upstream on an outline whose every contact separates the outside or stops short of the wall within the floor (SSC.D576, SSC.D583, SSC.D586, SSC.D588). An input upstream already refuses keeps upstream's refusal | None stated; degenerate triangles read as upstream's (P:U8) | scope 21, SSC.D44, SSC.D576, SSC.D583, SSC.D586, SSC.D588 |
| DIFF-04 | Invalid options | An infinite floor gives a complete wrong answer, NaN fails a step, 0 and −1 are refused as `weight-ratio` *[M]* | Refuses them as invalid options | As upstream (P:U9) | scope 21 |
| DIFF-05 | Input too large to index | No check found in the entry or boundary stage, both read whole | Refuses | Not stated | scope 21 |
| DIFF-06 | An unsupported floating-point environment | No check; the language fixes the arithmetic | Refuses the solve | None: a compile-time pin only (P:H1, A9) | scope 21, 29 |
| DIFF-07 | The step loop's bound | `driveSteps` has none | Bounded, reporting `step_failure` on exhaustion. The bound cuts no solve of the oracle's that terminates | A cap of 8n + 64 steps (P:A1, U14; C:D11) | scope 21 |
| DIFF-08 | Parcel area far from the origin | An absolute shoelace: relative error 1.6 at 1e9 and 1 at 1e11 on a rectangle *[M]* | Computed relative to the parcel | Translation-invariant (P:A3, U12; C:D16) | scope 21 |

**Deviations: ruled by other scope decisions, or by the user.**

| Id | Difference | Upstream | This library | Reference C++ (audit's claim) | Authority |
|---|---|---|---|---|---|
| DIFF-09 | The arrival error model and per-pair window | Computes budgets that no solve decision reads; the comparison is marked not for porting | Not ported | Absent (P:G2, A8; C:D13) | scope 10 |
| DIFF-10 | Legacy entries | Two deprecated entries and the refusal kind `holes-on-legacy-entry` | Not ported, the kind included | Absent (P:G5) | scope 10 |
| DIFF-11 | Regions, trees and spines | Present, with `requireSingleLoopResult` serving the tree consumers | Out of the first release | Absent (P:G3, G8) | scope 9 |
| DIFF-12 | Detail strings and the formatting of numbers in them | Upstream's wording | No part of the contract | Reworded in places (P:D11; C:D18) | scope 20 |
| DIFF-13 | Logarithm, sine and cosine in Parcels | The JavaScript runtime's | The library's own, compared by report | The platform's (P:D10, H2) | scope 47, 51 |
| DIFF-14 | Public area and scale helpers | None exported for a strip's area, a ring's area or the boundary's scale | Offered, as additions that change no result | Exports all three (P:1.2) | scope 55 |
| DIFF-66 | An outline of coincident points | Three or four coincident points return complete *[M]*: the area rule, area < floor·perimeter/2, is false at zero perimeter, and the contact rule finds nothing *[M]* | Refuses as `outline_without_area` | Reads as upstream's (P:U8) | SSC.D74, read with scope 21 |

**Candidates for after parity.**

| Id | Difference | Until parity, as upstream | Reference C++ (audit's claim), or the change held | Authority |
|---|---|---|---|---|
| DIFF-15 | Culling a shared-source pair | Not marked culled: edges 27 and 33 of `Offset Cross Junction` end unmarked at their source *[M]* | Marks both (P:D2, A10; C:D4) | scope 23 |
| DIFF-16 | The normalisation exponent | `round(log2(side))`, halves towards +infinity, by table. It differs from exact rounding up to 16 ulps from a half step, in 468 doubles of the sweep *[M]* | Exact rounding (P:D4, A2, H6; C:D5) | scope 24 |
| DIFF-17 | The space of offsets, strips and slicing | The caller's, so the absolute bars are in caller units | Computes in unit space (P:D7, A4, U13; C:D8) | scope 26 |
| DIFF-18 | The loop on a `weight-ratio` refusal | None | Names the loop of the fastest edge (P:D11) | scope 19 |
| DIFF-19 | A check of a hand-built strip's weights | None; a missing weight reads as 1 | Requires finite and at least 1 (P:D10, A14) | scope 49 |
| DIFF-20 | `groupLoopsByNesting` | Exported, and never called by the solver | Absent (P:G4). Held beside node 13's sanitiser, which returns regions | scope 7, 64 |
| DIFF-21 | Debug geometry helpers | Four exported functions | Absent (P:G7) | scope 7 |
| DIFF-22 | Logging | Named loggers, with no result depending on them | Logs by means outside the audited code (P:1.1). A logging hook is held | scope 12 |
| DIFF-23 | An observer inside a solve | A process-wide installer, used by tests | One per solve, passed as an option (P:A13, G6). A public observer is held; stepped output serves until then | scope 49 |

**Follow upstream.** The middle column is what the library does.

| Id | Difference | Upstream, which the library follows | Reference C++ (audit's claim) |
|---|---|---|---|
| DIFF-24 | The permutation of a sort whose comparator is inconsistent | The pinned runtime's permutation, as scope 19 requires (SSC.D69). `compareArrivals` at window 0 is intransitive on 1,288 of 100,000 constructed near-tied weighted triples and answers 1 both ways on NaN *[M]*, and scope 31's stable sort does not say which permutation it gives. Node 5's sort gives the pinned runtime's below 64 items; from 64 the register's DIFF-67 rules (SSC.D112) | (P:H3; C:2.4) |
| DIFF-25 | Segment intersection | Parallel at `abs(cross) <= k·u·abs(a)·abs(b)`, containment exactly [0, 1]. A 0.002 to 0.006 curl on a 1,000 square is found crossing *[M]* | An absolute 1e-10 bar and 1e-10 slack, so such a crossing can pass (P:D1; C:D1) |
| DIFF-26 | A failed step | Stops at the first failure: one error for that input, the mutations made so far and nothing after, no retry and no substitute value | Records and continues with substitutes, mutating and sometimes retrying (P:D3, A7, D13; C:2.8) |
| DIFF-27 | NaN in the first life-bound scan | `a > 0 && b > 0` enters, so NaN skips | Skips on `a <= 0` or `b <= 0`, so NaN enters (P:D5; C:D2) |
| DIFF-28 | NaN as a life bound | Clamps only for a bound that is neither zero nor NaN: with a NaN bound an event keeps its type | Clamps every event on NaN (P:D5; C:D3) |
| DIFF-29 | Minimum and maximum | `Math.min` and `Math.max` propagate NaN and order −0 below +0. A site written as a comparison is not converted to the helper, nor the reverse | Semantics not shown to match (P:D5, H5; C:2.5) |
| DIFF-30 | Signed zero in the normalisation centre | The bounds keep the first of ±0, by strict comparison | The tie is not shown to match (P:H5) |
| DIFF-31 | The clearance oracle | Violates on `reached > standing + tolerance·faster`, in that arrangement | `standing < reached − tolerance·faster`, which rounds differently at the bar (P:D6; C:D6) |
| DIFF-32 | The holed guard on an edge with no target | Credits the source node's walls | Skips the edge (P:D12; C:D14) |
| DIFF-33 | The wavefront invariants W1 to W4 | Checked at every step boundary by test support; here a test-side check with no seam in production | No checker (P:G6) |
| DIFF-34 | Recursive subdivision | Present, single loops, at most three levels | Absent (P:G3) |
| DIFF-35 | Canonicalisation asked alone | `canonicaliseForSolve` is public | Absent (P:G8) |
| DIFF-36 | Hole count and loop neighbours | `skeletonHoleCount` and `loopNeighbours` | Absent (P:G8) |
| DIFF-37 | The diagnostic and refusal vocabulary | 14 diagnostic kinds; a refusal is no diagnostic, and there is no "none" refusal kind | Adds an input-refused diagnostic and a none kind (P:D11) |
| DIFF-38 | A refusal's loop where none applies | Absent | 0, which names the outline (P:D11) |
| DIFF-39 | A bad loop table or weight count at graph construction | A refusal by kind | Aborts (P:D11) |
| DIFF-40 | A pin outside the ring | An error | Aborts (P:D11) |
| DIFF-41 | Graph construction from no nodes | One loop of count 0 | No loop (P:D11) |
| DIFF-42 | The survivor map | `loopMaps`, caller to solved, which can be inverted | Also a solved-to-caller map on the result (P:A12; C:D18) |
| DIFF-43 | Absent loop maps | Distinguishable from an empty list | An empty list (P:D11) |
| DIFF-44 | The order of diagnostic kinds | Upstream's declaration order | One kind moved (P:2.3) |
| DIFF-45 | Contraction and evaluation | No fusing, precise semantics and upstream's product order, with componentwise division (scope 28) | A per-file pin that is empty on two of three compilers and leaves header arithmetic uncovered (P:H1, A9) |
| DIFF-46 | `hypot` | The pinned runtime's at every `Math.hypot` site, parcels' run length included, and the root of squares only where upstream writes it. The two differ on 379,539 of 1,000,000 pairs *[M]*. Here `compute_hypotenuse_slow` is that runtime's; a site takes the plain `compute_hypotenuse` only when its operand bounds are proven and the differential shows no bit change (SSC.D292, SSC.D293) (amended by SSC.D297, SSC.D314) | The root of squares, at least in part *[I]* (P:H2, D10; C:2.2) |
| DIFF-47 | Angles that decide | `atan2` as upstream's, identical on every platform (scope 26) | The platform's (P:H2) |
| DIFF-48 | Vector, distance and ring primitives | Upstream's bodies: exact-zero normalisation, exact equality or the named box, and no default tolerance; the distance primitive calls `compute_hypotenuse_slow` (amended by SSC.D297) | Several are external to the audited code and unknown (P:1.1; C:2.2) |
| DIFF-49 | Infinity as an initial bound | Infinity | The largest finite double (P:H5) |
| DIFF-50 | The constant √2 | The nearest double | Assumed equal *[I]* (P:H6) |
| DIFF-51 | Stable sorts | Ties keep the given order, and a subtraction comparator's NaN reads as equal | Stability and NaN handling vary by site (P:H3; C:2.4) |
| DIFF-52 | The sort of offset values | A stable sort by value alone | An unstable sort made total by node id (P:H3) |
| DIFF-53 | Container order | Insertion order, including a strip segment's key counted down to zero and back | Not shown to match (P:H4; C:2.3) |
| DIFF-54 | Selection among equals | First of equal minima, lowest-id node in the box, lowest-index unblocked event, first unplaced on a cycle | Partly external and unknown (P:H4) |
| DIFF-55 | Position keys | −0 and +0 are one key, and NaN equals itself | A NaN key does not equal itself (P:H5) |
| DIFF-56 | The order of the node-offset table | Exterior ids, then the canonical sets in ascending order | Not shown to match (C:2.3) |
| DIFF-57 | Preconditions of offsets and strips | An error, returned here | Aborts (P:D11) |
| DIFF-58 | A face that cannot be traced | The geometric fallback walk, then an error | A logged empty face, losing area (P:D11; C:D12) |
| DIFF-59 | A loop of fewer than three in strip grouping | Handled | Asserts (P:D11) |
| DIFF-60 | The corner cut's crossing test | Four orientations against a relative sine bar of 1e-9 | Segment parameters inside (1e-9, 1 − 1e-9) (P:D8; C:D7) |
| DIFF-61 | A NaN crossing fraction in strips | Interpolates, giving NaN | Gives the low point (C:D17) |
| DIFF-62 | The slicer's retry key | Midpoints equal to 13 significant digits count as tried | Exact equality (P:D9; C:D15) |
| DIFF-63 | The slicer's seed | Any finite number, truncated and wrapped modulo 2^32 | A signed 32-bit integer (P:D10) |
| DIFF-64 | The seeded generator | mulberry32 as written in `parcel-slicing.ts` | External and assumed equal *[I]* (P:D10) |
| DIFF-65 | Representation that changes no output | Upstream's meaning, in any representation the node's spec chooses | An identity token, shared constants, a copied result graph, an explicit NaN skip, an eager walk and unused helpers (P:D13, A11, 1.2; C:2.7) |

12. **DIFF-27 and DIFF-28 stand although DIFF-03 removes their commonest trigger**: each of the ten repeated-vertex
    inputs run with a zero noise floor is refused by the contact rule *[M]*, and NaN from other sources is not excluded.
    SSC.D576's narrowing keeps that refusal: a repeated vertex's sub-ring has no area, as on 54 of 54 other such inputs.
13. **A hazard on which the audits found both sides equal gets no row**, and the node that ports the site takes it from
    the TypeScript: product order, signed-zero tests, the observable collision cache, birth numbering and the priority
    order of event types.

### 2.3 Capabilities a replacement covers

14. **The library can replace the port when it covers every row of this table that is given a node** (scope 55), which
    is node 17's exit. The list is the audit's account of the port, named in upstream's terms, and a node's number
    assigns the capability without designing it.

| Id | Capability | Node |
|---|---|---|
| CAP-01 | A single-loop solve, unweighted and with positive per-edge weights, with completeness and structured diagnostics | 7 |
| CAP-02 | A solve with holes and their weights: join and divide, simultaneous rings, flat rings, third front | 8 |
| CAP-03 | The six solve options: weights, holes, per-hole weights, perceptual floor, noise floor, winding normalisation | 6 |
| CAP-04 | Named input refusals with loop and index, the six loop conflicts and first-crossing detection | 5, 6 |
| CAP-05 | Canonicalisation with pins, winding and the weight door | 6 |
| CAP-06 | The loop table and the maps between caller and solved vertices and edges, in both directions | 6 |
| CAP-07 | The normalisation on the result, carrying positions, lengths and areas across it | 6 |
| CAP-08 | The classification of every diagnostic kind as blocking or informational | 6 |
| CAP-09 | Stepped output, with the first failed snapshot | 7 |
| CAP-10 | The causality oracles and the holed guard, with their findings | 7, 8 |
| CAP-11 | The two named step refusals and the twelve flat-ring clauses | 8 |
| CAP-12 | Node offsets, maximum offset, rings with provenance, unclosed chains and degenerate cycles | 10 |
| CAP-13 | Strips with grouping, minimum edge length, mitre tolerance and the caller's corner policy, holes included | 10 |
| CAP-14 | Seeded parcel slicing with every option, for one strip or many | 15 |
| CAP-15 | A bounded solve that reports failure and refusal as values, with no exceptions required | 1, 6, 7 |
| CAP-16 | Identical bits under a guarded floating-point environment | 1, 5, 14 |
| CAP-17 | Building from a copy of `solver/` alone | 1, 17 |
| CAP-18 | Public strip area, ring area and boundary scale (DIFF-14) | 10 |
| CAP-19 | Observation from inside a solve: step boundaries and rule firings (DIFF-23) | **left out until parity**: stepped output serves |

15. **CAP-18 is node 10's, and CAP-19 is left out until parity.** No node's text names either. Node 10's spec declares
    CAP-18's three helpers, which are additions that change no result (SSC.D69). The user agreed, as scope 55 requires,
    that stepped output serves in CAP-19's place until parity, a public observer staying candidate DIFF-23 (SSC.D75).

### 2.4 Issue notes

16. **Each row of §2.5 becomes one issue note** that carries the exhibit's full input and options, what the pin returns,
    the correct result, upstream's note or test where one exists, and the node that ports the defect.
17. **An issue note has no `part_of` and no `depends_on` edge to the roadmap or to a spec**, because a known red holds up
    no node or release (scope 25). It is listed in the core index.
18. **A defect's test asserts the correct result and stays red, and the known-red list names the test with the note's
    slug.** Where upstream refuses the input by name, the test is green on that refusal and the note stays open
    (CT.R11, SSC.D10, scope 34).
19. **An upstream test that pins a defect's signature is not ported as an expectation**: the signature is evidence for
    the note, and the test here asserts the correct result.
20. **A defect that a deviation removes gets no note**, because no test of it can be red here.

### 2.5 The defects that get notes

21. **These eleven defects get notes.** "New" means that no audit section given to this spec records it as a defect.

| Slug after `ISSUE-` | Defect, and the correct result | Exhibit at the pin | Node |
|---|---|---|---|
| `weighted-split-missed` | Weighted splits are missed: secondary reflex bisectors are never asked, and reflexness is read from the weighted bisector. No edge may run backwards in time (P:U1) | The five cases of `weighted-time-order.test.ts`, all red *[M]*: 147 is complete and backwards, 138 and 800 fail a step, 139 is refused, and 199 is now stopped by the guard | 7, 8 |
| `straight-bisector-collinear-walls` | A straight bisector between collinear walls leaves an unculled self-loop, an unclosable ring or a misplaced node. The skeleton must complete and be sound (P:U2, U3) | The three reds of `straight-bisector.test.ts` (seed 795, seed 10, three holes in a row) and upstream's grid draw 129, which fails a step *[M]*. K2 and its rotated sibling are green on the guard in `holed-guard.test.ts` *[M]* | 7, 8 |
| `three-run-vertex-event-refused` | A valid vertex event of three runs across two rings is declined (P:U4) | Grid draws 523 and 1977 of upstream's note: `simultaneous-across-rings`, incomplete *[M]* | 8 |
| `coaxial-completion-dead-end` | A coaxial completion leaves a pair that cannot close. The solve must complete (upstream's known-defect roster; new) | `Offset Cross Junction` at default options: step failure and edges 26 and 32 unresolved *[M]*. Upstream pins it completing from a floor of 1e-5 | 7 |
| `near-floor-jitter-backwards` | Samples just off an edge, above the floor, give a complete solve that runs backwards. No causality violation is correct (P:U5c) | `jitteredSamples` of the plus, k 10, seed 23757, magnitude 1e-3, off edge: complete with two violations *[M]* | 7 |
| `collinear-samples-backwards` | With canonicalisation off, samples along an edge give a complete solve that runs backwards. The bare shape's skeleton is correct (P:U5c) | `jitteredSamples` of the L, k 6, seed 23757, magnitude 1e-3, along the edge, `noiseFloor: 0`: complete with a direction violation, and not refused by DIFF-03's rule *[M]* | 7 |
| `far-translation-causality` | A near-regular shape far from the origin completes with causality violations. It must have none (what remains of P:U5d) | `NEAR_REGULAR_CIRCLE_48` moved by 2e11 and by 5e12, and `NEAR_REGULAR_ROSETTE5_40` by 4e10: complete with 5, 12 and 1 violations *[M]* | 7 |
| `extreme-extent-misread` | Finite squares at the limits of the double range are misread. Each must solve, or be refused for its extent (P:U10) | Corners at ±4.4e307 fail a step, ±1e308 reads as self-intersecting, and a side of 1e-310 collapses to a zero-area complete result *[M]* | 6 |
| `consumer-bars-in-caller-units` | Absolute bars lose rings and swallow the clip at small scale. The result must scale with the input (P:U13) | Rectangle (0,0) (0,37) (83,37) (83,0) at 0.4 of the maximum offset: scaled by 1e-10 it has no ring, and by 1e-11 its strips cover the whole area *[M]* | 10 |
| `offset-rings-lost-beside-event` | An offset a few ulps below an event time loses every ring, and the plain ring entry returns an empty list. The rings must tile with the strips (new) | Outline (4,6) (4,8) (1,8) (1,14) (6,14) (6,12) (7,12) (7,6), hole (5,9) (6,9) (6,10) (5,10): at 0.9999999999999997 no ring, three unclosed chains and 28 of 39 area covered; at 1 two rings *[M]* | 10 |
| `slicer-origin-cap` | The 512-iteration guard silently ends origin sampling on a long frontage. A frontage that no merge made may not exceed the maximum width (new) | Rectangle 6,000 × 100, strips at depth 20, widths 8 to 10, no irregularity, seed 1, no area limits: 511 parcels, one 1,392 wide *[M]* | 15 |

22. **These recorded items get no note**, for the reason given.

| Item | Reason at the pin |
|---|---|
| K1 of P:U2, single loop and holed | **No defect**: both specimens now solve soundly, and their tests are green *[M]* |
| P:U5d as recorded, two failing translations | **No defect**: both complete with no diagnostic *[M]*. Upstream's backlog is stale. What remains has its own note |
| The off-edge band of P:U5c as recorded | **No defect**: both 80-cell sweeps fail no cell *[M]*. One complete wrong cell remains and has its note |
| P:U5a, contact between loops | **No defect**: refused by name by design *[M]*; upstream's cure is unbuilt and node 13 takes dirty input |
| P:U5b, other named refusals | **No defect**: deliberate refusals, held by green tests in node 8 |
| P:U5e, U5f, the held bars and the provisional stretch bar | **No defect shown**: deliberate and measured upstream, with no wrong answer exhibited |
| P:U5g, no guard on single loops | A missing guard; the wrong solves known to need it have their notes. The holed guard's stated blind spot *[N]* has no input on record, and a search of 111,864 random rectangle-union layouts, 51,741 of them complete, found no unsignalled one whose faces fail to tile at full depth *[M]* |
| P:U5h, causality never blocks completeness | **No defect**: by design |
| P:U5i, solve cost | A cost: 40 to 240 vertices took 62 ms to 26 s, all complete *[M]*. Node 14 measures it |
| P:U5j, corner guards unfuzzed | **No defect shown**: untested territory, for node 14's fuzzing |
| The intransitive arrival comparator (P:H3) | No wrong solve shown from it. DIFF-24 rules the sort |
| P:U6, U7, merge and decomposition | Removed by DIFF-02; both confirmed *[M]* |
| P:U8, the zero-area triangle; P:U11, repeated vertices | Removed by DIFF-03: the triangle is under the area bar, and U11's ten inputs are contact *[M]* that the narrowed rule still refuses, their sub-ring having no area *(inferred from the self-contact check's decision 10; the ten were not rerun)* |
| P:U8, coincident points | Removed by DIFF-66: DIFF-03's rule does not catch them *[M]* |
| P:U9, the unvalidated floor | Removed by DIFF-04 |
| P:U12, absolute parcel area | Removed by DIFF-08 |
| P:U14, the unbounded step loop | Removed by DIFF-07; no input that runs on was found or sought |
| Recursion's root-floor exhibits *[N]* | Node 11 writes those notes. The only failed region of the census run here is `Offset Cross Junction`'s root *[M]* |

### 2.6 Before the user moves `ue-src` out

23. **Every row has a ruling.**
24. **The register and the eleven issue notes exist, are indexed and pass `python Scripts/notes_schema.py check`.**
25. **Every capability has a node or the user's agreement to leave it out**, as §2.3 records.
26. **No tracked document needs `ue-src` or an audit to be understood or carried out.** From this node's completion
    neither is a source for a later spec, which works from the pinned TypeScript, the register and this spec.
27. **The lead has swept this spec, the register and the notes for engine identifiers, engine behaviour and host-game
    detail, and found none.**
28. **The lead has confirmed from git's path records alone, on every ref, that no path under `ue-src` was committed**,
    without reading, listing or searching the directory.
29. **The user alone moves the directory**, and no agent moves, copies, deletes or archives it. The node completes on
    the user's word that it has moved, recorded in the journal.
30. **The directory stays closed wherever it is moved**, and its line in `.gitignore` stays, so that a returned copy
    cannot be committed.

## 3. Deferred (explicitly out of scope)

- The API, names and representation of any capability, the value of the step bound, and the sort's algorithm: each
  belongs to the node named.
- Any cure of a defect: scope 25 holds cures for after parity unless upstream cures first and the pin moves, or the cure
  is ruled a correction of an objective error (SSC.D602).
- The audits' sections this spec was not given, which include the rest of the parity audit's hazards: this spec makes no
  claim that the register covers them.
- A re-check of any claim about the reference C++, which the closure forbids.

## 4. Retirement

- `ue-src`, by the user, when §2.6 holds.
- After the move, and in the commit that records it, the wording that describes `ue-src` as present is amended in
  [CLAUDE.md](../../CLAUDE.md), the [team skill](../../.claude/skills/standing-cpp-team/SKILL.md) and the agent
  definitions [cpp-implementer](../../.claude/agents/cpp-implementer.md),
  [cpp-verifier](../../.claude/agents/cpp-verifier.md),
  [safety reviewer](../../.claude/agents/cpp-safety-correctness-reviewer.md) and
  [style reviewer](../../.claude/agents/cpp-style-decomposition-reviewer.md), keeping the closure.
