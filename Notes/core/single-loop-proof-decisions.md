---
title: "Single-Loop Proof: Fixed Design Decisions"
type: decision-spec
area: core
status: completed
date: 2026-12-18
part_of: [single-loop-decisions.md]
verified_by: [skeleton.solve_stages, skeleton.solve_steps, skeleton.solve_sound, skeleton.single_loop]
---

# Single-Loop Proof

This spec narrows node 7's [single-loop solver](./single-loop-decisions.md) ("node 7 n") to what proves it: the oracle
data the corpus lacks, the tests, the parity check that SSC.D76 and oracle 50 give to this node, and the demo's move to
the C++ solver. It fixes declarations (§1) and behaviour (§2), without function bodies.
[Oracle](./oracle-decisions.md) is "oracle n", [headless demo](./headless-demo-decisions.md) "node 4 n" and
[boundary](./boundary-decisions.md) "node 6 n". *(measured)* is a tally read from the committed oracle by text search
on 2026-12-18, *(inferred)* a reading not run, and *(unmeasured)* what was not tried.

The corpus holds 714 single-loop cases *(measured)*: 2 refused, 7 of the known-defect roster, and 29 whose upstream
record signals trouble, one of those on the roster: 2 incomplete and 27 complete with a causality violation.

**The self-contact check that this completed spec describes is not built** (SSC.D629): where it states that check's rule
or the refusals it narrows, it states the approved rule and not the code, which refuses any contact as
`outline_touches_itself`.

## 1. Type Roster

```text
tests/                        solve_steps_tests, solve_sound_tests, single_loop_tests: each .cpp
                              solve_stages_tests.cpp, the suite's entry registration alone, and per feature of
                              skeleton.solve_stages its rows' solve_stages_<feature>_tests.cpp and its pun checks'
                              solve_stages_<feature>_pun_checks.cpp (amended by SSC.D228, SSC.D231, SSC.D262)
                              solve_comparison, solve_invariants, wavefront_invariants, case_solve: each {h,cpp}
                              trace_boundary_comparison and case_options, each {h,cpp}: one boundary's differences, and
                              an oracle case's input as a call takes it (amended by SSC.D464)
tests/parity/main.cpp         skeleton_solver_parity, outside CTest
tests/oracle/solve/           index.txt, <family>/<name>.case, <family>/<name>.trace
tools/oracle/                 solve_corpus.mjs, solve_format.mjs, solve_proof.mjs
tools/oracle_reader/          gains solve_index, its header and source, and outcome_comparison, its header and source
                              (amended by SSC.D204)
demo/source/                  solve_source.cpp: read_scene by the solve; no reader; reads through demo/document's
                              parser and solves by solve_stepped (amended by SSC.D204)
demo/replay/                  replay_source.{h,cpp}: skeleton_solver_demo_replay, node 4's oracle source renamed, made
                              by whichever of nodes 7 and 9 lands first (amended by SSC.D204)
Scripts/dev.py                the parity check inside `test`, `verify` and `gate`
```

`tools/oracle_reader/include/skeleton_solver_oracle/solve_index.h`

```cpp
namespace skeleton_solver_oracle
{
using solve_family_name = strong_value<struct solve_family_name_tag, std::string>;
using deviation_name = strong_value<struct deviation_name_tag, std::string>; // "diff_67"
struct solve_case_entry { solve_family_name family; case_name name; std::optional<deviation_name> deviation; };
[[nodiscard]] read_result<std::vector<solve_case_entry>> read_solve_index(std::string_view text);
[[nodiscard]] std::string make_solve_case_path(solve_case_entry const& entry);  // relative to tests/oracle
[[nodiscard]] std::string make_solve_trace_path(solve_case_entry const& entry);
}
```

`tools/oracle_reader/include/skeleton_solver_oracle/outcome_comparison.h` (amended by SSC.D204, SSC.D263, SSC.D300)

```cpp
namespace skeleton_solver_oracle
{
// Strict on every bit but two: a recorded -0 component reads as +0, and a recorded max_offset of inf as absent
// (DIFF-70).
[[nodiscard]] std::vector<std::string> find_outcome_differences( // was: tests/solve_comparison.h's
    skeleton_solver::stepped_solve_outcome const& actual, case_record const& expected);
}
```

`tests/case_solve.h`, `tests/solve_comparison.h`, `tests/solve_invariants.h`, `tests/wavefront_invariants.h`

```cpp
namespace skeleton_solver_tests
{
[[nodiscard]] skeleton_solver::stepped_solve_outcome solve_case(skeleton_solver_oracle::case_input const& input);
[[nodiscard]] std::vector<std::string> find_trace_differences( // `also` sees every boundary of the same solve
    skeleton_solver_oracle::case_input const& input, skeleton_solver_oracle::trace const& expected,
    skeleton_solver::detail::step_observer const& also = {});
[[nodiscard]] std::vector<std::string> find_unsoundness(skeleton_solver::solve_result const& result,
                                                        skeleton_solver::perceptual_floor_length floor);
[[nodiscard]] std::vector<std::string> find_wavefront_breaches(
    skeleton_solver::detail::solver_state const& state,
    std::span<skeleton_solver::detail::step_input const> inputs);
}
```

`demo/source/solve_source.cpp`, `demo/replay/replay_source.{h,cpp}`

```cpp
namespace skeleton_solver_demo
{
[[nodiscard]] std::variant<scene, source_failure> read_scene(std::string const& path);        // was: the oracle's
[[nodiscard]] std::variant<scene, source_failure> read_replay_scene(std::string const& path); // that answer, renamed
}
```

`tools/oracle/solve_corpus.mjs`, in TypeScript's notation

```ts
export interface SolveCase { family: string; name: string; deviation: string | null; vertices: Vector2[];
                             options: SolveSkeletonOptions }
export function gatherSolveCases(upstream: Upstream): SolveCase[];
```

`tools/oracle/solve_format.mjs`

```ts
export function formatSolveIndex(cases: readonly SolveCase[]): string;
```

`tools/oracle/solve_proof.mjs`

```ts
export function proveSolveData(upstream: Upstream, directory: string): string[];
```

```text
tests/oracle/solve/index.txt
  skeleton_solve_index 1                     then oracle index.txt's upstream, runtime and compiler lines
  cases <count>
  case <family> <name> diff_<nn>|-           *
  end
<name>.case, <name>.trace                    oracle §1's grammar, unchanged
```

## 2. Decisions / Specification

### Data

1. **Node 3's exporter writes and checks this data through its two operations** (oracle 52, SSC.D70), under an index of
   its own, so the corpus keeps its 1,071 cases and counts (SSC.D106) and the case and trace readers serve unchanged.
2. **The families supply what the corpus lacks**:

   | Family | Contents |
   |---|---|
   | `exhibits` | the four single-loop exhibits absent from the corpus, as their notes' literal numbers: seed 795, the collinear samples, fuzz 147 and fuzz 138 |
   | `roster_reversed` | the 72 single and weighted roster cases wound the other way, weights following their edges, which brings `winding_normalised` |
   | `weighted_rosters` | the 53 clean single fixtures under weights cycling 1, 1.5, 2, 1.25 from edge 0, as the corpus has 10 solved weighted cases *(measured)* |
   | `unwound` | the triangle, the square and one L wound widdershins under `as_given` |
   | `sort` | node 5 §5's two weighted witnesses: the regular 23-gon, which must equal upstream, and the 27-gon, marked `diff_67` |
   | `branches` | the fewest further inputs, from integers and upstream's own constants, that reach what the coverage proof finds unreached |

3. **The other node 7 exhibits are corpus cases already and are not repeated**: the cross junction, the near-floor plus
   and the three far translations *(measured)*.
4. **Upstream computes every expectation, and the tool restates none of its conditions** (CT.R4, oracle 22): the index
   names a deviation and judges nothing else.
5. **The export fails unless the data proves itself**:
   - each case passes node 3's assertions and proofs, and none meets an outline predicate of DIFF-02, DIFF-03 or
     DIFF-66, a contact with `contact_open` not being one (SSC.D576, SSC.D588);
   - no single-loop input at any boundary, the corpus's included, is a step of several rings, by upstream's
     `ringsOfWavefront` observed at that boundary;
   - every block of upstream's functions that node 7 ports is observed reached, by the block coverage node 5's exporter
     uses, or is on a reviewed list of unreached blocks with the stage test that covers it.

   That list cites each stage row by its full name, `skeleton.solve_stages.<feature>.<row>`, or for the test-side
   wavefront check `skeleton.wavefront_invariants.<row>`, which the change that creates the row fixes, and the gate
   fails when a cited row is not in `tests/test_manifest.txt` (amended by SSC.D228 and SSC.D503). A block that no row can run is listed with the issue note that says why in place
   of a row.
6. **About 2 MB is committed on the user's agreement** *(unmeasured: 134 cases at the rosters' mean of 14 KB, and the
   `branches` family)*, and an export over 3 MB returns to the user before it is committed, as under SSC.D113.

### What is expected of a case

7. **A case's bits are a green test's expectation only where nothing marks it wrong** (oracle 49, SSC.D77): it is not
   on the known-defect roster, no issue note names it, and upstream's record passes the soundness rules below. A
   refused case's expectation is its refusal.
8. **The expected green step rows of the corpus number 659**: 714 less the roster's 7, the 28 other cases that signal
   trouble and 20 that upstream records as clean and that fail soundness *(inferred from the records; amended by
   SSC.D491)*.
9. **A sound result is all of these, derived by the test from the public result and never from the solver's
   diagnostics alone** (CT.R8), and the output invariants are rows of their own (11; amended by SSC.D258, SSC.D263):
   - `complete`, and no diagnostic but `winding_normalised` and `vertices_canonicalised`;
   - ids in range, ids as indices, each edge in its source's `out_edges` and, with a target, in that node's `in_edges`,
     which ascend;
   - every culled edge ends at its source and no other edge does;
   - the arcs, one per node pair, culled edges left out, form one connected graph that reaches every exterior node and
     whose cycle rank equals the hole count, which on one loop is one tree (amended by SSC.D275);
   - each wall's two ends are joined by a walk over the interior edges that name it as a parent;
   - the test's own copy of the four causality oracles finds nothing at the solve's floor.
10. **A case that fails soundness with no issue note naming it stops the work and goes to the lead** (CT.R12): it is
    given no waiver, exclusion or pinned count. The rule on diagnostics is not the only one that finds cases in the
    corpus: decision 8 counts 20 that upstream records as clean and that fail soundness (amended by SSC.D491).

### Tests

11. **The suites are these, one named row per case or table entry** (oracle 35, CT.R3), with corpus ids as
    `<suite>_<name>` and family ids as `<family>_<name>`. A suite named with `<feature>` holds that part of its cases,
    split as 16 says:

    | `<feature>` | Cases |
    |---|---|
    | `roster` | `single`, `weighted`, `holed`, `exhibits`, `branches`, `sort`, `unwound` |
    | `roster_reversed`, `weighted_rosters`, `sweep_corpus`, `sweep_holed`, `sweep_ladder`, `sweep_regular` | that family's or corpus suite's |
    | `sweep_fine_<shape>` | `sweep_fine`'s of that shape, `circle48` or `rosette40` |
    | `offedge_s<seed>`, `alongedge_s<seed>` | `sweep_offedge`'s and `sweep_alongedge`'s of that seed, every shape and size |

    The step rows alone split once more, as each solves its case several times: `solve_steps_large_<feature>` holds the
    jittered `plus` shapes of `k9` and `k10` and the regular polygons over 48 sides, and `solve_steps_<feature>` the
    rest.

    | Test | Rows | Asserts |
    |---|---|---|
    | `skeleton.solve_steps_<feature>.corpus.<id>`, `.family.<id>`, and `solve_steps_large_<feature>` | the cases whose bits are expectations | the whole stepped outcome but `detail`, the trace at every boundary, W1 to W4 at every boundary, the last snapshot equal to the graph, `solve_skeleton` equal to the stepped result and a second solve identical |
    | `skeleton.solve_sound_<feature>.corpus.<id>`, `.family.<id>` | every solved single-loop case but `unwound` | soundness, and an exhibit's note's own correct result |
    | `skeleton.single_loop.unwound.<name>` | 3 | `complete` false, a blocking diagnostic and, with a failed step, its snapshot named |
    | `skeleton.single_loop.several_rings.<id>` | the 21 holed roster cases | snapshot 0 and trace boundary 0 bit for bit, then the named refusal, `step_failure`, `unresolved_edges` and incomplete |
    | `skeleton.single_loop_invariants_<feature>.<id>` | every case of the corpus and the families, `unwound` included | no double of the whole `stepped_solve_outcome`, the result and every snapshot, is NaN, infinite or `-0` (scope 47, DIFF-70; amended by SSC.D263); an unbounded `max_offset` is returned absent, so no case of the corpus fails for an infinite one (amended by SSC.D300) |
    | `skeleton.single_loop.diff_67.regular_27` | 1 | complete, sound and identical twice; no upstream bits |
    | `skeleton.single_loop_diff_71.comb` | 1 | the 202-vertex comb of DIFF-71 solves complete and sound, with no step of two rings; no upstream bits (amended by SSC.D330, SSC.D503) |
    | `skeleton.single_loop.diff_70` | 1 | a case whose upstream basis holds `-0` solves to +0 there, a solved `pentagon_house` returns the `max_offset` of its bisectors 7 and 8, +infinity upstream, absent, and nothing inside either solve moves (retirement 9; amended by SSC.D263, SSC.D300) |
    | `skeleton.single_loop_diff_07_<feature>.<id>`, `skeleton.single_loop.diff_07.exhausted` | every solved single-loop case, and an exhausted solve | at most half the limit; with a limit of 1, the failure, its boundary and no input left |
    | `skeleton.single_loop.parity.<row>` | 7 | what the parity check makes of a planted mark and planted differences (22, 23) |
    | `skeleton.solve_invariants.exhibit_<row>` | 11 | each exhibit instrument of 19 on a sound graph and on planted breaches, as the rows that run it on a solve are red whatever it returns |
    | `skeleton.single_loop_demo_<feature>.<id>` | the corpus's green step rows | the same SVG bytes from the solved scene as from the replay |
    | `skeleton.solve_comparison.<row>` | hand-written | what the outcome's comparison of 12 and the trace's report on planted differences |
    | `skeleton.solve_invariants.<row>` | hand-written, beside the exhibits' | the soundness rules of 9 on a sound result and on planted breaches |
    | `skeleton.wavefront_invariants.<row>` | hand-written | W1 to W4 on a sound state and on planted breaches |
    | `skeleton.solve_stages.<feature>.<row>` | hand-written | below |

    `find_unsoundness` is unchanged and still skips `unwound`. A NaN magnitude for a NaN travel (node 7 37) is upstream
    behaviour kept under SSC.D10, as `max_offset`'s NaN is: an invariant row that finds one is a known red with an
    issue note, and no refusal is added (amended by SSC.D263).

    Each feature of `skeleton.solve_stages` has its own file of rows, `tests/solve_stages_<feature>_tests.cpp`, named
    for it, and its own pun-check file, `tests/solve_stages_<feature>_pun_checks.cpp`; `tests/solve_stages_tests.cpp` holds only the
    suite's entry registration, which adds every feature's rows (amended by SSC.D228, SSC.D231, SSC.D262).

    A template or a `std::function` alias whose parameter list cannot be pun-checked as declared, as `find_orbit` and
    `step_observer`, is checked through a concrete instantiation. Where even that is impossible the unit stops and
    reports it to the lead, as [node 7](./single-loop-decisions.md) 51 allows no further exemption (amended by
    SSC.D231).

12. **Every comparison is by bits, with NaN equal by being NaN and no tolerance** (oracle 27): topology, counts, every
    order, flags, loop maps, normalisation, each diagnostic's kind, element and magnitude, and the first failed
    snapshot. The outcome's comparison is the reader library's `skeleton_solver_oracle::find_outcome_differences`, so
    the tests, the parity check and node 9's viewer share one comparison (amended by SSC.D204). It reads a recorded
    `-0` component as +0 and a recorded `max_offset` of `inf` as absent (DIFF-70), and is strict on every other bit,
    so no case is marked in the index for it and the viewer shows no spurious difference (amended by SSC.D263,
    SSC.D300).
13. **The trace is read through the production pipeline's observer** (CT.R2, CT.R13): the test passes `solve_observed`
    a reader of its own and reimplements neither the loop nor what precedes it. A token standing in a slot at a boundary
    is a difference, as the trace cannot say one.
14. **Stage tests call the private headers with exact hand-written states** (CT.R1, foundation 13), and have a row for:
    - each worked example of the node's three specs;
    - each comparator at equality, at each side of its bar, on both zeros and on NaN;
    - each link writer on a ring of two and of four, and a layer with a stale token;
    - each step failure kind, with exactly the state changed before it and nothing after;
    - each causality oracle, `rate` among them, which no single-loop case of the corpus reports *(measured)*.
15. **A branch that no public or private path can show is an issue note named at the weaker assertion** (CT.R15), and
    no seam is added.
16. **A suite that cannot finish within foundation 22's limit is split by feature and the limit is not raised.**

### Known reds

17. **Each known defect fails by its row's name, and its note contains that name** (foundation 30, scope 34). These 59
    rows of the `skeleton.solve_sound_<feature>` suites are red, and no step row exists for any of them (amended by
    SSC.D491, which groups the new notes by symptom and establishes no cause):

    | Note, after `ISSUE-` | Rows after `skeleton.solve_sound_<feature>.` |
    |---|---|
    | `coaxial-completion-dead-end` | `corpus.single_offset_cross_junction`, `corpus.sweep_corpus_corpus_0_000001_offset_cross_junction`, `family.roster_reversed_single_offset_cross_junction` |
    | `far-translation-causality` | `corpus.sweep_fine_fine_circle48_<t>` for `t` of 2e11, 5e12, 6e12, 7e12, 8e12, 9e12 and 1e13, and `corpus.sweep_fine_fine_rosette40_<t>` for 4e10, 5e10, 6e10, 5e12, 6e12, 7e12, 8e12, 9e12 and 1e13, each `t` written out in digits |
    | `near-floor-jitter-backwards` | `corpus.sweep_offedge_offedge_l_` then `k2_s55433`, `k8_s47514`; `corpus.sweep_offedge_offedge_plus_` then `k10_s15838`, `k10_s23757`, `k10_s63352`, `k4_s47514`, `k4_s7919`, `k6_s15838`, `k8_s63352`, `k9_s63352` |
    | `collinear-samples-backwards` | `family.exhibits_collinear_samples` |
    | `weighted-split-missed` | `family.exhibits_fuzz_147`, `family.exhibits_fuzz_138`, and `family.weighted_rosters_` then `missing_edge_at_node_11`, `premature_split_octagon`, `premature_bisector_split_fails`, `premature_bisector_split_passes`, `slightly_deformed_peanut_1` |
    | `straight-bisector-collinear-walls` | `family.exhibits_seed_795` |
    | `jittered-ring-clearance`, a new note | `corpus.sweep_ladder_ladder_10x_s4` |
    | `translated-shape-malformed-skeleton`, a new note | `corpus.sweep_fine_fine_circle48_<t>` for `t` of 2e9, 4e10, 5e10, 6e10, 3e11, 4e11 and 5e11, and `corpus.sweep_fine_fine_rosette40_<t>` for 7e10, 8e10, 9e10 and 1e11 |
    | `jittered-outline-malformed-skeleton`, a new note | `corpus.sweep_offedge_offedge_plus_k7_s31676`, and `corpus.sweep_ladder_ladder_` then `1x_s1`, `1x_s2`, `1x_s5`, `1x_s6`, `3x_s2`, `3x_s3`, `3x_s6`, `3x_s7` |

18. **`ladder_10x_s4` gets a note of its own**: a jittered 32-gon at its own place completes with node 49 past its
    clearance by 1.73e-6 in unit space *(measured)*, which is neither the far-translation defect nor samples off an
    edge. That the cells of `far-translation-causality` and `near-floor-jitter-backwards` share their note's cause is
    *(inferred)* from their family and oracle; no cause is inferred for the notes that decision 17 marks new.
19. **An exhibit's row also asserts its note's "Correct result"**: for the weighted two, and the five
    `weighted_rosters` rows under the same note (amended by SSC.D491), `T(target) >= T(source) - 1e-9 * extent`, for seed 795 no two arcs crossing or overlapping, and for the collinear
    samples the bare shape's eight arcs, divided only where a sample's arc meets one, with one arc from each sample.
20. **The six other cases of the known-defect roster keep a green soundness row and no step row**: their root solves
    signal nothing *(measured)*, their recorded defects are recursion's, node 11's, and translation's, which the
    far-translation cells carry, and their bits are the parity check's.
21. **A family case that fails soundness is red only under a note the lead has seen**, and `unwound` is no defect, as
    a widdershins loop given as it stands is outside the solve's contract and is signalled.

### The parity check

22. **The parity check compares every single-loop case of the corpus and the families with upstream, sound or not**
    (SSC.D76, SSC.D77): the whole stepped outcome and trace, by the comparison the step rows use.
23. **It excuses a difference only on a case the index marks with a deviation**, names that deviation, and fails where
    such a mark is on no known row. DIFF-70 marks no case, as the comparison itself reads a recorded `-0` as +0 (12;
    amended by SSC.D263).
24. **The 357 holed cases are counted apart as awaiting node 8 and never as compared**, which node 8 ends
    *(interpretation of SSC.D77, for the lead)*.
25. **It runs where the picture check does**, after the suites of an unfiltered `test`, in `verify` and in the gate,
    on every preset but the two sanitised ones and under its emulator, spreading its cases across the hardware threads
    and printing in case order, byte for byte as one thread would (amended by SSC.D651); the gate's ThreadSanitizer row
    runs it too, and any report fails (amended by SSC.D660). It prints
    `parity <compared> equal <n> excused <n> awaiting <n>` and each differing id, a difference fails the operation, and
    none of it enters a suite's figure. It goes into `test` and `verify` before node 1's gate exists, and into the gate when the gate lands (amended by SSC.D228).
26. **The gate proves it on plants**: one changed bit in a sound case's record, one in a known-red case's while any
    single-loop case is a known red (SSC.D572), and a missing case each fail it.

### The demo

27. **`skeleton_svg` draws the C++ solver's own result through the public API** (node 4 2, scope 38), and its one form,
    its exits and the drawing are unchanged.
28. **Its input is a case file's leading input records**, read by the demo's own small parser up to `outcome` or
    `end`, so `render` and the picture check keep their files, a person can write one by hand, and `skeleton_svg`
    depends on the library alone as scope §1 says and SSC.D108 allowed only until this node. That parser is
    `demo/document`'s, the one node 9's demo uses, and `demo/source/solve_source.cpp` reads through it and solves by
    `solve_stepped` (amended by SSC.D204).
29. **That parser, `demo/document`'s (amended by SSC.D204), is held to the development reader's over all 1,071 cases by
    a test**, as it is the one thing the two write twice.
30. **The replay stays as a source of its own for the tests, the viewer and divergence hunting** (SSC.D103), and node
    4's render rows move to it, as a holed solve differs from its record until node 8. Whichever of nodes 7 and 9 lands
    first makes `demo/replay`, and until node 7's move `skeleton_svg` calls `read_replay_scene` (amended by SSC.D204).
31. **The picture check's byte comparison across presets now covers the solver**, since each picture is of a solve made
    on that preset.

### Tiers and waits

32. **Each unit closes as [verification](./verification-decisions.md) 2 to 5 say** (amended by SSC.D208).
33. **The node exits on `gate` and `oracle check`** with the reds exactly the named list and parity at no unexcused
    difference, and completes with `verified_by` naming `skeleton.solve_stages`, `skeleton.single_loop` and every
    suite that 11 splits by feature.
34. **The parts wait as follows, and on nothing else** (SSC.D116):

    | Part | Waits on |
    |---|---|
    | the data | the user's agreement to its size |
    | the solver and its stage tests | node 5's primitives and node 6's boundary stage, each merged and verified |
    | the suites' corpus rows, their known reds among them | (amended by SSC.D228) the solver, never the data, as they need only the committed corpus; the notes naming their rows; and node 9's `demo/document` parser, merged, as its change makes `find_outcome_differences` (SSC.D204, SSC.D211) |
    | the suites' family rows, their known reds among them | the data, the notes naming their rows, and (amended by SSC.D228) node 9's `demo/document` parser, merged, as its change makes `find_outcome_differences` (SSC.D204, SSC.D211) |
    | the parity check | (amended by SSC.D228) node 9's `demo/document` parser, merged, as its change makes `find_outcome_differences` |
    | the demo's move | node 4's drawing slice, merged, and (amended by SSC.D211) node 9's `demo/document` parser, merged |
    | the node's completion | node 1's gate |

35. **The implementing change carries its standing texts**: the issue notes gain their rows' names, the core index the
    new note, node 4's spec the replay's target, and the lead puts `CLAUDE.md`'s parity line to the user (SSC.D118).

## 3. Deferred (explicitly out of scope)

- Faces that tile the outline's area: node 10, whose strips are what upstream measures it with. Until then closed
  faces and the tree stand in.
- Holed parity, the holed exhibits and the sweep's holed cells: node 8.
- Recursion's root-floor exhibits: node 11.
- A cross-platform fuzz of deviating inputs: node 14.

## 4. Retirement

- `demo/source/oracle_source.cpp`, renamed into the replay.
- `skeleton_svg`'s link to the oracle reader (SSC.D108).
- The parity check's `awaiting` count, by node 8.
