---
title: "Self-Contact Door: Fixed Design Decisions"
type: decision-spec
area: core
status: approved
date: 2026-12-24
part_of: [standalone-solver-roadmap.md]
---

# Self-Contact Door

This spec is the contract for one small unit, which applies three of the user's rulings in
[the journal](./standalone-solver-journal-14.md). SSC.D576: an outline whose contact separates the outside is solved,
following upstream, and a contact that pinches the inside stays refused by name until it is cured. SSC.D583: a loop that
crosses itself at a contact is returned to the caller by its own kind. SSC.D586: branch alternation tells them apart. It
lands behind node 8's second wave (H9, H10 and H11) and ahead of node 11's code. It fixes the declarations (§1) and the
behaviour (§2), without function bodies. "Scope n" is the [scope spec](./standalone-solver-scope-decisions.md), "boundary
n" the [boundary spec](./boundary-decisions.md) and "proof n" the [boundary proof](./boundary-proof-decisions.md), each of
which these rulings amend; `DIFF-nn` is a row of the [register](./difference-register.md). Upstream is read at the pin
`6ae0121`, `skeleton-loops.ts`. *(measured)* marks a figure from §2's table. §5 records the rulings.

## 1. Type Roster

**`solver/src/outline_contact.h`, new, in namespace `skeleton_solver::detail`.**

```cpp
// Empty for a ring with no contact, and for one whose every contact separates the outside.
[[nodiscard]] std::optional<refusal_kind> find_contact_refusal(std::span<vector2 const> ring,
                                                               perceptual_floor_length floor);
```

**`solver/include/skeleton_solver/input_refusal.h`, in namespace `skeleton_solver`.** The last enumerator is new, appended
so that no value moves (scope 76), and it names loop 0 and no index.

```cpp
enum class refusal_kind
{
    too_few_vertices, non_finite_vertex, weight_count, weight_not_finite_positive, weight_ratio,
    weight_change_without_corner, mis_wound_loop, loop_conflict,
    self_intersecting, outline_touches_itself, outline_without_area,
    invalid_option, input_too_large, unsupported_floating_point_environment,
    extent_out_of_range,
    ambivalent_winding_order,  // new: SSC.D583; a loop crossing itself at a contact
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

- `solver/src/refusal.cpp` — the kind's sentence of decision 21, in its `switch`.
- `demo/drawing/src/spellings.cpp` — its spelling, in its `switch`.
- `tools/oracle_reader/src/result_names.h` — `refusal_names`, from 15 entries to 16.
- `tests/headless_demo_report_tests.cpp` — `refusal_spellings`, from 15 entries to 16.
- `solver/CHANGELOG.md` — decision 29's lines.

**`tests/boundary_rows.h`.**

```cpp
// was: returned deviation. Empty where the outline meets contact alone and every contact separates the outside.
[[nodiscard]] std::optional<deviation> place_outline(std::vector<skeleton_solver_oracle::outline_predicate> const& holding);
```

`tests/oracle/cases/contact_door/` — the parity family of decision 37.

[ISSUE-inside-pinch-refused.md](./ISSUE-inside-pinch-refused.md) — the note the known reds of decision 40 name.

## 2. Decisions / Specification

### The rule

1. **`find_outline_refusal`'s third rule becomes `find_contact_refusal`**, in the place the `find_loop_conflict` call
   holds today, so `self_intersecting` and `outline_without_area` still run first and the refusal keeps loop 0 and no
   index.
2. **A contact is a pair of edges `i < j` of the ring that share no vertex and pass `are_edges_in_contact`**, which is
   upstream's `edgesTouch` strictly below the perceptual floor, so this unit adds no tolerance and leaves the test of
   what touches where scope 21 put it.
3. **Every contact is read, in `findContact`'s order, each as one of four: crossing, no area, opposite or alike**, and the
   first crossing ends the walk.
4. **Any crossing on the loop makes it `ambivalent_winding_order`**, over every other reading, because a cure for a pinch
   would not solve a loop that crosses.
5. **With no crossing, any contact with no area or alike makes it `outline_touches_itself`.**
6. **With every contact opposite, `find_contact_refusal` is empty and the outline is solved.** The first contact alone
   cannot decide: on 300 loops with one contact of each kind, 159 meet the separating one first, and 83 of those fail on
   upstream *(measured)*.

### Reading one contact

7. **The contact point is one vertex of the pair**: the endpoint of least distance in upstream's order of the four (edge
   `i`'s start, its end, edge `j`'s start, its end), by strict `<`, so the earliest wins a tie.
8. **Alternation is asked first, so a crossing is never read by its area or winding.**
9. **Otherwise the contact splits the ring into two sub-rings, each a run of the ring's vertices followed by the contact
   point**: vertices `i + 1` to `j`, and vertices `j + 1` to `i`, cyclically, with any coincident vertex kept.
10. **A sub-ring has no area where `is_degenerate_ring` holds of it or its perimeter is zero**, the outline rule's own
    test, and the contact reads no area. The zero perimeter keeps repeated vertices at a zero noise floor refused, whose
    run of coincident points has an area bar of zero: 54 of 54 such inputs *(measured)*.
11. **Otherwise one `compute_signed_area` negative and the other positive reads opposite, and both of a sign reads alike.**

### Alternation

12. **Each edge of the pair carries one branch of the loop through the contact point, and each branch has two rays, back
    along the ring and forward along it.** Alternation reads these four rays and nothing else.
13. **At an edge's interior the rays run to the edge's own two ends**: where neither end of the edge lies within the floor
    of the contact point, the branch passes straight through it.
14. **At a vertex the rays walk the ring, one each way, from the end of the edge within the floor of the contact point**,
    and each stops at the first vertex not within the floor of it, by `hypotenuse` and strict `<`.
15. **So within the floor, direction comes only from vertices at or past the floor**: a gap under the floor, a repeated
    vertex and a sub-floor edge set no direction, and every ray leaves the one contact point. The walk is bounded by the
    ring's size (CSAFE.R24).
16. **Two rays of different branches coincide where they point the same way, `dot > 0`, and the nearer far point lies
    within the floor of the segment from the contact point to the farther one**, by `distance_to_segment`, so overlap is
    judged by the floor and no angle tolerance is added.
17. **Coincident rays are a run, and a run counts as one point**: the origin moves to the nearer far point, each of the two
    rays walks on past the floor of the new origin, and this repeats until the rays no longer coincide.
18. **Where the two walks meet, the loop has doubled back on itself, and the contact reads no crossing**: that is a spike,
    which then reads no area.
19. **The four rays alternate where they take branches in turn going round the point, read by orientation alone.** "`u`
    before `w` going widdershins from `d`" is the half-plane of `u` and `w` by `cross(d, ·)`, with a zero cross on the
    far side counted in the upper half, and otherwise `cross(u, w) > 0`; no angle is computed, so scope 27's maths has no
    part in it.
    - With no run: the second branch's rays lie one before and one after the first branch's forward ray, going from its
      back ray.
    - With one run, from the contact point to the run's end: the two rays left at the contact point in order from the
      run's direction, then the two at its end in order from the direction back along it, must take turns.
    - With two runs, the contact lying inside a shared stretch: the two rays at each end, each in order from the direction
      towards the other end, must take turns.
20. **Worked examples**, a negative area being clockwise (boundary 29):

    | Loop | Contact | Rays | Reading |
    |---|---|---|---|
    | (0,0) (0,10) (4,10) (5,6) (3,6) (3,2) (7,2) (7,6) (5,6) (6,10) (10,10) (10,0) | (5,6) | (4,10) (3,6); (7,6) (6,10): no turns | ring +16, rest -96, opposite: **solved** |
    | (0,0) (0,-10) (-10,-10) (-10,0) (0,0) (4,1) (4,4) (1,4) | (0,0) | (1,4) (0,-10); (-10,0) (4,1). From (1,4): (-10,0) before (0,-10), (4,1) after it | crossing: **`ambivalent_winding_order`** |
    | (0,0) (-10,-2) (-12,10) (0,18) (12,10) (10,-2) (0,0) (-3,4) (0,8) (3,4), an inner loop wound alike | (0,0) | (3,4) (-10,-2); (10,-2) (-3,4): in turn | crossing: **`ambivalent_winding_order`** |
    | (0,0) (0,10) (10,10) (10,0) (6,0) (5,10) (4,0) | (5,10) | (6,0) (4,0); (0,10) (10,10): no turns | both negative, alike: **`outline_touches_itself`** |
    | (0,0) (0,10) (5,10) (5,4) (5,10) (10,10) (10,0) | (5,10) | the walks meet at (5,4) | area 0, no area: **`outline_touches_itself`** |

### The kinds

21. **`ambivalent_winding_order`'s `detail` is one fixed sentence**: "The outline crosses itself where it touches, so its
    winding has more than one reading; say which is meant." Its wording is patch (scope 74), and it carries no failing
    test, since no one result is correct (SSC.D583).
22. **An inside pinch is `outline_touches_itself`, with [its issue](./ISSUE-inside-pinch-refused.md) and failing tests; a
    spike is too, deliberately and with no failing test** (SSC.D583), and so is a no-area sub-ring of any other kind.
23. **`outline_without_area` stays a test of the whole ring, and runs first**: a crossing whose lobes' areas cancel exactly
    stays `outline_without_area` (SSC.D586), as (0,0) (-10,6) (-10,-4) (0,0) (10,5) (10,-5) does *(measured)*.
24. **A crossing away from a contact stays `self_intersecting` (DIFF-02), as does one whose two branches run straight
    through a vertex** (SSC.D586). Upstream recognises and decomposes those, recursion proof 22 maps its `merged` to that
    refusal, and the `figure_eight` row holds it. Canonicalisation removes a vertex on two straight branches, so (0,0)
    (0,-10) (-10,-10) (-10,0) (0,0) (4,0) (4,4) (0,4) is `self_intersecting`, and a crossing slid off the vertex changes
    kind at about the floor *(measured)*. That boundary is candidate DIFF-74, for after parity.
25. **A contact within the floor and not exact takes the same rule as an exact one**, since scope 21 defines touching by
    the floor and a second line at zero would be a tolerance nothing else reads. A keyhole opened by less than the floor
    is solved, clean on upstream, and a notch stopped short of the wall by less than the floor stays refused, although
    upstream solves it clean 800 times of 800 *(measured)*, which is DIFF-03's cost.
26. **The rule reads winding relatively and alternation as a cyclic order, so it does not depend on the policy**: a
    reversed keyhole under `as_given` is solved, 200 of 200, and follows upstream to its step failure, and 200 of 200
    of the same shapes opened by a gap fail the same way *(measured)*.
27. **Weights are not read.** A weighted keyhole is solved and follows upstream, and each of the 56 of 600 that failed
    also failed when opened by a gap *(measured)*.
28. **A holed input is untouched** (boundary 41): upstream's own `loop-conflict` refuses a touching hole or a pinched loop
    there, including F161's keyhole written as an outline and a touching hole.
29. **`solver/CHANGELOG.md` gains two lines under `0.1.0-dev`**: under `### API changes`, "Added
    `refusal_kind::ambivalent_winding_order`", and under `### Output changes`, that an outline whose every contact
    separates the outside is solved rather than refused and that a crossing at a contact moves to the new kind, citing
    SSC.D576, SSC.D583 and SSC.D586. The version stays `-dev`, and `outline_touches_itself`'s sentence stays.
30. **`find_loop_conflict` still reports kind and loops, and no edge**: nothing but this rule would read an edge, and one
    edge pair cannot decide. It has two helpers' declarations made shared for this walk (§1).
31. **The walk is bounded by the pairs of the ring** (CSAFE.R24), each contact adding walks of the ring, and a ring with
    no contact costs what it does today.
32. **The solve does not change**: a shape that opens reaches the path node 7 and node 8 ported, and every bit follows
    upstream (scope 19).
33. **Solving both lobes with a warning is only ever a policy a caller opts into at node 13's sanitiser**, never a default
    and never in the solve (SSC.D583).

### The tests

34. **The exporter writes a second word after `contact` in a case's `outline` line**, `contact_separating` where every
    contact separates the outside and `contact_ambivalent` where a contact crosses, computed by its own implementation of
    this rule on upstream's primitives, so the reader is an independent check of the C++.
35. **No committed byte changes**: `pinch_touching` and both `near_contact_below` rows are inside pinches, so they stay
    `outline 1 contact`, and no corpus case meets the contact rule. The format's version stays 1.
36. **`place_outline` in [tests/boundary_rows.cpp](../../tests/boundary_rows.cpp) is the only row logic that changes**:
    `contact` with `contact_separating` returns empty and the row runs as `skeleton.boundary.oracle.<id>`, `contact` with
    `contact_ambivalent` is `diff_03` with `ambivalent_winding_order`, and `contact` alone stays `diff_03` with
    `outline_touches_itself`. So `add_corpus_row` and the record tests take the optional.
37. **The parity check gains the family `contact_door`, 26 single-loop cases, compared with upstream by bits, sound or
    not**: 6 vertex on vertex and 6 vertex on edge from SSC.F162's seeds, 2 two-ring, 2 chained, 2 corridors, 2
    rectilinear, 2 within the floor, 2 weighted of which 1 fails, and 2 under `as_given`, which fail.
    [Single-loop proof](./single-loop-proof-decisions.md) decision 5, which bars outline predicates from the export, now
    excepts `contact_separating`.
38. **`outline_rules` gains these rows**, each with its `for_solve` row, and proof 55's table names them:
    `keyhole_vertex_vertex`, `keyhole_vertex_edge`, `keyhole_two_rings`, `keyhole_corridor` and
    `keyhole_gap_below_floor`, prepared; `pinch_two_lobes`, `pinch_and_keyhole`, `pinch_dumbbell` and `spike_inward`, each
    `diff_03` as `outline_touches_itself`; `crossing_at_vertex`, `crossing_on_edge`, `crossing_shared_run`,
    `crossing_inner_loop`, `crossing_and_pinch` and `crossing_resting`, each `diff_03` as `ambivalent_winding_order`. The
    three existing rows stay as they are.
39. **The data is about 0.4 MB, inferred from today's cases at 5 to 7 KB for 8 to 12 vertices and 1 KB of boundary row,
    within SSC.D535's limit of 3 MB**, and the export reports the true figure before it lands. **The export waits on
    SSC.D528**: it runs here once the Linux export has matched `tests/oracle`, and otherwise on Windows with its data
    returned by bundle. The unit merges only with the family green, so it waits with it.
40. **Two tests of the correct result are added to the manifest as `known_red Notes/core/ISSUE-inside-pinch-refused.md`,
    in the unit that opens the door** (SSC.D10), with no skip or expected failure. Each asserts that `solve_skeleton`
    returns a complete result with no blocking diagnostic and the maximum offset below within 1e-12:
    - `skeleton.solve_contact.inside_pinch.two_lobes`: (0,0) (-8,-6) (-8,6) (0,0) (8,6) (8,-6), maximum offset 3, each
      lobe being a triangle of area 48 and semi-perimeter 16.
    - `skeleton.solve_contact.inside_pinch.notch_tip`: (38,-12) (-4,-36) (-30,-18) (-32,14) (17,-24) (4,32) (28,24),
      maximum offset the greater of its two pieces' when solved alone, 11.883661706000668 *(measured)*.
41. **The `diff_03` rows of an inside pinch are not pins of the defect**: a refusal by name is the deviation the register
    holds until the cure, and the cure turns those rows and the reds over together, as CLAUDE.md's figure then requires.
42. **Hand rows named `skeleton.boundary.contact_door.<shape>` hold decision 20's five examples, decision 10's repeated
    vertex, decision 23's cancelling lobes, decision 24's straight crossing, a corridor and a shared run each way**, read
    through `prepare_boundary`, so the rule has a test before the export, and each holds under a rotation and a mirror.

### What was measured

43. **All figures are upstream at the pin, on Node 22.24, with the door run as written here in scratch scripts of this
    unit's writer, 2026-12-24.** Limits: star-shaped or rectilinear shapes; completeness and maximum offset rather than
    skeletons compared; this library's solver not run on them, since its door refuses them. "Views" is each shape under six
    rotations, each also mirrored; no shape in the table changed its kind in any view.

    | Family | Shapes | Views | The door | Clean on upstream |
    |---|---|---|---|---|
    | Vertex on vertex, outside | 500 | 6,000 | solved | 500 |
    | Vertex on edge, outside | 500 | 6,000 | solved | 500 |
    | Two rings on the wall | 300 | 3,600 | solved | 300 |
    | A ring on a ring | 300 | 3,600 | solved | 300 |
    | Corridor of shared wall, 0, 1 and 3 mid-points | 900 | 10,800 | solved | 900 |
    | Rectilinear keyhole | 300 | 3,600 | solved | 300 |
    | Shared run, branches not crossed | 300 | 3,600 | solved | 300 |
    | Keyhole, gap under the floor, four gaps | 1,600 | 19,200 | solved 1,595; 3 `self_intersecting`; 2 crossing, from the generator's unfiltered shapes | all 1,595 |
    | Notch tip on the far wall | 500 | 6,000 | touches | 212 |
    | Notch tip, gap under the floor, four gaps | 800 | 9,600 | touches | 800 |
    | Notch tip past the wall by half the floor | 200 | 2,400 | touches | 0 |
    | One ring and one notch tip | 300 | 3,600 | touches | 139 |
    | Two notch tips | 300 | 3,600 | touches | 80 |
    | Two lobes at a corner | 300 | 3,600 | touches | 0 |
    | Two lobes on a shared run | 400 | 4,800 | touches | 0 |
    | Spike inward, outward | 600 | 7,200 | touches | 0, 29 |
    | Ring resting its far corner on the wall, three forms | 5,760 grid | | touches, all | none of 120 unrotated |
    | Crossing at a vertex, on an edge, like-sized lobes | 900 | 10,800 | ambivalent | 0 |
    | Crossing in a pocket | 50 | 600 | ambivalent | 0 |
    | Chain of three lobes | 100 | 1,200 | ambivalent | 0 |
    | Inner loop wound alike | 100 | 1,200 | ambivalent | 0 |
    | Crossing and a ring, a notch tip or a spike | 300 | 3,600 | ambivalent | 0 |
    | Crossing on a shared run, 0 and 2 mid-points | 400 | 4,800 | ambivalent | 0 |
    | Crossing resting on the wall, two forms | 3,840 grid | | ambivalent, all | none of 80 unrotated |

    The grid is 40 shapes by 24 rotations, each mirrored. Every shape the door solves at unit weight and `normalise` is
    clean on upstream, 4,895 of 4,895; a reversed keyhole under `as_given` also reads solved, 200 of 200. On all 500 notch
    tips both pieces are clean, and on the 212 whose whole solve is clean the whole's maximum offset is within 2.3e-16 of
    the greater piece's, in unit space.

## 3. Deferred (explicitly out of scope)

- The cure by splitting at the contact: DIFF-73 and node 13, with node 14 the fallback (SSC.D576). Joining the pieces'
  graphs has not been tried.
- Solving a crossing's two lobes with a warning: an opt-in policy of node 13's sanitiser (SSC.D583).
- Where `self_intersecting` ends and `ambivalent_winding_order` begins: DIFF-74, after parity (SSC.D586).
- Contact between loops: scope §3.
- Why some pinches fail on upstream: the throw in `algorithm-complex-cases.ts` was not traced (SSC.F163).

## 4. Retirement

- The one-loop `find_loop_conflict` call and its copy of the ring in `find_outline_refusal`.

## 5. Rulings

| # | Question | Ruling |
|---|---|---|
| 1 | Is a spike or a loop crossing at a vertex a known defect with its own note and failing test? | **SSC.D583: no failing test for either.** A crossing takes the new `ambivalent_winding_order`, and a spike stays `outline_touches_itself`. |
| 2 | One-vertex nesting is wrong where that vertex is a second contact: 1,093 of 3,840 rotations of a crossing passed the door, 2,808 of 5,760 loops with no crossing read as crossed, and an inner loop read alike. What replaces it? | **SSC.D586: branch alternation, by orientation tests.** Any crossing on a loop takes `ambivalent_winding_order`. Cancelling lobes stay `outline_without_area`, and the mid-edge figure eight stays `self_intersecting`. |
