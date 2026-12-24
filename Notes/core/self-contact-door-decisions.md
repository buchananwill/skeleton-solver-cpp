---
title: "Self-Contact Door: Fixed Design Decisions"
type: decision-spec
area: core
status: proposed
date: 2026-12-24
part_of: [standalone-solver-roadmap.md]
---

# Self-Contact Door

This spec is the contract for one small unit, which applies the user's ruling [SSC.D576](./standalone-solver-journal-14.md):
an outline whose contact separates the outside is solved, following upstream, and a contact that pinches the inside stays
refused by name until it is cured; and [SSC.D583](./standalone-solver-journal-14.md): a loop crossing itself exactly at a
vertex is returned to the caller by its own kind. It lands behind node 8's second wave (H9, H10 and H11) and ahead of node 11's code. It
fixes the declarations (§1) and the behaviour (§2), without function bodies. "Scope n" is the
[scope spec](./standalone-solver-scope-decisions.md), "boundary n" the [boundary spec](./boundary-decisions.md) and
"proof n" the [boundary proof](./boundary-proof-decisions.md), each of which this unit's ruling amends; `DIFF-nn` is a row
of the [register](./difference-register.md). Upstream is read at the pin `6ae0121`, `skeleton-loops.ts`. *(measured)*
marks a figure from §2's tables. §5 holds one open question for a ruling.

## 1. Type Roster

**`solver/src/outline_contact.h`, new, in namespace `skeleton_solver::detail`.**

```cpp
// Empty for a ring with no contact, and for one whose every contact separates the outside.
[[nodiscard]] std::optional<refusal_kind> find_contact_refusal(std::span<vector2 const> ring,
                                                               perceptual_floor_length floor);
```

**`solver/include/skeleton_solver/input_refusal.h`, in namespace `skeleton_solver`.** The last enumerator is new, appended
so that no value moves (scope 76), and it names no loop's place beyond loop 0.

```cpp
enum class refusal_kind
{
    too_few_vertices, non_finite_vertex, weight_count, weight_not_finite_positive, weight_ratio,
    weight_change_without_corner, mis_wound_loop, loop_conflict,
    self_intersecting, outline_touches_itself, outline_without_area,
    invalid_option, input_too_large, unsupported_floating_point_environment,
    extent_out_of_range,
    ambivalent_winding_order,  // new: SSC.D583; a loop crossing itself at a vertex, lobes wound oppositely side by side
};
```

**`solver/src/loop_relations.h`**: two declarations move here from the top of `loop_relations.cpp`, unchanged.
`find_loop_conflict` and `loop_conflict` do not change.

```cpp
[[nodiscard]] bool are_edges_in_contact(segment first, segment second, perceptual_floor_length floor);
[[nodiscard]] bool are_neighbouring_edges(first_edge_index first, second_edge_index second, ring_size count);
```

**`skeleton_solver_oracle/outline_predicate.h`, in the boundary reader.**

```cpp
enum class outline_predicate {
    crossing, degenerate, zero_perimeter, contact, contact_separating, contact_ambivalent };  // in this order
```

**The places that name every kind**, each gaining `ambivalent_winding_order`:

- `solver/src/refusal.cpp` — the kind's sentence of decision 13, in its `switch`.
- `demo/drawing/src/spellings.cpp` — its spelling, in its `switch`.
- `tools/oracle_reader/src/result_names.h` — `refusal_names`, from 15 entries to 16.
- `tests/headless_demo_report_tests.cpp` — `refusal_spellings`, from 15 entries to 16.
- `solver/CHANGELOG.md` — decision 22's lines.

**`tests/boundary_rows.h`.**

```cpp
// was: returned deviation. Empty where the outline meets contact alone and every contact separates the outside.
[[nodiscard]] std::optional<deviation> place_outline(std::vector<skeleton_solver_oracle::outline_predicate> const& holding);
```

`tests/oracle/cases/contact_door/` — the parity family of decision 30.

[ISSUE-inside-pinch-refused.md](./ISSUE-inside-pinch-refused.md) — the note the known reds of decision 33 name.

## 2. Decisions / Specification

### The rule

1. **`find_outline_refusal`'s third rule becomes `find_contact_refusal`**, in the place the `find_loop_conflict` call
   holds today, so `self_intersecting` and `outline_without_area` still run first and the refusal keeps loop 0 and no
   index.
2. **A contact is a pair of edges `i < j` of the ring that share no vertex and pass `are_edges_in_contact`**, which is
   upstream's `edgesTouch` strictly below the perceptual floor, so this unit adds no tolerance and leaves the test of
   what touches where scope 21 put it.
3. **Every contact is asked, in `findContact`'s order, and the first that is alike or has no area ends the walk.** The
   first contact alone cannot decide: on 300 loops with one contact of each kind, 159 meet the separating one first,
   and 83 of those fail on upstream *(measured)*.
4. **The contact point is one vertex of the pair**: the endpoint of least distance in upstream's order of the four
   (edge `i`'s start, its end, edge `j`'s start, its end), by strict `<`, so the earliest wins a tie.
5. **The contact splits the ring into two sub-rings, each a run of the ring's vertices followed by the contact point**:
   vertices `i + 1` to `j`, and vertices `j + 1` to `i`, cyclically, with any coincident vertex kept.
6. **A sub-ring has no area where `is_degenerate_ring` holds of it or its perimeter is zero**, the outline rule's own
   test, and such a contact does not separate the outside. The zero perimeter keeps repeated vertices at a zero noise
   floor refused, whose run of coincident points has an area bar of zero: 54 of 54 such inputs *(measured)*.
7. **Sub-rings wound alike do not separate the outside**: one `compute_signed_area` negative and the other positive is
   opposite, and both of a sign is alike, which is the inside pinched.
8. **Opposite winding also needs nesting: the vertex of the lesser sub-ring farthest from the contact must lie inside
   the greater sub-ring by `is_point_in_polygon`.** Winding alone is not enough: a loop that crosses itself exactly at a
   vertex has two lobes side by side wound oppositely, `find_first_crossing` forgives it as an endpoint touch, and all
   600 such shapes fail on upstream *(measured)*. This one-vertex test has a known hole where that vertex is a second
   contact: §5 question 2.
9. **The lesser sub-ring is the first only where its absolute area is strictly the smaller**; the farthest vertex is by
   `hypotenuse` with strict `>`, so the earliest in the sub-ring wins a tie. Equal areas need a whole ring of no area,
   which the rule before this has refused.
10. **Worked examples**, negative area being clockwise (boundary 29):

    | Loop | Contact | Sub-rings | Verdict |
    |---|---|---|---|
    | (0,0) (0,10) (4,10) (5,6) (3,6) (3,2) (7,2) (7,6) (5,6) (6,10) (10,10) (10,0) | (5,6) | ring area +16, the rest -96 | opposite; (3,2) lies inside the rest: **solved** |
    | (0,0) (0,-10) (-10,-10) (-10,0) (0,0) (4,1) (4,4) (1,4) | (0,0) | -100 and +12 | opposite; (4,4) lies outside the -100 square: **`ambivalent_winding_order`** |
    | (0,0) (0,10) (10,10) (10,0) (6,0) (5,10) (4,0) | (5,10) | both negative | alike: **`outline_touches_itself`** |
    | (0,0) (0,10) (5,10) (5,4) (5,10) (10,10) (10,0) | (5,10) | the spike, area 0 | no area: **`outline_touches_itself`** |

### The open points of the ruling

11. **A loop with several contacts opens only if every contact separates the outside**, so one pinch refuses it: two
    rings on a wall, a ring on a ring and a corridor of shared wall all open, and all are clean on upstream *(measured)*.
12. **A loop is refused as `ambivalent_winding_order` where at least one contact reads opposite and not nested, and no
    contact is alike or without area** (SSC.D583). It has three readings, both lobes, the clockwise lobe alone or a mistake,
    so the library returns it to the caller, and it carries no failing test, since no one result is correct.
13. **Its `detail` is one fixed sentence**: "The outline crosses itself at a vertex, with lobes wound oppositely side by
    side; say which is meant." Its wording is patch (scope 74).
14. **Every other refused contact is `outline_touches_itself`**: an inside pinch, with [its issue](./ISSUE-inside-pinch-refused.md)
    and failing tests, and a spike, deliberately and with no failing test (SSC.D583). The alike or no-area contact wins
    over an unnested one because a false nesting reading always comes with it: on 5,760 loops with no true crossing, 2,808
    read unnested somewhere, and all 5,760 hold an alike or no-area contact *(measured)*. So a true crossing beside an
    alike contact reads `outline_touches_itself`: 197 of 200 such loops.
15. **`outline_without_area` stays a test of the whole ring, and runs first**: a spike's sub-ring has no area while the
    outline has, so it is `outline_touches_itself`; and a crossing whose two lobes' areas cancel exactly stays
    `outline_without_area`, as (0,0) (-10,6) (-10,-4) (0,0) (10,5) (10,-5) does *(measured)*, because the rule order
    is `findLoopConflict`'s.
16. **A crossing anywhere but exactly at a vertex stays `self_intersecting` (DIFF-02), as does one whose two branches run
    straight through it**: `ambivalent_winding_order` is exactly what `find_first_crossing` forgives as an endpoint touch.
    Upstream recognises and decomposes the rest, recursion proof 22 maps its `merged` to that refusal, and the
    `figure_eight` row holds it. Canonicalisation removes a vertex on two straight branches, so (0,0) (0,-10) (-10,-10)
    (-10,0) (0,0) (4,0) (4,4) (0,4) is `self_intersecting`, and one slid off the vertex changes kind at about the floor:
    below it `ambivalent_winding_order`, above it `self_intersecting` *(measured)*.
17. **A contact within the floor and not exact takes the same rule as an exact one**, since scope 21 defines touching by
    the floor and a second line at zero would be a tolerance nothing else reads. A keyhole opened by less than the floor
    solves clean, and a notch stopped short of the wall by less than the floor stays refused, although upstream solves
    it clean 800 times of 800 *(measured)*, which is DIFF-03's cost.
18. **The test reads winding relatively, so it does not depend on the policy**: a reversed keyhole under `as_given` opens
    and follows upstream to its step failure, and 200 of 200 of the same shapes opened by a gap, with no contact, fail
    the same way *(measured)*.
19. **Weights are not read.** A weighted keyhole opens and follows upstream, and each one that failed also failed when
    opened by a gap *(measured)*.
20. **A holed input is untouched** (boundary 41): upstream's own `loop-conflict` refuses a touching hole or a pinched
    loop there, including F161's keyhole written as an outline and a touching hole.
21. **`find_loop_conflict` still reports kind and loops, and no edge**: nothing but this rule would read an edge, and one
    edge pair cannot decide. It has two helpers' declarations made shared for this walk (§1).
22. **`solver/CHANGELOG.md` gains two lines under `0.1.0-dev`**: under `### API changes`, "Added
    `refusal_kind::ambivalent_winding_order`", and under `### Output changes`, that an outline whose every contact
    separates the outside is solved rather than refused and that a crossing at a vertex moves to the new kind, citing
    SSC.D576 and SSC.D583. The version stays `-dev`, and `outline_touches_itself`'s sentence stays.
23. **The walk is bounded by the pairs of the ring** (CSAFE.R24), each contact adding one walk of the ring, and a ring with
    no contact costs what it does today.
24. **The solve does not change**: a shape that opens reaches the path node 7 and node 8 ported, and every bit follows
    upstream (scope 19).
25. **Solving both lobes with a warning is only ever a policy a caller opts into at node 13's sanitiser**, never a default
    and never in the solve (SSC.D583).

### The tests

26. **The exporter writes a second word after `contact` in a case's `outline` line**, `contact_separating` where every
    contact separates the outside and `contact_ambivalent` where decision 12 holds, computed by its own implementation of
    this rule on upstream's primitives, so the reader is an independent check of the C++.
27. **No committed byte changes**: `pinch_touching` and both `near_contact_below` rows are inside pinches, so they stay
    `outline 1 contact`, and no corpus case meets the contact rule. The format's version stays 1.
28. **`place_outline` in [tests/boundary_rows.cpp](../../tests/boundary_rows.cpp) is the only row logic that changes**:
    `contact` with `contact_separating` returns empty and the row runs as `skeleton.boundary.oracle.<id>`, `contact` with
    `contact_ambivalent` is `diff_03` with `ambivalent_winding_order`, and `contact` alone stays `diff_03` with
    `outline_touches_itself`. So `add_corpus_row` and the record tests take the optional.
29. **`outline_rules` gains these rows**, each with its `for_solve` row: `keyhole_vertex_vertex`, `keyhole_vertex_edge`,
    `keyhole_two_rings`, `keyhole_corridor` and `keyhole_gap_below_floor`, prepared; `pinch_two_lobes`,
    `pinch_and_keyhole` and `spike_inward`, each `diff_03` as `outline_touches_itself`; `crossing_at_vertex` and
    `crossing_on_edge`, each `diff_03` as `ambivalent_winding_order`. The three existing rows stay as they are, and proof
    55's table names the new ones.
30. **The parity check gains the family `contact_door`, 26 single-loop cases, compared with upstream by bits, sound or
    not**: 6 vertex on vertex and 6 vertex on edge from [F162](./standalone-solver-journal-14.md)'s seeds, 2 two-ring, 2
    chained, 2 corridors, 2 rectilinear, 2 within the floor, 2 weighted of which 1 fails, and 2 under `as_given`, which
    fail. [Single-loop proof](./single-loop-proof-decisions.md) decision 5, which bars outline predicates from the
    export, now excepts `contact_separating`.
31. **The data is about 0.4 MB, inferred from today's cases at 5 to 7 KB for 8 to 12 vertices and 1 KB of boundary row,
    within SSC.D535's limit of 3 MB**, and the export reports the true figure before it lands.
32. **The export waits on SSC.D528**: it runs here once the Linux export has matched `tests/oracle`, and otherwise on
    Windows with its data returned by bundle. The unit merges only with the family green, so it waits with it.
33. **Two tests of the correct result are added to the manifest as `known_red Notes/core/ISSUE-inside-pinch-refused.md`,
    in the unit that opens the door** (SSC.D10), with no skip or expected failure. Each asserts that `solve_skeleton`
    returns a complete result with no blocking diagnostic and the maximum offset below within 1e-12:
    - `skeleton.solve_contact.inside_pinch.two_lobes`: (0,0) (-8,-6) (-8,6) (0,0) (8,6) (8,-6), maximum offset 3, each
      lobe being a triangle of area 48 and semi-perimeter 16.
    - `skeleton.solve_contact.inside_pinch.notch_tip`: (38,-12) (-4,-36) (-30,-18) (-32,14) (17,-24) (4,32) (28,24),
      maximum offset the greater of its two pieces' when solved alone, 11.883661706000668 *(measured)*.
34. **The `diff_03` rows of an inside pinch are not pins of the defect**: a refusal by name is the deviation the register
    holds until the cure, and the cure turns those rows and the reds over together, as CLAUDE.md's figure then requires.
35. **Hand rows named `skeleton.boundary.contact_door.<shape>` hold decision 10's four examples, decision 6's repeated
    vertex, decision 15's cancelling lobes and decision 16's straight crossing**, read through `prepare_boundary`, so the
    rule has a test before the export. **A crossing at a vertex and a spike carry no failing test** (SSC.D583).

### What was measured

36. **All figures are upstream at the pin, on Node 22.24, in scratch scripts of this unit's writer, 2026-12-24.** Limits:
    star-shaped or rectilinear shapes; completeness and maximum offset rather than skeletons compared; this library's
    solver not run on them, since its door refuses them. The first three rows are SSC.F162's 500 shapes again, with the
    same tallies.

    | Family | Shapes | This rule | Clean on upstream |
    |---|---|---|---|
    | Vertex on vertex, outside | 500 | opens 500 | 500 |
    | Vertex on edge, outside | 500 | opens 500 | 500 |
    | Notch tip on the far wall | 500 | refuses 500 | 212 |
    | Two rings on the wall | 300 | opens 300 | 300 |
    | A ring on a ring | 300 | opens 300 | 300 |
    | Corridor of shared wall, 0 and 3 mid-points | 600 | opens 600 | 600 |
    | Rectilinear keyhole | 300 | opens 300 | 300 |
    | One ring and one notch tip | 300 | refuses 300 | 139 |
    | Two notch tips | 300 | refuses 300 | 80 |
    | Two lobes at a corner | 300 | refuses 300 | 0 |
    | Ring touching the wall twice | 300 | refuses 300 | 0 |
    | Spike inward, outward | 300, 300 | refuses 600 | 0, 29 |
    | Crossing at a vertex, on an edge | 300, 300 | refuses 600 | 0, 0 |
    | Keyhole, gap under the floor (four gaps, both forms) | 1,600 | opens 1,595; 3 crossing by the first rule, 2 pinches outside the generator's filter | all 1,595 |
    | Notch tip, gap under the floor (four gaps) | 800 | refuses 800 | 800 |
    | Notch tip past the wall by half the floor | 200 | refuses 200 | 0 |
    | Keyhole with weights 1 or 2 | 600 | opens 600 | 544; all 56 failures also fail when opened |
    | Reversed keyhole, `as_given` | 400 | opens 399, refuses 1 | 0; 0 of 200 when opened |

    Every shape this rule opens at unit weight and `normalise` is clean on upstream, 4,395 of 4,395; the rule refuses 460
    shapes that upstream solves clean among the exact contacts, which is the cost DIFF-03 records until the cure. On all
    500 notch tips both pieces are clean, and on the 212 whose whole solve is clean the whole's maximum offset is within
    2.3e-16 of the greater piece's, in unit space.

37. **Whether side-by-side opposite winding means a true crossing was tested against an independent reading**: whether the
    loop's two branches through the contact alternate round it, read pair by pair, in scratch, 2026-12-24. Every pair of
    the opening families reads not crossing, and no spike pair reads crossing. The reading and the rule disagree on these:

    | Loops | Count | Rule reads | Independent reading |
    |---|---|---|---|
    | Crossings at a vertex or on an edge, like-sized lobes, lobe in a pocket | 950 | opposite, unnested: every pair | crossing: every pair. **Agree** |
    | A ring resting its far corner on the wall, over rotations and mirrors | 5,760 | unnested on at least one pair of 2,808 | no crossing. **The rule is wrong on those pairs**; decision 14 keeps the kind right |
    | A crossing in a pocket, the small lobe's far corner resting on the wall, over rotations and mirrors | 3,840 | **opens 1,093** | crossing at the vertex; upstream incomplete. **The rule is wrong and the door opens**: §5 question 2 |
    | A chain of three lobes, two crossings | 100 | unnested at the contact that does not cross, on 12 pairs | the loop crosses at its other contact, so the loop's reading holds |
    | An inner loop nested alike inside the outer, a limacon | 100 | alike: `outline_touches_itself` | crossing, and upstream not clean on all 100. **No opposite winding, so not D583's shape, and not a pinch either**: §5 question 2 |

## 3. Deferred (explicitly out of scope)

- The cure by splitting at the contact: DIFF-73 and node 13, with node 14 the fallback (SSC.D576). Joining the pieces'
  graphs has not been tried.
- Solving a crossing's two lobes with a warning: an opt-in policy of node 13's sanitiser (SSC.D583).
- Contact between loops: scope §3.
- Why some pinches fail on upstream: the throw in `algorithm-complex-cases.ts` was not traced (SSC.F163).

## 4. Retirement

- The one-loop `find_loop_conflict` call and its copy of the ring in `find_outline_refusal`.

## 5. Questions for a ruling

| # | Question | Recommendation | Alternative |
|---|---|---|---|
| 1 | **Ruled by the user, SSC.D583, 2026-12-24.** Is a spike or a loop crossing at a vertex a known defect with its own note and failing test? | **No failing test for either:** a crossing at a vertex takes the new `ambivalent_winding_order`, and a spike stays `outline_touches_itself`. | |
| 2 | The nesting test is one vertex, and that vertex can be a second contact on the greater ring's boundary, where `is_point_in_polygon` has no stable answer. So 1,093 of 3,840 rotations and mirrors of a crossing pass the door, and reach upstream's step failure rather than the new kind; and the result turns with the rotation. Separately, a limacon is a true crossing that reads alike, so it takes the kind that says "touches" and would meet the pinch's cure, whose two pieces overlap. Decision 8 stands as ruled until this is answered. | **Replace the one-vertex test with the independent reading of §2 decision 37: opposite winding separates the outside unless the two branches alternate round the contact**, by orientation tests rather than angles, to keep determinism (scope 27), and give a limacon `ambivalent_winding_order` too. The reading was scored pair by pair, not run as the door: it finds no crossing in 1,800 shapes of the exact-contact opening families, a crossing in all 3,840 resting crossings, and none in all 5,760 resting rings. The gap-under-the-floor families have not been read this way. It is not in this spec because it replaces a condition the user ruled to stand. | Keep nesting as written: all 1,093 resting shapes that pass are incomplete on upstream, so they fail visibly and by bits, with no wrong complete result measured, and the limacon stays `outline_touches_itself`, excluded by name from DIFF-73's cure. Cheaper now, but the kind a caller sees depends on the rotation. |
