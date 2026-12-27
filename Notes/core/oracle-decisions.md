---
title: "Oracle: Fixed Design Decisions"
type: decision-spec
area: core
status: completed
date: 2026-12-17
part_of: [standalone-solver-roadmap.md]
verified_by: []
---

# Oracle

This spec traverses node 3, Oracle, of the [roadmap](./standalone-solver-roadmap.md), under the
[scope spec](./standalone-solver-scope-decisions.md), cited as "scope n". An exporter here runs the pinned TypeScript
solver and writes what it computed as text that is committed here. C++ then tests against it with neither Node nor
upstream present. The spec fixes the files, the format and the tool's declarations (§1) and their behaviour (§2),
without function bodies. §4 records what was probed.

A statement marked *(measured)* was probed on 2026-12-17 as §4 records, *(inferred)* follows from reading and was not
run, *(interpretation)* is this writer's reading of an approved text, and *(unmeasured)* was not tried. It needs
node 1 only to finish, for the entry script (SSC.D61) that carries the two operations (decision 53).

## 1. Type Roster

**Files**

```text
tools/oracle/                       plain JavaScript modules: no package.json, no node_modules
  main.mjs                          the two operations, reached through the entry script
  pins.mjs                          upstream commit, Node, V8, platforms, compiler version and hash
  upstream_checkout.mjs             the checkout's refusals; reads the pinned blobs
  upstream_modules.mjs              compiles and loads those blobs in memory
  corpus.mjs                        the case list and its names
  solve_record.mjs                  one case solved, recorded and asserted
  format_writer.mjs                 records to text
  format_reader.mjs                 text to records, sharing no code with the writer
  proof.mjs                         the proofs of an export
  oracle.test.mjs                   node:test: each refusal and each proof fires on a plant
tests/oracle/
  index.txt                         provenance, then one line per case
  numbers.txt                       spellings beside their bit patterns
  cases/<suite>/<name>.case         a case's input, options and public result
  cases/<suite>/<name>.trace        a solved case's internal state at each step boundary
```

**`tools/oracle`, exported declarations, in TypeScript's notation**

```ts
// pins.mjs
export const UPSTREAM_COMMIT = '6ae0121522a3c5b3b97389ca10457d404b31f8b6';
export const RUNTIME = {node: '24.6.0', v8: '13.6.233.10-node.24', platforms: ['win32', 'linux'], arch: 'x64'};
export const COMPILER = {
    version: '5.9.3',
    sha256: '3ae902c92cc44dace175c0e69e13a4b0899f6983c6121d76b9ab8dd5795e7675', // of lib/typescript.js
};

// upstream_checkout.mjs
export type CheckoutRefusal = 'not_repository_root' | 'wrong_commit' | 'dirty';
export function checkoutRefusal(root: string, commit: string): CheckoutRefusal | null;
export function readPinnedSources(root: string, commit: string): ReadonlyMap<string, string>;

// upstream_modules.mjs; types not declared here are upstream's
export type ToolchainRefusal = 'runtime' | 'compiler_missing' | 'compiler_version' | 'compiler_hash';
export interface Upstream { core: object; probe: object; fixtures: object; sweep: object } // the four modules' exports
export function toolchainRefusal(root: string): ToolchainRefusal | null;
export function loadUpstream(root: string, sources: ReadonlyMap<string, string>): Upstream;

// corpus.mjs
export type Roster = 'clean' | 'known_defect' | '-';
export interface OracleCase {
    suite: string; name: string; title: string; // title: upstream's own name
    roster: Roster;
    vertices: Vector2[]; options: SolveSkeletonOptions;
}
export function gatherCases(upstream: Upstream): OracleCase[];

// solve_record.mjs
export interface Boundary {
    inputs: number[][]; positions: Vector2[]; maxOffsets: (number | undefined)[]; // unit space
    accepted: boolean[]; wavefront: Wavefront;
}
export interface Refusal { kind: SkeletonInputRefusalKind; loop?: number; index?: number }
export type CaseOutcome = {refusal: Refusal} | {stepped: SteppedSkeletonSolveResult; boundaries: Boundary[]};
export interface CaseRecord { item: OracleCase; outcome: CaseOutcome }
export function recordCase(upstream: Upstream, item: OracleCase): CaseRecord; // throws on what the format cannot say

// format_writer.mjs
export function formatNumber(value: number): string;
export function formatCase(record: CaseRecord): string;
export function formatTrace(record: CaseRecord): string | null; // null: refused
export function formatIndex(cases: readonly OracleCase[]): string;

// format_reader.mjs
export interface ParsedCase {
    vertices: Vector2[]; options: SolveSkeletonOptions;
    outcome: {refusal: Refusal} | {stepped: SteppedSkeletonSolveResult}; // no detail, no context
}
export function parseNumber(token: string): number;
export function parseCase(text: string): ParsedCase;
export function parseTrace(text: string): Boundary[];

// proof.mjs
export function readPinnedDigests(sources: ReadonlyMap<string, string>): ReadonlyMap<string, string>; // 81
export function digestFromText(caseText: string, traceText: string): string;
export function proveExport(upstream: Upstream, sources: ReadonlyMap<string, string>,
                            directory: string): string[]; // failures of decision 40; empty: proved
```

**The entry script's operations**

```text
oracle export [upstream-root]       prove, then replace tests/oracle
oracle check  [upstream-root]       prove, and compare with tests/oracle; writes no tracked file
```

**The format.** One record is one line, its tokens separated by one space. `*` repeats a line, `|` separates
alternatives, `( )` groups them, `[ ]` is optional, `-` is an absent value, and `<ids>` and `<numbers>` are a count
followed by that many values. `interior`, `max_offset`, `culled` and `link` exist for interior edge ids alone.

```text
number   = ECMAScript Number::toString's spelling | -0 | inf | -inf | nan
flag     = 0 | 1

index.txt
  skeleton_index 1
  upstream <commit>
  runtime node <version> v8 <version> <platform> <arch>
  compiler typescript <version> <sha256>
  cases <count>
  case <suite> <name> <authority> <roster> <title to the end of the line>      *
  end
authority = upstream | <decision id>

numbers.txt
  skeleton_numbers 1
  number <number> <16 lower-case hexadecimal digits>                           *
  end

<name>.case
  skeleton_case 1
  loops <count>                                                                loop 0 is the outline
  loop <k> <vertex count>                                                      * per loop, with the two below
  vertex <k> <i> <number> <number>                                             *
  weights <k> <numbers>|-
  option perceptual_floor <number>|-
  option noise_floor <number>|-
  option winding normalise|as_given|-
  outcome refused <refusal_kind> <loop>|- (vertex <i>|edge <i>|-)               then end
  outcome solved                                                               then the rest
  complete <flag>
  normalisation <centre x> <centre y> <to_unit> <from_unit> <degenerate flag>
  vertex_to_node <k> <ids, a removed vertex as ->                              * per loop, with the two below
  edge_to_edge <k> <ids>
  reversed <k> <flag>
  diagnostics <count>
  diagnostic <i> <diagnostic_kind> [<causality_oracle> (edge|node) <id> <number>] *
  exterior_nodes <count>
  exterior_weights <numbers>
  loop_table <count>
  loop_span <k> <start> <count>                                                *
  snapshots <count> <first failed snapshot>|-
  snapshot <s> <node count> <edge count>                                       * followed by its changed records
  node <id> <x> <y>                                                            *
  in <id> <ids>                                                                *
  out <id> <ids>                                                               *
  edge <id> <source> <basis x> <basis y>                                       *
  target <id> <node>|-                                                         *
  interior <id> <clockwise parent> <widdershins parent> <length>               *
  max_offset <id> <number>|-                                                   *
  culled <id> <flag>                                                           *
  end

<name>.trace                                                                   positions and offsets in unit space
  skeleton_trace 1
  boundaries <count>
  exterior <count>                                                              the exterior edges, whose ids come first
  boundary <s> <node count> <edge count> <accepted count>                      * followed by the lines below
  inputs <count>
  input <i> <interior edge ids>                                                *
  position <id> <x> <y>                                                        * changed
  max_offset <id> <number>|-                                                   * changed
  accepted <id> <flag>                                                         * changed
  link <id> <clockwise neighbour>|- <widdershins neighbour>|-                  * changed
  end
```

## 2. Decisions / Specification

### Upstream and provenance

1. **The exporter refuses an upstream that is not the root of a checkout at the pinned commit**, by
   `not_repository_root` or `wrong_commit`, before it loads anything.
2. **Clean means that `git status` lists nothing but untracked paths under the root's `Saved/`**: a staged or unstaged
   change anywhere, or any other untracked path, a nested `Saved/` included, is refused as `dirty`. Upstream tracks
   nothing under `Saved/` and held 1,040 untracked paths there and none elsewhere *(measured)*, so those notes neither
   block an export nor are touched (SSC.D63).
3. **The code that runs is the commit's blobs, read from Git's object database into memory**, with replace refs off, so
   ignored builds, line-ending conversion and the working tree cannot reach the result *(inferred)*.
4. **Nothing is written into upstream**: Git runs with optional locks and the file-system monitor off and inherited
   `GIT_*` cleared, no package script, Jest or bundler runs, Node's options and compile cache are cleared, and upstream's
   modules get empty modules for `node:fs` and `node:crypto`, under which the export was byte-identical *(measured)*.
5. **`HEAD` and the status bytes are compared before and after each operation**, and a difference fails it.
6. **The toolchain is an exact pin**: Node, V8 and architecture as `RUNTIME` says, on one of its platforms, Windows or
   the Linux workspace, and a TypeScript that loads as one file, held to `COMPILER`'s version and hash. Node's own type
   transform cannot load upstream, which imports types without `import type` *(measured)*. TypeScript 5.9.3
   (Apache-2.0), used by path and hash, is a development-only dependency of regenerating the oracle and of nothing else
   (SSC.D72).
   - On Windows nothing is installed: the host's Node runs on the checkout as given, with upstream's already installed
     TypeScript, which is never copied here.
   - On the Linux workspace `provision` installs Node 24.6.0, npm's repack of the nodejs.org release, and TypeScript
     5.9.3 from npm outside the repository, by [`oracle_runtime.lock`](../../Scripts/oracle_runtime.lock), and `dev.py
     oracle` hashes `node/bin/node` against that lock again before each run (SSC.D633, SSC.D650). The exporter reads a
     clone of the checkout at the pin under `build/`, with that TypeScript where upstream installs its own, and writes
     nothing into the checkout or its repository (SSC.D634).
   - The index's runtime line names the platform the export ran on. An export on the Linux workspace equalled
     `tests/oracle` in all 4,051 files but for that line *(measured, SSC.F203)*.
7. **TypeScript transpiles each module in memory under upstream's own compiler options, to CommonJS**, and a specifier
   outside the pinned blobs is an error, except the two empty modules and `loglevel`, which becomes a silent module. The
   output equalled that of esbuild with the real `loglevel` byte for byte *(measured)*.
8. **The index carries the provenance of every case** (CT.R5): commit, runtime, compiler and, per case, its authority.
   A case file holds no commit, so moving the pin changes only the cases whose content moved, and the index.

### Corpus

9. **A case is one public solve of one named input with its options**, and this node's corpus is the 1,071 that
   upstream's rosters and root sweep cells define *(measured)*:

   | Suite | Source | Cases | Refused | Bytes of `.case` and `.trace` |
   |---|---|--:|--:|--:|
   | `single` | `FULL_CORPUS`: 53 clean, 7 known defect | 60 | 0 | 622,957 |
   | `weighted` | `WEIGHTED_TEST_POLYGONS` | 12 | 2 | 43,232 |
   | `holed` | `HOLED_TEST_POLYGONS` | 21 | 0 | 188,383 |
   | `sweep_corpus` | `allCells` | 120 | 0 | 1,201,464 |
   | `sweep_fine` | `allCells` | 92 | 0 | 2,901,693 |
   | `sweep_offedge` | `allCells` | 160 | 0 | 6,869,174 |
   | `sweep_alongedge` | `allCells` | 160 | 0 | 6,949,711 |
   | `sweep_ladder` | `allCells` | 48 | 0 | 1,417,082 |
   | `sweep_regular` | `allCells` | 62 | 0 | 1,097,655 |
   | `sweep_holed` | `holedCells` | 336 | 0 | 3,246,215 |
   | all, with the index and `numbers.txt` | | 1,071 | 2 | 24,639,043 |

10. **"Sweep cells" means the 978 root cells**, and not the harness's 31,693 recursion regions, which are node 11's
    *(interpretation)*.
11. **Every case is committed whole** (SSC.D73), because scope 33 needs it here: 24.6 MB in the working tree and
    5.5 MB packed *(measured)*.
12. **Inputs are recorded as upstream's modules evaluated them and never regenerated here**, because some are built with
    `sin`, `cos`, `hypot` and a random stream.
13. **An omitted option or weight array is written `-` and a given one as given**, even at the default's value, so a
    consumer makes the same call.
14. **The public result is `solveSkeletonStepped`'s**, and the export fails unless `solveSkeleton` gives the same graph,
    diagnostics, completeness, normalisation and maps, the last snapshot equals the final graph, `result.weights`
    equals the graph's, and neither the input nor the options were mutated. Each held for all 1,069 solved cases
    *(measured)*.
15. **A case file holds every field of scope §1's `solve_result` and `stepped_solve_result`, and every field of
    `input_refusal`, but `detail`**, which is no contract (scope 20).
16. **Enumerators are spelled as scope §1's**, upstream's hyphens becoming underscores.
17. **A refusal is captured by kind, loop and index**. An index is an edge for `weight_not_finite_positive` and a vertex
    for `non_finite_vertex` and `weight_change_without_corner` *(interpretation of scope §1, after upstream's
    messages)*, and an index on any other kind fails the export.
18. **A causality diagnostic names a node for `clearance` and an edge for the other three oracles**, with its
    magnitude's bits.
19. **What the format cannot say fails the export by case name and is never skipped**: a throw that is not an input
    refusal, an unknown option, a self-intersecting solve's merged result, ids that are not indices, or an explicitly
    empty holes array. None of the 1,071 does any of these *(measured)*.
20. **A trace holds the state that later stage tests compare at each boundary, in unit space**: the inputs still to
    run, positions, offset bounds, acceptance and wavefront links. It comes from upstream's existing probe. It stays in
    unit space because carrying it to the caller's coordinates rounds it far from the origin *(inferred)*.
21. **The trace is separate from the case file**, because the case file is the public contract that becomes a golden
    and the trace is upstream's internals, which this library may re-architect after parity.
22. **The exporter records and does not judge**: `roster` repeats upstream's enrolment for `single` and is `-`
    elsewhere, and it excuses nothing. Which records are expectations of a green test is decision 49.

### Format

23. **The files are line-oriented text that needs only the standard library to read**: no JSON, no quoting and no
    escape. All are ASCII but the titles in the index, which are UTF-8 and run to the end of their line.
24. **A number's spelling is ECMAScript's shortest round trip, with `-0` for negative zero**, because `String` loses
    that sign and 3,644 of the corpus's 583,431 doubles have it *(measured)*. Infinities are ordinary values, present in
    `max_offset` in 144 case records *(measured)*. `nan` stands for any NaN, payloads being no contract.
25. **C++ reads a number by `std::from_chars` over the whole token and a failure is an error**, so locale plays no part.
    Every corpus double read with the same bits under MSVC and VS clang *(measured)*; libstdc++ and ARM64 are
    *(unmeasured)*.
26. **`numbers.txt` lets every reader prove itself on its own platform**, each number compared by bits and NaN by being
    NaN. It holds 39: NaN, then these 19 as positive values, then the same 19 negated:
    - zero, the least and greatest subnormal, the least and greatest normal, and infinity;
    - `0.1`, `1/3`, `0.5 + 2^-53`, `1`, `1 + 2^-52`, `2^53`, `2^53 + 2`;
    - `1e-7`, `1e-6`, `1e21`, `999999999999999900000`, `1e23`, `9e-322`.
27. **Comparison is by bits** (scope 19), and the spelling is never compared.
28. **A block holds each record that is new or differs from the previous block**, keyed by kind and id, so a reader
    applies a block to the state before it and has the whole state. Counts bound the live ids, and an id beyond them is
    forgotten. Whole snapshots would have been 2,719,455 node and edge records *(measured)*.
29. **Records have one order**: that of §1's grammar, then ascending id, so equal results give equal bytes.
30. **Files are written as LF with a final newline, and a reader also accepts CRLF**. The repository's existing
    `* text=auto eol=lf` restored every file byte for byte under `core.autocrlf=true` and stored a CRLF copy as the same
    blob *(measured)*, so no attribute is added.
31. **A reader refuses an unknown record or format number, a missing or surplus value and a file without `end`**, so a
    cut or hand-edited file cannot pass as a shorter case.
32. **A change of the grammar raises the number on the first line**, and a later node's other kind of data gets a first
    line of its own rather than new records in these files.

### Names

33. **A case's name is upstream's name mechanically lowered**: `′` becomes `_prime`, ASCII letters fall to lower case,
    each run of other characters becomes `_`, and outer `_` are trimmed. Another non-ASCII character fails the export, and so
    does a control character, which would break the index line that the title ends.
34. **A case's id is `<suite>_<name>`**, in `[a-z0-9_]`, and the export fails on a collision. All 1,071 are distinct,
    the longest 82 characters and the longest path under `tests/oracle` 93 *(measured)*.
35. **A test over cases has one GoogleTest row per case, named `skeleton.<test suite>.<feature>.<id>`** (SSC.D56), the
    test suite and feature being the consuming node's, so a known red is one manifest line and one name.
36. **A suite states where an input came from and never whether it is defective**, so a cure renames no test. An input
    that recurs under two names stays two cases: 1,033 inputs are distinct *(measured)*.
37. **The index is the one list of cases, in upstream's roster and cell order**: a consumer registers from it and never
    scans the directory.

### Operations and proof

38. **The operations belong to the entry script** (SSC.D61), which takes at most the upstream root, by default the
    sibling directory `procedural-geometry-ideas`. No caller gives a tool path, flag or environment.
39. **Neither a build, a test nor the gate runs the exporter or needs Node** (scope 33). `oracle check` is run at this
    node's exit, at a change of the pin, the exporter or `tests/oracle`, and at parity.
40. **Both operations prove a fresh export in a scratch directory under this repository's ignored `Saved/`**, and fail
    unless every one of these holds:
    - two exports in fresh processes, the second in reverse case order, are byte-identical;
    - every snapshot and boundary rebuilt from the text equals the live solve's, bit for bit;
    - every number's text gives back the bits it was written from;
    - the digest rebuilt from the text alone, by upstream's layout, matches each of the 81 pins, which are read from
      the pinned blob of upstream's digest test and never copied, and exactly 60 and 21 are found;
    - the index and the files name each other exactly;
    - the index holds decision 9's count for each suite and 1,071 in all, held by the proof apart from the case list
      (SSC.D106).
41. **`oracle export` replaces `tests/oracle` only after the proof**, removing what the index no longer names.
    `oracle check` fails on any byte, missing file or surplus file against the committed tree, except that it sets
    aside each index's runtime line, the one line that names the platform (SSC.D634).
42. **Each detector is proved on a plant in temporary copies before either operation reports success**: each checkout
    and toolchain refusal, a changed node coordinate against each pin, a flipped zero, a dropped record, a missing and a
    surplus file.
43. **A recorded result is changed only by `oracle export` until parity** (CT.R4), and a move of the pin is a commit of
    its own with the regenerated files (scope 4).
44. **The node completes with `verified_by: []` and the output of `oracle check` in its merge commit**, because its
    proof needs Node and upstream and so is no test under `tests/` *(interpretation of the schema)*.

### At parity

45. **A case becomes a golden when its index authority changes from `upstream` to the decision that reviewed it**
    (scope 49), which changes no case file and no format. A changed golden takes the id of the decision that changed
    it.
46. **The format is writable by this library**: `std::to_chars` digits laid out by ECMAScript's rule reproduced every
    corpus spelling and 1,023,740 others *(measured)*, so a re-recorded golden differs only where a value differs.
47. **The exporter never overwrites a golden**: `oracle export` refuses while any authority is not `upstream`, and
    `oracle check` then reports such a case's difference without failing on it (scope 50).
48. **Traces never become goldens**. Node 12 rules whether they stay as part of the report or are deleted, and either
    leaves the case files as they are.

### Expectations and consumers

49. **Where upstream's answer is wrong, the test asserts the correct result and stays red** (SSC.D76): scope 19 and 25
    reproduce a defect bit for bit, while scope 34 and CT.R11 forbid pinning wrong output. **A case is a green test's
    expectation only where nothing marks it wrong**: no known-defect roster, no issue note and no failed invariant
    (SSC.D77). The one exception is a defect refused by name, whose test is green on the refusal while its note stays
    open (CT.R11).
50. **A separate parity check fails if the library's bits differ from upstream's** (SSC.D76), and it compares every
    oracle case, sound or not (SSC.D77). It is never counted as a passing test and stops gating at the parity milestone
    (scope 50). The first node that has C++ results to compare builds it, and it runs in the gate beside the tests,
    reported apart from their figures. Covering every case means that nothing has to classify a case before its bits are
    held, and a wrong answer that upstream does not signal is held too.
51. **The C++ reader is one development-only library under `tools/`, standard library only** (SSC.D70, scope 44, 45),
    which the tests and the demo may both use and `solver/` never does. Node 4's spec declares it.
52. **Each consuming node's spec adds its data through this exporter**, under a first line of its own (decision 32).
    Nodes 5 and 6 settle theirs in their specs, as their exits need it (SSC.D70).

    | Node | What it needs | In this corpus *(measured)* |
    |---|---|---|
    | 5 | vectors for arithmetic, `hypot`, the exponent, the sort, and scope 24's threshold table (SSC.F5, SSC.F16, SSC.F20) | none |
    | 6 | every refusal kind and boundary result | 2 refused cases, of 1 of the 8 refusal kinds ported from upstream; no reversed loop and no `as_given` |
    | 7, 8 | every diagnostic and named refusal | 9 of 13 diagnostic kinds; never `winding_normalised`, `simultaneous_across_rings`, `holed_equal_time_violation` or `holed_time_order_violation` |
    | 10 | offset, ring and strip values | none |
    | 11 | trees over fractions, groups and levels, thousands of regions per fraction (SSC.F22) | none |
    | any | eight exported fixture rings that upstream enrols in no roster | none |

53. **`tools/oracle` is built and proved through `main.mjs` before the entry script exists, and the node does not
    complete until the two operations are the entry script's** (SSC.D96, decision 38).

## 3. Deferred (explicitly out of scope)

- Primitive vectors, boundary probes, offsets, strips and recursion trees: the roadmap's node 3 lists none
  (decision 52).
- The C++ reader: node 3 lists no C++, and node 4's spec declares it (decision 51).
- Detail and refusal texts: no contract (scope 20).
- Position error budgets and the collision memo: the first is unported (scope 10) *(interpretation)* and the second is
  a cache.
- The flat-ring and third-front firing counts of upstream's probe: node 8 asks for them if its tests need them.
- Parcels: never held to upstream's bits (scope 51).
- Export on another runtime or architecture, or on a platform other than Windows and Linux: the pin refuses it, and
  only Windows x64 and the Linux workspace's x64 were measured (decision 6).

## 4. What was probed

The probes ran on Windows x64 with Node 24.6.0, reading upstream at the pin, and wrote only to a scratch directory.

- **Reproduction:** the 81 pins matched from the text alone, and a planted coordinate change broke each of the 81.
- **Determinism:** two processes, a reversed order and a second transpiler gave byte-identical exports.
- **Completeness:** all 14,673 snapshots and 14,673 boundaries rebuilt from the text equal to the live ones.
- **Numbers:** MSVC 19.44 and VS clang 19.1.5 read and re-spelt 583,431 corpus doubles and 1,023,740 others with no
  difference.
- **Size:** one export took about 45 s and gave 2,142 files. Bit patterns instead of decimals would have been about 3%
  larger and unreadable.
- **Refusals:** on a scratch clone each case of decisions 1 and 2 was planted and gave its stated outcome.
- **Deviations:** no outline of the 1,069 solved cases meets scope 21's self-intersection, self-touch or no-area rules,
  asked through upstream's hole rule *(interpretation of those rules)*.
- **Reading cost:** reading and tokenising all 2,140 case and trace files took 1 to 3 s under VS clang and 12 to 35 s
  under MSVC, on a loaded machine and trying every token as a number, which bears on node 1's 300 s limit for a suite.
- **Trouble in the corpus:** beside the 7 enrolled defects, 99 sweep cells signal trouble: 37 incomplete, 57 complete
  with a causality violation and 5 with only an unculled self-loop. Wrong answers that upstream does not signal are not
  counted.
- **Absences:** each "none" or "never" of decision 52 is a tally over the 1,071 exported records or, for kinds of value, the
  format's record list. The eight unrostered rings are those of the 69 point arrays exported by upstream's fixture
  package that equal no ring of the corpus by value. `git ls-files Saved` upstream printed nothing.
- **Upstream:** `HEAD`, the status bytes and the size, mode and modification time of all 78,913 paths in it, taken
  before the probes and again after, were identical.
- **Not run:** GCC, libstdc++, Linux, ARM64, another Node, the toolchain refusals, the entry script and the exporter as
  specified; the probes were prototypes of it. The C++ probe read tokens and numbers alone: a C++ parser of whole
  records was not written, and whole records were rebuilt by a separate JavaScript reader.
