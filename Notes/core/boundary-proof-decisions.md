---
title: "Boundary Proof: Fixed Design Decisions"
type: decision-spec
area: core
status: completed
date: 2026-12-18
part_of: [boundary-decisions.md]
verified_by: [skeleton.boundary]
---

# Boundary Proof

This component of node 6's [boundary](./boundary-decisions.md) spec ("node 6 n") fixes what makes the node's exit,
"every refusal kind and every boundary result matches the oracle", measurable: the oracle data, the tests, the tiers and
the order of work. It keeps decisions 53 to 65 under the numbers they had in the boundary spec, so "node 6 n" names one
decision in one of the two files. It fixes declarations (§1) and behaviour (§2), without function bodies.
[Headless demo](./headless-demo-decisions.md) is "node 4 n", [numeric foundation](./numeric-foundation-decisions.md)
"node 5 n", the [oracle](./oracle-decisions.md) "oracle n", [foundation](./foundation-decisions.md) "foundation n", the
[scope spec](./standalone-solver-scope-decisions.md) "scope n", and `DIFF-nn` a row of the
[retirement spec](./reference-retirement-decisions.md) or [register](./difference-register.md). Upstream is read at
`206b78d9c5604c3f42eea67ad9ea30da7d26be00`, under `packages/core/src/straight-skeleton`. *(unmeasured)* marks what was
not tried.

**The self-contact check that this completed spec describes is not built** (SSC.D629): where it states that check's rule
or the refusals it narrows, it states the approved rule and not the code, which refuses any contact as
`outline_touches_itself`.

## 1. Type Roster

```text
tests/                            boundary_tests.cpp (add_boundary_tests in suites.h)
tests/oracle/boundary/            index.txt, <family>/<name>.boundary
tools/oracle_reader/              gains the reader of tests/oracle/boundary (node 4 14)
tools/oracle/                     boundary_corpus.mjs, boundary_record.mjs, boundary_format.mjs
```

**`tools/oracle_reader`, in namespace `skeleton_solver_oracle`.** Public types are returned and never copied (node 4
14); `case_input` and `case_name` are node 4's.

```cpp
using family_name = strong_value<struct family_name_tag, std::string>;
enum class outline_predicate { crossing, degenerate, zero_perimeter, contact };      // in this order
struct blocking_entry { skeleton_solver::diagnostic_kind kind{}; bool blocking{}; };
struct corpus_outline_entry { std::string case_id; std::vector<outline_predicate> holding; };
struct boundary_case_entry { family_name family; case_name name; };
struct boundary_index { std::vector<blocking_entry> blocking; std::vector<corpus_outline_entry> corpus_outlines;
                        std::vector<boundary_case_entry> cases; };
struct boundary_result { skeleton_solver::normalisation normalisation; std::vector<skeleton_solver::loop> loops;
                         std::vector<skeleton_solver::loop_map> loop_maps;
                         std::vector<skeleton_solver::vector2> unit_vertices; std::vector<double> weights;
                         std::vector<skeleton_solver::diagnostic_kind> diagnostics;
                         std::vector<outline_predicate> outline; };                 // outline: single loop only
struct boundary_record { case_input input; std::variant<boundary_result, skeleton_solver::input_refusal> outcome;
                         std::optional<skeleton_solver::canonicalise_outcome> for_solve; };  // single loop only
[[nodiscard]] read_result<boundary_index> read_boundary_index(std::string_view text);
[[nodiscard]] read_result<boundary_record> read_boundary_case(std::string_view text);
[[nodiscard]] std::string make_boundary_case_path(boundary_case_entry const& entry); // relative to tests/oracle
```

**`tools/oracle`, in TypeScript's notation**

```ts
// was: no boundary, the exports of boundary-stage, skeleton-loops, polygon-decomposition, planar-geometry,
// canonicalisation and diagnostic-kinds
export interface Upstream { core: object; probe: object; fixtures: object; sweep: object; numeric: object; boundary: object }
export interface BoundaryCase { family: string; name: string; vertices: Vector2[]; options: SolveSkeletonOptions }
export function gatherBoundaryCases(upstream: Upstream): BoundaryCase[];                // boundary_corpus.mjs
export function recordBoundaryCase(upstream: Upstream, item: BoundaryCase): BoundaryRecord; // boundary_record.mjs
export function formatBoundaryCase(record: BoundaryRecord): string;                     // boundary_format.mjs
export function formatBoundaryIndex(upstream: Upstream, cases: readonly BoundaryCase[]): string;
export function parseBoundaryCase(text: string): BoundaryRecord;                        // shares no code with format
```

```text
tests/oracle/boundary/index.txt              in oracle §1's notation
  skeleton_boundary_index 1                  then oracle index.txt's upstream, runtime and compiler lines
  blocking <diagnostic_kind> <flag>          * all 13 of scope §1, in its order
  corpus_outline <suite> <name> <count> (crossing|degenerate|zero_perimeter|contact)*   * only where count > 0
  cases <count>
  case <family> <name>                       *
  end
tests/oracle/boundary/<family>/<name>.boundary
  skeleton_boundary 1
  loops ... option winding ...               a case file's input records, as oracle §1
  outcome refused <refusal_kind> <loop>|- (vertex <i>|edge <i>|-)
  outcome prepared                           then, as a case file spells them:
  normalisation ...  loop_table ...  loop_span ...  vertex_to_node ...  edge_to_edge ...  reversed ...
  unit_vertex <id> <x> <y>                   * in exterior id order
  exterior_weights <numbers>
  diagnostics <count>, then diagnostic <i> <diagnostic_kind>                  *
  outline <count> (crossing|degenerate|zero_perimeter|contact)*                single loop only
  for_solve refused <refusal_kind> <loop>|- (vertex <i>|edge <i>|-)           single loop only, or the three below
  for_solve solved <vertex count> <removed> <max deviation> <pinned> <pinned under floor>
  for_solve_vertex <i> <x> <y>               *
  for_solve_remap <ids, a removed vertex as ->
  end
```

## 2. Decisions / Specification

### Oracle data

53. **Node 3's exporter writes and checks the boundary data through its two operations** (oracle 52, SSC.D70), under
    first lines of its own (oracle 32), with oracle 23 to 31's text rules. Export removes what the boundary index no
    longer names, and the reader refuses what oracle 31 and node 4 9 refuse.
54. **Upstream computes every expectation** (CT.R4): `prepareBoundary`, `canonicaliseForSolve`, `findFirstCrossing`,
    `isDegenerateHole`, `ringPerimeter`, `findLoopConflict` and `isBlockingDiagnosticKind`. The exporter restates only
    `solveSkeletonObserved`'s three defaults, which decision 56 proves against the solve, and node 6 44's refusal, and
    it implements the library's own `contact_open` and `contact_ambivalent` words (the
    [self-contact check](./self-contact-check-decisions.md), decision 34), which upstream has no predicate for.
55. **The families supply what the corpus lacks** (oracle 52: one refusal kind of eight, no reversed loop, no
    `as_given`), from integers and upstream's own constants:

    | Family | Contents |
    |---|---|
    | `vertex_checks` | 0, 1 and 2 vertices; NaN and both infinities in x and in y at the first, a middle and the last vertex; each on the outline and on a second hole; a short count before a non-finite vertex |
    | `weight_door` | short and long counts per loop; a hole's count after the outline's 0; 0, -0, -1, NaN and both infinities on outline and hole; the ratio at the bound and one ulp either side, across loops, at three floors; a turn sine at the bar and one ulp either side, at a hole's vertex 0; caller weights that differ but divide equal |
    | `winding` | an outline and up to two holes, each wound either way, weighted and not, under both policies; a single loop wound widdershins under `as_given`; a degenerate hole wound clockwise under `as_given` |
    | `loop_conflicts` | each of the six kinds, its first loop the outline and a later hole, after removals and after reversal |
    | `canonicalisation` | collinear samples, a staircase above the floor as a run, pins under weights, a ring held at three, equal deviations, noise floors 0 and above and below the perceptual floor |
    | `normalisation` | sides at 2^-1022 and 2^1022 and the next doubles out (2^1022 and the next double out are prepared), node 5's thresholds either side, ±0 coordinates, a 1e15 translation, an extent on one axis |
    | `extent` | the issue's three squares, each refused as `extent_out_of_range`; a square of side 2^1022 that is prepared, and the two sides either side of the first that sets `degenerate_extent`, about 2^1022.5 because the exponent is the rounded log, the lower prepared and the higher refused; a zero side, left to DIFF-66; an extent refusal beside a holed input's crossing, where the crossing is the refusal; a holed input of half side 4.4e307 with no conflict, refused. Amended by SSC.D613, unbuilt: 2^-256 and 2^256 are prepared and the next doubles outside refused, for one loop and for holes, so the rows prepared beyond them become refusals under DIFF-68 |
    | `options` | perceptual floors 0, -1, NaN, infinity, 1e-300 and 0.5; noise floors -1, NaN and infinity |
    | `outline_rules` | a figure eight, a pinch, near contact one ulp either side of the floor, a zero-area triangle, three and four coincident points |
    | `roster_reversed` | the 93 roster cases with every loop reversed under `normalise`, and the 21 holed ones again under `as_given` |

56. **The export fails unless the data proves itself**: every upstream kind of node 6 6 but the two that node 6 7
    and DIFF-10 retire is refused, with each loop and index form that the kind admits; every conflict kind fires, by
    `findLoopConflict` observed on the case; an outline and a hole are reversed; a pinned vertex survives where it would
    have been removed; `degenerate_extent` is set, and `extent_out_of_range` is the kind of each `extent` row that sets it; every refusal equals what `solveSkeleton` throws; and every prepared
    case's normalisation, maps and weights equal `solveSkeleton`'s where it returns maps.
57. **The index lists each corpus case whose prepared outline meets an outline predicate**, so a corpus row that a
    deviation changes is named for it, and holds upstream's classification of the 13 kinds.
58. **About 2 MB is committed** *(unmeasured)*, by an estimate of 900 cases of under 2 KB and the reversed rosters; if
    the export exceeds 4 MB the lead puts its size to the user before it is committed, as SSC.D113 did for node 5.

### Tests and tiers

59. **The suite is `skeleton.boundary`**, with one row per case or table entry (CT.R3), comparing by bits, a refusal by
    kind, loop and index alone:

    | Test | Rows | Asserts |
    |---|---|---|
    | `corpus.<id>` | the 1,071 cases | the refusal, or the case's normalisation, loop table, maps, exterior weights and hole count, `denormalise_position` of each unit vertex against the exterior node of that id, and the boundary's diagnostics as the case's leading ones, with neither kind later |
    | `oracle.<id>` | the boundary cases no deviation touches | the whole record, unit vertices included |
    | `diff_02.<id>`, `diff_03.<id>`, `diff_04.<id>`, `diff_66.<id>`, `diff_68.<id>` | the cases, corpus ones included, that the record's options or outline predicates place under that row | the deviation's refusal with node 6 8's places |
    | `for_solve.<id>` | the single-loop boundary cases | `canonicalise_for_solve` against the record |
    | `blocking.<kind>` | 13 | `is_blocking` against the index |
    | `diff_05.*`, `diff_06.*`, `conversions.*` | hand-written | a loop count, a vertex sum and `canonicalise_for_solve`'s vertices each one over the bound and at it; each non-default rounding mode and flush mode inside `fp_environment_scope` (foundation 13); the six conversions on power-of-two scales, whose results are exact |

60. **Every row that prepares asserts node 6 35's invariants and an identical second preparation** (CT.R8, CT.R9).
61. **The extreme-extent issue's test is this node's at the boundary** (node 5 34): node 6 44's refusal turns it
    green on all three squares, and the issue is deleted in the commit of the fix that turns it green, with no name in
    the known-red list.
62. **Tests call `prepare_boundary` through its private header** (foundation 13): node 7's solve calls it (CT.R13).
63. **Each unit closes as [verification](./verification-decisions.md) 2 to 5 say** (amended by SSC.D208). The node
    exits on `gate` and `oracle check`, and completes with `verified_by: [skeleton.boundary]`.

### Order of work

64. **The node runs in three units, in this order**: the exporter's families, index and proof with the committed data;
    then the public headers, the changelog line and the boundary reader; then the C++ stage, helpers and suite, built
    loop by loop in node 6 10's order, the normalisation and canonicalisation first.
65. **The units wait as follows, and on nothing else** (SSC.D116):

    | Unit | Waits on |
    |---|---|
    | the exporter's families and data | node 5's vector exporter, merged |
    | the public headers and the reader | node 1's unit 2's first verified loop (SSC.D158) and node 4's first slice, merged, and node 4's change of node 6 2 |
    | the C++ stage and suite | node 5's primitives, merged and verified |
    | the node's completion | node 1's gate |

## 3. Deferred (explicitly out of scope)

- None beyond node 6 §3.

## 4. Retirement

- None.
