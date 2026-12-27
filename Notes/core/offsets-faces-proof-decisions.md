---
title: "Offsets and Faces Proof: Fixed Design Decisions"
type: decision-spec
area: core
status: approved
date: 2026-12-27
part_of: [offsets-faces-decisions.md]
---

# Offsets and Faces Proof

This spec narrows node 10's [offsets and faces](./offsets-faces-decisions.md) ("geometry n") to what proves it: the
oracle data, the `atan2` vectors, the tests, the invariants and the known reds that make the exit measurable, "the
layer's invariants hold over the corpus, and its values match upstream bit for bit, as recursion needs". It fixes
declarations (§1) and behaviour (§2), without function bodies. [Oracle](./oracle-decisions.md) is "oracle n",
[numeric foundation](./numeric-foundation-decisions.md) "node 5 n", [headless demo](./headless-demo-decisions.md) "node
4 n", the [single-loop proof](./single-loop-proof-decisions.md) "node 7 proof n", and the
[retirement spec](./reference-retirement-decisions.md) "retirement n".

Upstream is read at `206b78d9c5604c3f42eea67ad9ea30da7d26be00`: the tests `strip-tiling.test.ts`,
`offset-projection.test.ts`, `offset-event-boundary-regression.test.ts`, `recursive-subdivision.test.ts` and
`wavefront-measurement-helpers.ts`. *(measured)* is a tally read from the committed oracle by text search on
2026-12-19, *(inferred)* a reading not run, and *(unmeasured)* what was not tried. The corpus holds 1,031 complete
cases and 38 incomplete ones *(measured)*: 59 complete of `single`, 10 of `weighted`, 21 of `holed`, and 941 of the
978 sweep cells.

## 1. Type Roster

```text
tests/                            geometry_tests.cpp (add_geometry_tests in suites.h)
tests/oracle/geometry/            index.txt, <suite>/<name>.geometry, exhibits/<name>.case
tests/oracle/numeric/             direction_angle/<group>.vectors, through node 5's exporter
tools/oracle/                     geometry_corpus.mjs, geometry_record.mjs, geometry_format.mjs, geometry_proof.mjs,
                                  oracle_geometry.test.mjs; the numeric exporter gains direction_angle
tools/oracle_reader/              gains the geometry reader, the digest and the comparison
```

**`tools/oracle_reader`, in namespace `skeleton_solver_oracle`.** `suite_name`, `case_name` and `read_result` are node
4's.

```cpp
enum class geometry_form { values, digest };
struct geometry_entry { suite_name suite; case_name name; geometry_form form{}; };
struct geometry_index { std::vector<double> fractions; std::vector<geometry_entry> cases; };
using query_digest = strong_value<struct query_digest_tag, std::uint64_t>;
template <typename Value>
using query_answer = std::variant<Value, query_digest, skeleton_solver::geometry_error_kind>;
enum class strip_policy { plain, merge_group, min_edge_length };  // mitre and corner_* withdrawn (SSC.D645)
struct strip_query_options { strip_policy policy{}; std::optional<double> argument; };
using same_run_call = std::array<skeleton_solver::exterior_id, 2>; // the predicate's two arguments, as called
struct projection_query
{
    skeleton_solver::offset_time offset;
    query_answer<skeleton_solver::offset_projection> answer;
};
struct strips_query
{
    skeleton_solver::offset_time depth;
    strip_query_options options;
    query_answer<std::vector<skeleton_solver::strip>> answer;
    std::vector<same_run_call> same_run_calls;  // values form only; recorded_corner is withdrawn (SSC.D645)
};
struct geometry_record
{
    query_answer<skeleton_solver::node_offsets> node_offsets;
    query_answer<skeleton_solver::offset_time> max_offset;
    std::vector<projection_query> projections;
    std::vector<strips_query> strips;
};
[[nodiscard]] read_result<geometry_index> read_geometry_index(std::string_view text);
[[nodiscard]] read_result<geometry_record> read_geometry_case(std::string_view text);
[[nodiscard]] std::string make_geometry_path(geometry_entry const& entry);              // relative to tests/oracle
[[nodiscard]] query_digest compute_digest(skeleton_solver::node_offsets const& answer);
[[nodiscard]] query_digest compute_digest(skeleton_solver::offset_projection const& answer);
[[nodiscard]] query_digest compute_digest(std::vector<skeleton_solver::strip> const& answer);
[[nodiscard]] std::vector<std::string> find_geometry_differences(geometry_record const& expected,
                                                                 geometry_record const& actual);
```

**The format**, in oracle §1's notation

```text
tests/oracle/geometry/index.txt
  skeleton_geometry_index 1                 then oracle index.txt's upstream, runtime and compiler lines
  fractions <numbers>
  cases <count>
  case <suite> <name> values|digest         * the graph is cases/<suite>/<name>.case, or exhibits/<name>.case
  end
tests/oracle/geometry/<suite>/<name>.geometry
  skeleton_geometry 1
  node_offsets <numbers, an absent time as -> | digest node_offsets <hex> | refused node_offsets <kind>
  max_offset <number> | refused max_offset <kind>
  projection <offset>                        * then digest <hex> | refused <kind> | the records below
  ring <k> <vertex count>                    *
  ring_vertex <k> <i> <x> <y> <bisector> <segment wall>                         *
  chain <c> no_successor|rejoined_mid_chain <wall ids> <bisector ids> <x> <y> <x> <y>        *
  cycle <c> <bisector ids> <segment count> <kept count>                         *
  strips <depth> plain|merge_group <n>|min_edge_length <number>
                                             * then digest <hex> | refused <kind> | the records below
  same_run_calls <count> (<wall> <following>)*
  strip <s> <wall ids> <numbers>            *
  strip_boundary <s> <count> (<x> <y>)*     *
  strip_hole <s> <h> <count> (<x> <y>)*     *
  strip_wall_path <s> <count> (<x> <y>)*    *
  end
```

The `mitre` and `corner` policies of a `strips` line, and the `corner` record, are withdrawn with the corner correction
(SSC.D645). The words `same_run_calls` and `strip_wall_path` replace the data's merged `street_calls` and
`strip_frontage`, as geometry §1's `same_run_predicate` and `wall_path` do upstream's `sameLogicalStreet` and
`frontage`; G0 rewrites the exporter and regenerates the data with them (amended by SSC.D682).

## 2. Decisions / Specification

### Oracle data

1. **Node 3's exporter writes and checks the geometry data through its two operations** (oracle 52, SSC.D70), under
   first lines of its own (oracle 32) and oracle 23 to 31's text rules, with upstream computing every expectation
   (CT.R4). The export fails unless: two exports are byte-identical; every record read back equals the live value;
   `computeOffsetRings` and `computeOffsetRingsDetailed` equal the projection's parts on every query; every refusal is
   upstream's throw; and the predicate's calls are those upstream made, the recording classifier's contexts being
   withdrawn with the corner correction (amended by SSC.D645). Under
   `--jitless` the geometry data is written for the cases of no sweep suite alone, and each of their files must be the
   same bytes; neither the sweep's files nor the index, which lists them, is compared (amended by SSC.D346).
2. **The exporter restates only the query arguments**: each depth is a fraction times `computeMaxOffset`, the minimum
   edge length the median of the case's wall lengths, and merge groups through upstream's `makeMergeGroupPredicate`.
   The fractions are upstream's tests': 0.2 and 0.5 of the tiling, 0.25 and 0.6 of recursion, 1 of both, and 0. The
   mitre tolerances 0, `Math.PI / 8` and `Math.PI` are withdrawn with the corner correction (amended by SSC.D645).
3. **The queries are these, over every case of the corpus and the exhibits** (§5 question 1):

   | Cases | Form | Queries |
   |---|---|---|
   | the 90 complete roster cases (`single`, `weighted`, `holed`) | values | node times; maximum; projection and plain strips at fractions 0, 0.2, 0.25, 0.5, 0.6 and 1; merge groups 2, 3 and 4 at 0.25, 0.6 and 1; at 0.5 the minimum edge length |
   | the same | digest | the projection at every distinct positive node time and the double either side |
   | the 941 complete sweep cells | digest | node times; projection and plain strips at 0.2, 0.5 and 1; merge group 2 at 0.6 |
   | the 38 incomplete cases | values | every entry refused as `incomplete_result` |
   | `single`'s first clean case | values | offsets and depths -1, NaN, -0 and +infinity; minimum edge lengths -1, NaN, +infinity and 0 |
   | `exhibits`: the inputs of `ISSUE-offset-rings-lost-beside-event` and of `ISSUE-consumer-bars-in-caller-units` at each of its four scales, solved, as case files | values | each note's offsets and depths |

   The roster's mitre tolerances and its always-`previous`, always-`next` and recording-`none` classifiers at 0.5, and
   the hostile tolerances -0.1, NaN, pi and the next double above, are withdrawn with the corner correction (amended by
   SSC.D645).

4. **A digest is FNV-1a of 64 bits over the values form's records with every number written as its 16 lower-case
   hexadecimal bits**, any NaN as `7ff8000000000000`, so both sides compute it without spelling a number. A strips
   digest takes no `same_run_calls` line, and an empty projection has no line, so its digest is that of no bytes
   (amended by SSC.D346, by SSC.D645, which withdraws the `corner` line, and by SSC.D682).
5. **`direction_angle` gets node 5's groups** (node 5 31): `hostile`; `boundary`, the axes, both zeros, both
   infinities and equal magnitudes in each quadrant; `random`, 1,024; and `sites`, every argument upstream's strips
   pass `Math.atan2` over the rosters' queries *(inferred: the loader can observe the call)*.
6. **The export counts each branch over its queries and fails where any of these is zero**: degenerate cycles,
   `no_successor` chains, merged runs, and strips with holes. The transfers to each side are withdrawn with the corner
   correction (amended by SSC.D645). `rejoined_mid_chain` and the
   fallback walk are counted and may be zero *(unmeasured)*, and decision 9's stage rows cover them.
7. **About 5 MB of values and 2 MB of digests and vectors are expected** *(unmeasured)*; above 8 MB the lead puts the
   size to the user before it is committed, as SSC.D186 did for node 7.

### Tests

8. **The suite is `skeleton.geometry`, one named row per case or table entry** (CT.R3), comparing by bits through
   `find_geometry_differences`, NaN equal by being NaN, with no tolerance (oracle 27):

   | Test | Rows | Asserts |
   |---|---|---|
   | `values.<id>` | the roster cases whose bits are expectations (decision 10) | every value query |
   | `digests.<id>` | the cases whose bits are expectations | every digest query |
   | `refusals.<id>` | the incomplete cases and the argument queries | the recorded kind |
   | `invariants.<id>` | every complete case of the corpus and the exhibits | decision 11 |
   | `stages.<feature>.<row>` | hand-written | decision 9 |
   | `malformed.<condition>` | each condition of geometry 14 | `malformed_result`, under the sanitisers with no fault |
   | `measures.<row>` | hand-written | CAP-18 on worked examples |

   `skeleton.numeric.direction_angle.<group>` joins node 5's suite.
9. **Stage rows call the private headers with hand-built graphs** (foundation 13, CT.R13), a row for each worked example
   of geometry's decisions, each end of the lifetime, the endpoint tie, `rejoined_mid_chain`, the fallback walk and
   each of its failures, a key counted to zero and back, and a loop of one and of no edge. The refusals of a transfer
   are withdrawn with the corner correction (amended by SSC.D645).
10. **A case's bits are a green test's expectation only where nothing marks it wrong** (oracle 49): not on the
    known-defect roster, no note naming it, and its invariants holding. The parity check compares every geometry
    record, sound or not (oracle 50, node 7 proof 22, 23).
11. **The invariants, asserted by the test's own arithmetic** (CT.R8, CT.R9), are upstream's:
    - every exterior time is +0, the maximum is the largest time, and no two distinct interior times lie within the
      tolerance of geometry 18;
    - at offset 0 one ring per loop holds that loop's exterior positions in order; at the maximum there is none;
    - at fractions 0.2 and 0.5, and at every node time and the double either side, there is no unclosed chain, no
      ring under three vertices, and no two consecutive vertices within `arithmetic_same_point_box`;
    - at fractions 0.2, 0.5 and 1, the strips' areas, each its boundary's less its holes', plus the rings' negated
      signed areas, miss the loops' negated signed areas by under 1e-14 relative, every area by an absolute shoelace as
      `wavefront-measurement-helpers.ts` writes it;
    - at an exhibit's own offsets and depths, both of the two above, which are its note's correct result;
    - at fraction 1 with plain options there is one strip per wall, strip `i` on wall `i`, its wall path that wall's
      ends (amended by SSC.D682), its boundary of three or more vertices; at 0 every boundary is empty;
    - every call made twice gives the same bits.

    The recording classifier's invariant, one corner per wall at 0.5, is withdrawn with the corner correction (amended
    by SSC.D645).
12. **The known reds are these rows, each named in its note** (CT.R11, retirement 18):

    | Note, after `ISSUE-` | Rows after `skeleton.geometry.invariants.` |
    |---|---|
    | `offset-rings-lost-beside-event` | `exhibits_offset_rings_lost_beside_event` |
    | `consumer-bars-in-caller-units` | `exhibits_consumer_bars_1e_10`, `exhibits_consumer_bars_1e_11` |
    | §5 question 2 | `single_off_edge_jitter_reflex_l_seed_15838`, `single_off_edge_jitter_reflex_l_seed_55433_k_4` |

13. **A failed invariant on a case no note names stops the work and goes to the lead** (node 7 proof 10), with no
    waiver, exclusion or pinned figure; whether the event neighbours find more than the exhibit is *(unmeasured)*.
14. **Each unit closes on `verify`, and the node exits on a Linux `verify all` and `oracle check`** (SSC.D208, amended
    by SSC.D617), with the reds exactly decision 12's list and parity at no unexcused difference, and completes with
    `verified_by: [skeleton.geometry]`.

## 3. Deferred (explicitly out of scope)

- Ring setbacks at `w * t` as an invariant: upstream asserts it on six weighted fixtures at a bar this spec did not
  read, and the values rows hold those bits already.
- Recursion's trees over fractions, groups and levels: node 11's data.

## 4. Retirement

- None.

## 5. Questions, ruled by SSC.D267

| # | Question | Recommendation |
|---|---|---|
| 1 | How much geometry data is committed, and in which form? | **Decision 3's split, about 7 MB, agreed up to 8 MB** *(unmeasured)*: values where recursion and debugging need them, digests for the sweep and the event neighbours. Values everywhere were estimated at about 30 MB *(unmeasured)*. |
| 2 | What of the two fixtures whose tiling upstream pins at 7.36e-13 and 1.78e-12 (`strip-tiling.test.ts`)? | **A new issue note, `medoid-moves-faces`, with both rows red**: CT.R11 forbids the pin, and upstream itself says a merged node moved the faces. Both cases are already on the known-defect roster, so no green row is lost. A wider bar would hide the 60% overlap the identity was written for. |
