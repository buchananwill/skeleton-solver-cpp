---
title: "Holed Solver Proof: Fixed Design Decisions"
type: decision-spec
area: core
status: completed
date: 2026-12-19
part_of: [holed-solver-decisions.md]
depends_on: [single-loop-proof-decisions.md]
verified_by: [skeleton.holed, skeleton.solve_steps, skeleton.solve_sound_sweep_holed]
---

# Holed Solver Proof

This spec narrows node 8's [holed solver](./holed-solver-decisions.md) ("node 8 n") to what proves it: the oracle data
the corpus lacks, the tests, the known reds, the parity check's holed half and the exit. It fixes declarations (§1) and
behaviour (§2), without function bodies. [Single-loop proof](./single-loop-proof-decisions.md) is "node 7 proof n",
[oracle](./oracle-decisions.md) "oracle n" and the [retirement spec](./reference-retirement-decisions.md)
"retirement n". *(measured)* is a tally read from the committed oracle, or from `feature/single-loop-vectors` at
`a25b787`, by text search on 2026-12-19, *(inferred)* a reading not run, and *(unmeasured)* what was not tried.

The corpus holds 357 holed cases, which node 7 counts apart as awaiting node 8 (node 7 proof 24): the 21 of `holed`,
none of which signals trouble, and the 336 of `sweep_holed`, of which 265 signal nothing and 71 do *(measured)*:

| Signal | Cells | Which |
|---|--:|---|
| refused as `multi_ring_step_refused`, incomplete | 29 | 28 jittered cells of Holed A, A′, B, C1, D, E and F, and A′ at 1e10 |
| blocked by the holed guard, incomplete | 7 | B s0 (planarity), D s1 and s3 (topology), D s4, E s0, s3 and s6 (planarity) |
| complete with an unculled self-loop alone | 5 | C2 s4, C2′ s0, s5 and s7, E s5 |
| complete with a causality violation | 30 | 29 cells translated by 1e11 to 1e13, and A′ s0 |

No holed case records more than 12 snapshots, and the corpus never shows `simultaneous_across_rings`,
`holed_equal_time_violation` or `holed_time_order_violation` *(measured; oracle 52)*.

## 1. Type Roster

```text
tests/                        holed_tests.cpp: skeleton.holed; per feature of skeleton.solve_stages that node 8 adds,
                              solve_stages_<feature>_tests.cpp and solve_stages_<feature>_pun_checks.cpp (node 7 proof
                              11's form)
tests/oracle/solve/           index.txt gains the three families; holed_exhibits/, holed_specimens/, holed_branches/,
                              each <name>.case and <name>.trace
tools/oracle/                 solve_holed_families.mjs (new); solve_branches.mjs, solve_unreached.mjs, solve_corpus.mjs,
                              solve_proof.mjs and oracle_solve.test.mjs, all merged
tests/parity/                 main.cpp and parity_verdict.h: the parity check's holed half
tests/test_manifest.txt       node 8's rows and reds
```

`tools/oracle/solve_holed_families.mjs`, in TypeScript's notation; each entry is `[name, outline, options]`, the holes
and weights in `options`

```ts
export const HOLED_EXHIBITS: [string, Vector2[], SolveSkeletonOptions][];   // the issue notes' holed inputs
export const HOLED_SPECIMENS: [string, Vector2[], SolveSkeletonOptions][];  // upstream's flat-ring and third-front tests
```

`tests/solve_invariants.h` (node 7 proof §1, unit 21's), unchanged in declaration

```cpp
// Read on a holed result: the arcs form one connected graph whose cycle rank is the hole count (seam S15).
[[nodiscard]] std::vector<std::string> find_unsoundness(skeleton_solver::solve_result const& result,
                                                        skeleton_solver::perceptual_floor_length floor);
```

## 2. Decisions / Specification

### Data

1. **Node 8's families join node 7's solve index, under its grammar and its two operations** (oracle 32, 52; node 7
   proof 1), as they are solve cases of the same kind, and the index's count proof grows by them.
2. **The families supply what the corpus lacks**:

   | Family | Cases | Contents |
   |---|--:|---|
   | `holed_exhibits` | 10 | the holed exhibits of three notes, as their literal numbers: `seed_10`, `three_holes_in_a_row`, `grid_129`, `k2` and `k2_rotated` of `straight-bisector-collinear-walls`; `fuzz_199`, `fuzz_800` and `fuzz_139` of `weighted-split-missed`; `grid_523` and `grid_1977` of `three-run-vertex-event-refused` |
   | `holed_specimens` | 17 | upstream's specimens in `holed-flat-and-third-front.test.ts` and `holed-simultaneous-rings.test.ts`, and the weighted holed specimen of `holed-guard.test.ts` at `6ae0121`, scan 2072 (SSC.D354): E′, E′ translated by (1/3, 1/7), E′ turned by √2 rad and moved, E′w, the facing-band specimen and its asymmetric variant, 2h-int-1 and 2h-int-1w each still, translated and turned, 2h-int-86, 2h-int-144, 2h-int-371 and 2h-int-113 |
   | `holed_branches` | as found | the fewest further inputs, from integers and upstream's own constants, that reach what the coverage proof finds unreached |

3. **The specimens exist because no roster case reaches the flat-ring or third-front rule**: upstream's own test finds
   neither rule firing on any fixture of `HOLED_TEST_POLYGONS`, and finds them on E′, the facing bands and 2h-int-1
   *(measured by upstream's `holed-flat-and-third-front.test.ts`, read, not run)*. The flat refusal is reached by the
   corpus's Holed A jittered seed 0.
4. **The corpus's holed cases are not repeated**: the 21 and the 336, traces included, are committed, so the sweep's
   holed cells need tests and no data.
5. **The export fails unless the data proves itself, as node 7 proof 5 states, extended to node 8**: block coverage
   adds `flat-rings`, `ring-components` and `holed-guard` to its files and runs over the corpus's holed cases with the
   families; every node 7 entry of the reviewed list whose reason is node 8 becomes reached, a `stage_test` entry
   naming its row, or a `not_ported` entry citing the decision of node 8 that rules its branch out, as decisions 2 and
   8 do for `thirdFrontResolved`'s probe call and `describe` (amended by SSC.D672); and no case meets an outline
   predicate.
6. **About 0.3 MB is committed, as the user agreed (SSC.D535)** *(unmeasured: 27 cases at the holed suites' mean of 9 KB,
   from 188,383 bytes over 21 and 3,246,215 over 336 (measured), and `holed_branches`)*, and an export over 3 MB
   returns to the user, as under SSC.D113.
7. **The probe's firing counts are not asked** (oracle §3): the bits, the coverage proof and the stage rows show each
   rule reached.

### What is expected of a case

8. **Node 7 proof 7's rule decides a holed case's expectation**: its bits are a green step row's only where no known red
   names it and upstream's record passes soundness, and a case upstream refuses by name has its refusal as the
   expectation, as retirement 22 holds every other named refusal (P:U5b) by a green test here. So fuzz 199, `grid_523`
   and `grid_1977` take step rows (SSC.D532).
9. **A holed result is sound by node 7 proof 9's rules, with the tree rule read as one connected graph whose cycle rank
   is the hole count**, which for one loop is the same tree. A culled self-loop is no arc.
10. **The expected green step rows of the holed corpus number 315**: the 21, the 265 that signal nothing and the 29
    refused by name *(inferred; a case recorded clean that fails soundness lowers it)*.
11. **Each of the 42 other trouble cells is named under a note the lead has seen before its rows land** (node 7 proof
    10, CT.R12): the 7 blocked by the guard, the 5 with an unculled self-loop and the 30 with a causality violation.
    No waiver, exclusion or pinned count stands in for a note.
    A 43rd, silent cell has [its own note](./ISSUE-holed-courtyard-silent-area-loss.md) and is red at H15 (amended by
    SSC.D618).

### Tests

12. **The suites are these, one named row per case or table entry** (oracle 35), with corpus ids as `<suite>_<name>` and
    family ids as `<family>_<name>`. A suite named with `<feature>` holds that part of its cases, as node 7 proof 11
    splits them: `roster` the 21 of `holed`, `sweep_holed` the 336, and each of the three families its own name. No holed
    case meets `solve_steps_large`'s rule.

    | Test | Rows | Asserts |
    |---|---|---|
    | `skeleton.solve_steps_<feature>.corpus.<id>`, `.family.<id>` | the holed cases whose bits are expectations | as node 7 proof 11's rows: the whole stepped outcome but `detail`, the trace, W1 to W4 at every boundary, the last snapshot, `solve_skeleton` equal and a second solve identical; W3's clause that every live bisector stands in some step input is not read for the members of an input refused by name and the bisectors its step bore before the refusal, as the step reports them for that failure, at every boundary from that refusal on, as the refusal drops its input by design and no later input holds them; it is read for every other live bisector, another input's of the same step and that input's births included, every other clause is read, and a step failure of no named kind exempts nothing (amended by SSC.D661, SSC.D664, SSC.D666 and SSC.D667) |
    | `skeleton.solve_sound_<feature>.corpus.<id>`, `.family.<id>` | every holed case that completes or is incomplete but not refused by name, and every case refused by name whose refusal an issue note records as a defect (amended by SSC.D680) | soundness, and an exhibit's note's correct result; a row whose note records its refusal as a defect is red |
    | `skeleton.holed.refused.<id>` | every holed case refused by name but one whose refusal an issue note records as a defect: the 29 refused cells, `grid_523`, `grid_1977` and six of `holed_branches` (amended by SSC.D678 and SSC.D680) | `complete` false, one refusal diagnostic of the recorded kind, `step_failure` and `unresolved_edges` |
    | `skeleton.holed.diff_07.<id>` | every solved holed case | at most half the step limit (DIFF-07) |
    | `skeleton.holed.demo.<id>` | the corpus's holed green step rows (amended by SSC.D680) | the same SVG bytes from the solved scene as from the replay |
    | `skeleton.solve_stages.<feature>.<row>` | hand-written | below |

13. **The stage features are `holed_driver`, `refusals`, `cross_rings`, `third_fronts`, `layer_refusals`, `flat_rings`,
    `components`, `ring_children` and `holed_guard`**, each with its own rows file and pun-check file.
14. **Stage rows call the private headers with exact hand-written states** (CT.R1), and have a row for:
    - each worked example of node 8's spec;
    - each of the twenty-one refusal kinds and `several_rings` on a ring under three, with exactly the state changed
      before it, its diagnostic kind and nothing after, so every named refusal has a green test;
    - each flat-ring clause on upstream's hand-built rings, the base ring that passes, and a ring of one node;
    - each comparison at its bar and on NaN (the front's offset, the stretch bar, the facing cosine, the degenerate
      area, the guard's gaps), named with `_nan` where it exists for NaN (SSC.D251);
    - `find_cross_ring_runs` on one run each of two rings, two runs on one ring with a third, three rings, a whole-ring
      run, and a merge on one ring or on none;
    - the facing gap's one facing, none, two, a grazing gap and unequal weights between same-facing parallel walls;
    - the on-wall cut's link order on rings of two and four, and its piece chosen by the union of two rings;
    - each holed-guard finding, equal time and time order among them, which no corpus case reports *(measured)*; the
      time-order finding also on scan 2072's literal numbers, a weighted holed solve with edges 27 and 29 backwards in
      time and nothing else blocking, so that the guard alone makes the result incomplete (SSC.D354).
15. **Node 7 proof 11's `skeleton.single_loop.several_rings.<id>` rows are retired in the change that lands node 8's
    driver branch**, as they assert node 7's refusal of those 21 cases, whose bits become step rows.

### Known reds

16. **Each known defect fails by its row's name, and its note contains that name** (node 7 proof 17). These rows of
    the `skeleton.solve_sound_<feature>` suites are red, with no step row:

    | Note, after `ISSUE-` | Rows after `skeleton.solve_sound_holed_exhibits.family.`, or as the row says |
    |---|---|
    | `straight-bisector-collinear-walls` | `holed_exhibits_seed_10`, `holed_exhibits_three_holes_in_a_row`, `holed_exhibits_grid_129`, `holed_exhibits_k2`, `holed_exhibits_k2_rotated` |
    | `weighted-split-missed` | `holed_exhibits_fuzz_800`, `holed_exhibits_fuzz_139`, and `skeleton.solve_sound_holed_specimens.family.holed_specimens_scan_2072` (SSC.D368, SSC.D532) |
    | `holed-courtyard-silent-area-loss` | `skeleton.solve_sound_sweep_holed.corpus.`'s row for the 43rd cell of decision 11, at H15 (SSC.D618) |
    | as decision 11 names | the 42 corpus cells of decision 11, under `skeleton.solve_sound_sweep_holed.corpus.` |

17. **K2 and its rotated sibling are red although the guard signals them**: a blocking finding of the guard reports a
    wrong answer and refuses no input, so CT.R11's green-on-refusal does not apply, and the bits are the parity
    check's. Fuzz 139 stays red as SSC.D97 rules. **Fuzz 199 is not red**: reflexness read from the walls' turn
    (SSC.D354) solves it soundly, so its sound row is green, and it is no longer the guard's weighted time-order
    specimen, which is scan 2072 (decision 14).
18. **`grid_523` and `grid_1977` are green on their refusal, `simultaneous_across_rings`, and their note stays open**
    (retirement 18), its row names added to it.
19. **An exhibit's sound row also asserts its note's correct result**: complete and sound for the straight-bisector
    five, and for the weighted three `T(target) >= T(source) - 1e-9 * extent` on every interior edge with a target.

### The parity check

20. **The parity check compares every holed case of the corpus and the families with upstream, sound or not**, by the
    comparison the step rows use, and its `awaiting` count is retired, so it prints `parity <compared> equal <n> excused
    <n>` (node 7 proof 24, 25).
21. **No deviation excuses a holed case**, and DIFF-70 is read by the comparison itself, as node 7 proof 23 has it.

### Tiers, waits and exit

22. **Each unit closes as [verification](./verification-decisions.md) 2 to 5 say.**
23. **The node exits on a Linux `verify all` and `oracle check`** (amended by SSC.D617: `gate` guards `main` alone) with
    the reds exactly the named list and parity at no unexcused difference over the holed cases, and completes with
    `verified_by` naming `skeleton.solve_stages`, `skeleton.holed` and every suite that 12 splits by feature.
24. **The parts wait as follows, and on nothing else**:

    | Part | Waits on |
    |---|---|
    | the data | the user's agreement to its size, and `feature/single-loop-vectors` merged |
    | the solver and its stage rows | node 7's units 1 to 20 merged, and the seam report's questions ruled |
    | the corpus's holed suite rows | the solver, node 7's unit 21 and 22 merged, and the notes of decision 11 |
    | the families' suite rows | the data, and those notes |
    | the parity check's holed half | node 7's unit 23 merged |
    | the node's completion | a Linux `verify all` (SSC.D617), and node 7 completed |

25. **The implementing change carries its standing texts**: the notes gain their rows' names, the core index any new
    note, the changelog its line (node 8 48), and the lead puts to the user the line of node 9's frame check that
    expects a holed solve to draw `unresolved` stubs until node 8.

## 3. Deferred (explicitly out of scope)

- Faces that tile a holed region's area: node 10's strips.
- A cross-platform fuzz of holed inputs: node 14.
- The holed sweep at recursion depth: node 11, which takes single loops alone.

## 4. Retirement

- Node 7 proof 11's 21 rows of `skeleton.single_loop.several_rings`.
- The parity check's `awaiting` count.

## 5. Settled questions

None is open. The user approved all three as recommended (SSC.D328).

| # | Question | Recommendation | Alternative |
|---|---|---|---|
| 1 | Which notes name decision 11's 42 cells? | Two new notes: `holed-far-translation-causality` for the 29 translated cells, and `holed-jitter-unsound` for the 13 jittered ones (7 guarded, 5 self-loops, A′ s0), each split later where measurement shows two causes. | Extend `far-translation-causality` and `straight-bisector-collinear-walls`, whose exhibits are single-loop or unjittered. |
| 2 | Are K2, its sibling and fuzz 199 red though upstream's guard catches them (journal SSC.D97 left it to this spec)? | Red (decision 17): the guard's finding is no refusal of the input. SSC.D354 amends it: fuzz 199 is cured, so only K2 and its sibling are red. | Green on the guard's finding, which pins a defect's signature against CT.R11. |
| 3 | May the exporter compute the six moved specimens by upstream's test expressions (`+ 1/3`, `+ 1/7`, `cos` and `sin` of √2) under the pinned runtime, recording their bits? | Yes: C++ reads the recorded bits and never regenerates them (oracle 12), and the runtime is pinned. | Leave the six out, losing the motions that move a flat ring's area off zero. |
