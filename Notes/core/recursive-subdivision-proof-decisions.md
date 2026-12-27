---
title: "Recursive Subdivision Proof: Fixed Design Decisions"
type: decision-spec
area: core
status: approved
date: 2026-12-27
part_of: [recursive-subdivision-decisions.md]
depends_on: [offsets-faces-proof-decisions.md]
---

# Recursive Subdivision Proof

This spec narrows node 11's [recursive subdivision](./recursive-subdivision-decisions.md) ("recursion n", with its §5
rulings) to what proves it: the oracle data, its size, the tests, the invariants, the issue note and the parity check's
tree half. It makes measurable the exit "this library's tree invariants hold over the rosters, depth fractions, merge
groups and levels on every supported platform, and a report against upstream's trees is written". **Amended by
SSC.D706: node 11 left the parity milestone. The tests and invariants (decisions 12, 13 and 16 to 20) are the gate; the
oracle data and its size (decisions 1 to 11, 14 and 15) are deferred to when the node is taken up; and the parity
check's tree half (decisions 21 to 25) is a report against upstream's trees, never a gate. Open questions for the
node's restart are listed in §5.** It fixes declarations (§1) and behaviour (§2), without function bodies.
[Offsets and faces proof](./offsets-faces-proof-decisions.md) is "geometry proof n",
[oracle](./oracle-decisions.md) "oracle n", the [single-loop proof](./single-loop-proof-decisions.md) "node 7 proof n",
and the [retirement spec](./reference-retirement-decisions.md) "retirement n".

Upstream is read at `6ae0121`: `recursive-subdivision.test.ts`, `perceptual-floor-option.test.ts`,
`tests/sweep-harness/README.md` and `sweep.ts`, and `docs/notes/cpp-port-handoff.md` §7 with the recursive-subdivision
journals it cites. *(measured)* is a tally read from this repository or upstream's text on 2026-12-23, *(inferred)* a
reading not run, and *(unmeasured)* what was not tried. Nothing was run.

## 1. Type Roster

```text
tests/                     recursion_tests.cpp (add_recursion_tests in suites.h); parity/ gains its tree half
tests/oracle/trees/        index.txt, <suite>/<name>.tree, values/<name>.values, exhibits/<name>.case
tools/oracle/              tree_corpus.mjs, tree_plan.mjs, tree_record.mjs, tree_format.mjs, tree_proof.mjs,
                           oracle_tree.test.mjs; main.mjs gains the `node` mode
tools/oracle_reader/       gains tree_record.h, its reader and its comparison
Scripts/dev.py             `oracle node <case> <tree> <region id> [upstream-root]`, writing build/oracle/node.txt
Notes/core/                ISSUE-root-floor-reconciliation.md; the register holds DIFF-72 (SSC.D577)
CLAUDE.md                  the Commands table's `oracle`, `test` and `render` rows
```

*(amended by SSC.D706)* `tests/recursion_tests.cpp` and the issue note stay in the node. The tree data, the exporter's
files, the reader's tree records, `oracle node` and the parity check's tree half serve the export of upstream's trees
and its report, and are deferred to when the node is taken up, with the declarations and format below.

**`tools/oracle_reader`, in namespace `skeleton_solver_oracle`.** `suite_name`, `case_name`, `deviation_name` and
`read_result` are merged, and `query_digest` and `compute_digest`'s rule are geometry proof §1's.

```cpp
using tree_name = strong_value<struct tree_name_tag, std::string>;         // uniform_d0_6_m2, heterogeneous, ...
enum class region_class { solved, declined, failed };
using head_digest = strong_value<struct head_digest_tag, query_digest>;    // boundary, canonical, drift
using tail_digest = strong_value<struct tail_digest_tag, query_digest>;    // level, provenance, outcome, segments, rings
struct tree_node_line { skeleton_solver::region_id id; region_class outcome{}; head_digest head; tail_digest tail; };
struct tree_record { tree_name tree; std::vector<tree_node_line> nodes; };  // in flatten_region_tree's order
struct tree_entry
{
    suite_name suite; case_name name; tree_name tree;
    std::optional<deviation_name> deviation;
};
[[nodiscard]] read_result<std::vector<tree_entry>> read_tree_index(std::string_view text);
[[nodiscard]] read_result<std::vector<tree_record>> read_tree_case(std::string_view text);
[[nodiscard]] read_result<skeleton_solver::region_node> read_tree_values(std::string_view text);
[[nodiscard]] std::vector<tree_node_line> make_tree_lines(skeleton_solver::region_node const& root);
[[nodiscard]] std::vector<std::string> find_tree_differences(tree_record const& expected,
                                                             std::vector<tree_node_line> const& actual);
```

**The format**, in oracle §1's notation

```text
tests/oracle/trees/index.txt
  skeleton_tree_index 1                then oracle index.txt's upstream, runtime and compiler lines
  trees <count>
  tree <suite> <name> <tree name> <deviation>|-                     *
  end
tests/oracle/trees/<suite>/<name>.tree
  skeleton_tree 1
  tree <tree name> <perceptual floor>|- (<fraction> <group> recurse|leaf recurse|courtyard)+         *
  node <region id> solved|declined|failed <head hex> <tail hex>     * in walk order
  end
tests/oracle/trees/values/<name>.values
  skeleton_tree_values 1
  region <region id> <level> root|segment <i>|residue <i>           *
  boundary <count> (<x> <y>)*          then canonical <count> (<x> <y>)*, drift <number>
  solved | declined <vertices> <area> <bar> | failed <failure class>
  strip, strip_boundary, strip_hole, strip_wall_path                * geometry proof §1's records
  ring <k> <count> (<x> <y>)*                                       *
  end
```

`<failure class>` is `incomplete <diagnostic kinds>`, `refused <kind>`, `merged`, or `geometry <kind>`.
A strip's records carry geometry proof §1's words, `strip_wall_path` among them in place of upstream's frontage
(amended by SSC.D682).

## 2. Decisions / Specification

### Oracle data

*(amended by SSC.D706)* Decisions 1 to 11 are deferred to when the node is taken up, whose spec rules whether upstream's
trees are exported as a report corpus and in which form. Decision 3's levels and floors stay as the trees this library
computes for the invariant rows; its `Form` column and `Trees` counts are the deferred data's.

1. **Node 3's exporter writes and checks the tree data through its two operations** (oracle 52, SSC.D70), under first lines
   of its own and oracle 23 to 31's text rules, with upstream's `subdivideRecursively` computing every expectation (CT.R4).
   The export fails unless: two exports are byte-identical; every line read back equals the live value; and each of
   decisions 5 to 7's proofs holds.
2. **The exporter restates only the level specs and the exhibits' inputs**, through upstream's `uniformLevelSpecs`, and the
   rest is upstream's evaluation.
3. **The trees are these** (recursion §5 question 6, ruled by SSC.D586: `single` alone, all 60):

   | Name | Cases | Levels | Floor | Form | Trees |
   |---|---|---|---|---|---:|
   | `uniform_d<f>_m<g>` | `single`'s 60 | three, `f` in 0.25, 0.6, 1 and `g` in 1 to 4, both streams recursing: upstream's census grid | default | digest | 720 |
   | `heterogeneous` | `single`'s 60 | 0.35 group 3 recurse recurse; 0.7 group 1 leaf recurse; 1 group 2 recurse courtyard: upstream's `HETEROGENEOUS_LEVELS` | default | digest | 60 |
   | `floor_1e_5`, `floor_1e_4` | `single`'s 60 | three, 0.6, group 2 | 1e-5, upstream's explorer floor; and 1e-4, F22's | digest | 120 |
   | `demo_floor_d<f>_m<g>` | `incorrect_ordering_e38_e30_collision` | the uniform grid's 12 cells | 1e-5 | digest | 12 |
   | `streams_<segments>_<residue>_at<n>` | `duck_octagon_passes`, upstream's `STREAM_FIXTURE` | upstream's `combinationLevels` at fraction 0.5: four combinations at positions 0 and 1 | default | values | 8 |
   | `empty_levels`, `long_levels` | `square` | no levels; five levels | default | values | 2 |
   | exhibits | decision 12's four inputs | three, 0.6, group 2 | default | values | 4 |

4. **The levels axis costs no data, because a uniform tree of fewer levels is a pruning of the three-level tree**: a node
   at a level below `k` has the same head and tail bits, since neither digest holds a child.
5. **The export runs the grid's cells again at one and two levels and fails unless that pruning holds** in upstream.
6. **A tree's head digest is over its `boundary`, `canonical` and `drift` lines, and its tail digest over the rest of the
   region's record**, each by geometry proof 4: FNV-1a of 64 bits with every number as its 16 hexadecimal bits and any NaN
   as `7ff8000000000000`. Two digests let a refused region still prove what it was handed (decision 23). The one exception
   is a drift of NaN, which is written as +0 by DIFF-72, and the export counts those. A -0 in any number is counted too, as
   DIFF-70's corpus shows none in a position, and a non-zero count of either goes to the lead.
7. **A failure's class is read from upstream's sentence against an exact list, and the export fails on any other**:
   `Degenerate region` is declined; `Incomplete solve` is `incomplete`, unless its diagnostics hold `self-intersecting`;
   `Subdivision threw` with a `SkeletonInputRefusal` is `refused`, with `requires a solver context` is `merged`, and with
   a strip or projection error is `geometry`. The kinds come from re-running that one solve and the proof requires its
   sentence to be rebuilt exactly. `self-intersecting` under `Incomplete solve` is also `merged`.
8. **The jitless run covers the uniform cells at fraction 0.6 and the values trees alone** (geometry proof 1, SSC.D346), so
   `--jitless` stays a proof and not a wait.
9. **`index.txt` carries the runtime line, so SSC.D528's byte comparison of a Linux export covers `tests/oracle/trees` with
   that one line's exception**, and trees add no new maths function: they reach only the `hypot`, `atan2` and `log2` the
   oracle already depends on, though they are its most sensitive probe of them. Until SSC.D528 has measured agreement,
   this data is exported on Windows and returns by bundle, as that decision says of the rest.
10. **A tree carries a deviation mark only where its root case does.** None of `single` has one today *(measured: the only
    `diff_67` mark is `sort/regular_27`)*. A region whose own sort meets DIFF-67 or DIFF-71 differs by its first bit and goes
    to the lead, who then marks that tree or rules otherwise.
11. **`python Scripts/dev.py oracle node <case> <tree> <region id> [upstream-root]` writes one node's values to `build/`,
    from the pinned runtime and checkout, for a person debugging a difference.** It is in no gate and changes no tracked
    file. By decision 16's walk, the first differing node has had its input proved by its parent's tail digest, so that one
    node's values are what is needed.

### Exhibits

12. **`tests/oracle/trees/exhibits` holds the inputs the corpus lacks**: `near_flat_rectangle`, built here from upstream's
    description of its decision 76, a rectangle of about 175 units whose vertices stand 0.01 off their chords, since upstream
    commits no coordinates (`invisible-vertex-rectangle.ts` says so and stands them clear); and three small roots from
    upstream's tests, of too few vertices, of no area and a sliver. The export fails unless `near_flat_rectangle` drifts above 1e-14 at level 1 in
    upstream, against upstream's
    measured 2.3e-10, so a reconstruction that lost the property stops here (recursion §5 question 5, ruled by SSC.D584).
    *(amended by SSC.D706: that check is the deferred export's; where the four inputs live and what proves the
    reconstruction without it are §5's open questions)*
13. **`ISSUE-root-floor-reconciliation.md` is written by this node, from upstream's `cpp-port-handoff.md` §7, and names these
    rows after `skeleton.recursion.exhibits.`** (SSC.D10, CT.R11, retirement 18, SSC.D584):

    | Row | Asserts, as upstream's acceptance criteria do | Known state |
    |---|---|---|
    | `near_flat_rectangle_drift` | every node's drift under 1e-14 | red *(inferred)* |
    | `seed_15838_drift` | the same, over `single_off_edge_jitter_reflex_l_seed_15838`'s uniform grid, against upstream's 5.17e-7 | red *(inferred)* |
    | `floor_monotone_demo_floor` | no failed node of `demo_floor_*` whose `boundary` solves complete alone at floor 1e-5, the note's first exhibit | *(unmeasured)*: upstream's F55 cured `r0.3.1`, and `r0.1.3` was not re-measured. It is red under the note if it fails on its first run, and stays a green row otherwise |

    The note records the sliver-ratio table, extent ratios to 5e5, as a condition any cure must meet, and the open
    ruling of the drift bound's space, which is why 1e-14 is what a row asserts today. That space is node 14's to rule
    (SSC.D620). Decision 18's invariants hold the other half: no canonical ring under three vertices.

### Size

*(amended by SSC.D706)* Decisions 14 and 15, and SSC.D580's agreement up to 5 MB, are deferred with the data to when the
node is taken up.

14. **The estimate, against 50 MB in `tests/oracle` today** (*measured*, `du`: cases 28 MB, geometry 9.4, numeric 9.4, solve
    1.9, boundary 1.6):

    | Quantity | Figure | Source |
    |---|---|---|
    | Nodes on the uniform grid, the 720 roots among them | 31,693 | the lead's census at the pin (SSC.F160, SSC.D580), so the 32,400 first written here was about 2% high, and the sum does not change |
    | Other digest trees | about 8,600 nodes | 192 trees at the grid's mean of 45 nodes a tree *(inferred)* |
    | One node line | about 60 bytes | `node r0.12.3 solved ` and two 16-digit digests |
    | Node lines in all | about 2.5 MB | 41,000 by 60 |
    | Values trees, the index and the 4 exhibit cases | about 0.9 MB | 14 small trees at 268 bytes a strip *(measured over `geometry/single`: 3.48 MB in 13,012 strips)* |
    | **This spec's data** | **about 3.5 MB** | against 50 MB, 7%; the digests compress poorly, so about 1.5 MB packed *(inferred)* |
    | Values for all 720 trees instead | about 40 MB | about 100,000 strips at 268 to 400 bytes, with each node's boundary |
    | One digest per tree instead | about 50 KB | no place of first difference |

    The size is an estimate, with nothing exported, and is agreed up to 5 MB (SSC.D580). Above that the lead puts it to the
    user before it is committed, as SSC.D186 did for node 7.
15. **An export's added time is about a minute a pass** *(unmeasured)*: upstream's test comment has the clean roster at all
    three level counts running in about a second and a half, F22's slowest tree took 38 ms, and digesting adds a pass over about 30 MB of
    text. Trees at one and
    two levels add about half again; the jitless run is slower by a factor this spec does not know.

### Tests

16. **The suite is `skeleton.recursion`, one named row per case or table entry** (CT.R3), comparing by bits through
    `find_tree_differences`, with no tolerance (oracle 27). `find_tree_differences` walks the recorded lines in order, looks
    up each id, and reports the first differing node, its digest and each id on only one side.
    *(amended by SSC.D706)* The `trees` and `values` rows compare with upstream's data, so they are deferred with it and
    become the report's, never a gate; `prefix` compares this library's own trees at one, two and three levels, and
    `invariants` runs over decision 3's levels and floors computed here:

    | Test | Rows | Asserts |
    |---|---|---|
    | `trees.<case>.<tree>` | the digest trees whose bits are expectations (decision 17) | every node's class and digests |
    | `values.<tree>` | the values trees | every field, by `read_tree_values`, with failure classes |
    | `prefix.<case>` | `single`'s 60, at 0.6 and group 2 | one and two levels prune three: decision 4 |
    | `invariants.<case>.<tree>` | every digest tree | decision 18's list, by the test's own arithmetic (CT.R8, CT.R9) |
    | `exhibits.<row>` | decision 13 | its assertion |
    | `refusals.<row>` | recursion 6, each kind: floors 0, -1, NaN and +infinity, a NaN vertex, 2^20 + 1 vertices, sides of 2^-257 and 2^257 | the kind, under the sanitisers |
    | `stages.<feature>.<row>` | hand-written, calling the private headers (CT.R13) | each worked example of recursion, each clamp at upstream's test values, the screen at `area == bar`, both arms of a clockwise region, a hole on a parent's strip reaching no child, and a failed child's siblings |

17. **A tree's bits are a green test's expectation only where nothing marks them wrong** (oracle 49, geometry proof 10): not
    on the known-defect roster, no note naming the case, and its invariants holding. The parity check compares every tree,
    sound or not. *(amended by SSC.D706: no upstream tree bit is a test's expectation; the report compares them)*
18. **The invariants are upstream's, at every node**, and with recursion 35 and recursion 45's byte-identical pictures
    across presets they are the node's whole evidence in place of tree parity (amended by SSC.D706):
    - the shape: a failed or declined node has no segment, ring or child; a solved one has segments; children match the
      level's spec and `is_last_level`; no node below the last level; a canonical ring no larger than its boundary and at
      least three vertices on a solved node; a declined node its own canonical form with drift exactly +0;
    - no residue at a level of full depth;
    - tiling: segments' areas, each its boundary's less its holes', plus rings' areas, miss the canonical ring's area by
      under 1e-12 relative, all by `fabs` of the shoelace, as `tilingProblems` writes it;
    - at the default floor, drift under 1e-14, as `driftProblems` does, since upstream states that bound at that floor alone
      and drift grows with it;
    - exactness: a node that lost no vertex has `canonical` equal to `boundary` by bits and drift exactly +0;
    - agreement: `canonical` lies within 1e-15 of the region's bounding diagonal of the solved graph's exterior ring, solved
      again at that node's two floors;
    - on the uniform grid, a clean case has no failed or declined node *(as upstream's census pins at zero; the grid's
      declines on the defect roster are accepted behaviour, its decision 96)*;
    - a second call gives the same bits;
    - a child's region is its parent's strip boundary or residue ring, by bits (recursion 29, 35; added by SSC.D706).
19. **The known reds are these rows and decision 13's**, each named in its note. A `invariants.<case>.<tree>` row on the
    known-defect roster may be red only under a note that exists, with the list fixed at the first run and shown to the
    lead, as upstream pins none of those seven beyond its census: tiling and drift on seeds 15838, 55433 and the others are
    *(unmeasured)*.
20. **A failed invariant on a case no note names stops the work and goes to the lead** (node 7 proof 10), with no waiver,
    exclusion or pinned figure.

### The parity check's tree half

*(amended by SSC.D706)* Decisions 21 to 25 describe a report against upstream's trees, never a gate: a difference, an
excusal or an `awaiting` node is a line of it and fails no operation, and it waits on the deferred data. The node's
restart rules its form and where it runs.

21. **The parity check compares every tree of the index by head and tail bits, sound or not**, and prints a second line,
    `trees <compared> equal <n> excused <n> awaiting <n>`, with each differing tree's first node. A difference fails the
    operation, and none of it enters a suite's figure (node 7 proof 25).
22. **One mapping judges the failure classes by DIFF-02**: upstream's `merged` equals `refused self_intersecting`, and every
    other class equals only itself, with diagnostic kinds compared in order and no `detail` (DIFF-12).
23. **A node this library refuses as `outline_touches_itself`, `ambivalent_winding_order`, `outline_without_area` or `extent_out_of_range`, with its head
    bits equal, is excused under DIFF-03, DIFF-66 or DIFF-68, and its subtree is skipped and counted** (recursion §5 question
    1, ruled by SSC.D576), so sibling ids still line up, as a child's id depends on its parent's strips and not on its neighbours' depth. The
    excused nodes are named one by one, and none is expected (amended by SSC.D620).
24. **A node with `multi_ring_step_refused` among its diagnostics, where upstream solved it, with its head bits equal, is
    `awaiting` node 8 until that node lands** (recursion 38, node 7 proof 24), and its subtree is skipped. The count must reach
    zero before this node completes, and node 8's landing retires it.
25. **It runs where the existing check does, on every preset and under its emulator, and the gate proves it on plants**: one
    changed hex digit in a clean tree's tail digest, one in a known-red tree's, a missing node and an extra node each fail
    it.

### The exit

26. **Each unit closes on `verify`, and the node exits on a Linux `verify all`** (SSC.D208, amended by SSC.D617 and
    SSC.D706), with the reds exactly the named list, the report against upstream's trees written, and the viewing of
    recursion 54, and completes with `verified_by: [skeleton.recursion]`.
27. **The time these rows add to `gate` is measured when they first run**, the ARM64 emulator being the long one, and if it
    more than doubles a preset's tests the lead asks the user whether that preset runs `uniform_d0_6_*` alone, as any
    reduction of the exit is theirs (amended by SSC.D620), stated as a rule of the preset and never as a skip
    (foundation 29).

## 3. Deferred (explicitly out of scope)

- The census as a count per fixture: upstream's `CENSUS_SIGNATURES` pins wrong output by number, and decision 18's clean
  rule carries it (amended by SSC.D706).
- `region-boundary-folds.test.ts`, `silhouette-invariance.test.ts` and the sweep harness's per-region measures: their
  questions about folds, jitter and solve quality are node 7's and node 14's, and decision 18's rows hold their trees (amended by SSC.D706).
- The scale and translation behaviour of trees, upstream's `large-coordinate-known-failures.test.ts`: outside the rosters and
  grid, for node 14.
- Trees over sweep cells: "sweep cells" are node 8's and node 10's, and 978 more roots by 12 cells would multiply the data by
  sixteen for conformance the rosters already exercise *(inferred)*.

## 4. Retirement

- The parity check's `awaiting` tree count, by node 8. *(amended by SSC.D706: node 8 is complete, and the count is the
  report's)*

## 5. Open Questions for the Node's Restart

Raised by SSC.D706, where the proof relied on parity for evidence and no invariant above takes its place. None is ruled.

| # | Question |
|---|---|
| 1 | Whether upstream's trees are exported as a report corpus, in decision 3's grid and decision 6's digests or another form, and at what size (SSC.D580 deferred). |
| 2 | Cross-platform agreement of whole trees: upstream's committed digests proved every preset's bits alike; recursion 45's pictures prove them only as far as a picture prints. Whether this library commits its own reviewed tree goldens (scope 49) in their place. |
| 3 | Containment: whether each segment and ring lying within its node's canonical ring joins decision 18, and at what tolerance. |
| 4 | Where decision 12's four exhibit inputs live without the export, and what proves `near_flat_rectangle`'s reconstruction without upstream's run. |
| 5 | How the report reads DIFF-17's unit-space strips, adopted at node 12 before this node is built (recursion §3). |
| 6 | Whether the node cures the root-floor question or only records it, now that it is built after parity (recursion §3). |
