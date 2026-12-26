---
title: "Self-Contact Check: Fixed Design Decisions"
type: decision-spec
area: core
status: approved
date: 2026-12-24
part_of: [standalone-solver-roadmap.md]
---

# Self-Contact Check

This spec is the contract for one small unit, which applies three of the user's rulings in
[the journal](./standalone-solver-journal-14.md). SSC.D576: an outline whose contact separates the outside is solved,
following upstream, and a contact that pinches the inside stays refused by name until it is cured. SSC.D583: a loop that
crosses itself at a contact is returned to the caller by its own kind. SSC.D586: branch alternation tells them apart.
SSC.D588: an inside pinch is refused only at exact contact. It lands behind node 8's second wave (H9, H10 and H11) and ahead of node 11's code. It fixes the declarations (§1) and the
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

**`solver/src/tolerance_constants.h`.**

```cpp
inline constexpr double exact_contact_bar = 4 * unit_roundoff;  // new: decision 45, SSC.D588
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
    crossing, degenerate, zero_perimeter, contact, contact_open, contact_ambivalent };  // in this order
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

`tests/oracle/cases/contact_check/` — the parity family of decision 37.

[ISSUE-inside-pinch-refused.md](./ISSUE-inside-pinch-refused.md) — the note the known reds of decision 40 name.

[ISSUE-window-box-gap-band.md](./ISSUE-window-box-gap-band.md) — the note the known reds of decision 54 name.

## 2. Decisions / Specification

### The rule

1. **`find_outline_refusal`'s third rule becomes `find_contact_refusal`**, in the place the `find_loop_conflict` call
   holds today, so `self_intersecting` and `outline_without_area` still run first and the refusal keeps loop 0 and no
   index.
2. **A contact is a pair of edges `i < j` of the ring that share no vertex and pass `are_edges_in_contact`**, which is
   upstream's `edgesTouch` strictly below the perceptual floor, so this unit adds no tolerance and leaves the test of
   what touches where scope 21 put it.
3. **Every contact is read, in `findContact`'s order, each as one of five: crossing, no area, opposite, short or pinch**,
   and the first crossing ends the walk.
4. **Any crossing on the loop makes it `ambivalent_winding_order`**, over every other reading, because a cure for a pinch
   would not solve a loop that crosses.
5. **With no crossing, any contact with no area or a pinch makes it `outline_touches_itself`.**
6. **With every contact opposite or short, `find_contact_refusal` is empty and the outline is solved.** The first contact alone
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
11. **Otherwise one `compute_signed_area` negative and the other positive reads opposite, and both of a sign is alike,
    which decisions 44 to 49 read as short or a pinch.**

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
    | (0,0) (0,10) (10,10) (10,0) (6,0) (5,10) (4,0) | (5,10) | (6,0) (4,0); (0,10) (10,10): no turns | both negative, alike, distance 0: a pinch: **`outline_touches_itself`** |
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
25. **A contact within the floor and not exact is still a contact, and what it means depends on its reading** (SSC.D588):
    opposite is solved, alternation crosses, no area is refused, and alike is a pinch only at exact contact or past the
    other branch (decisions 44 to 49). The refusal of a tip short of the wall, which SSC.D576 held, is withdrawn: upstream
    is clean on 2,200 of 2,200 outside the band.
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

34. **The exporter writes a second word after `contact` in a case's `outline` line**, `contact_open` where the check
    passes every contact and `contact_ambivalent` where a contact crosses, computed by its own implementation of
    this rule on upstream's primitives, so the reader is an independent check of the C++.
35. **Two committed rows change**: `near_contact_below_1` and `near_contact_below_2` are tips short of the wall, so they
    become `outline 2 contact contact_open` and move from `skeleton.boundary.diff_03.*` to `skeleton.boundary.oracle.*` in
    the manifest. `pinch_touching` is exact and stays `outline 1 contact`, and no corpus case meets the contact rule. The
    format's version stays 1.
36. **`place_outline` in [tests/boundary_rows.cpp](../../tests/boundary_rows.cpp) is the only row logic that changes**:
    `contact` with `contact_open` returns empty and the row runs as `skeleton.boundary.oracle.<id>`, `contact` with
    `contact_ambivalent` is `diff_03` with `ambivalent_winding_order`, and `contact` alone stays `diff_03` with
    `outline_touches_itself`. So `add_corpus_row` and the record tests take the optional.
37. **The parity check gains the family `contact_check`, 32 single-loop cases, compared with upstream by bits, sound or
    not**: 6 vertex on vertex and 6 vertex on edge from SSC.F162's seeds, 2 two-ring, 2 chained, 2 corridors, 2
    rectilinear, 2 keyholes within the floor, 2 weighted of which 1 fails, 2 under `as_given`, which fail, 2 notch tips
    short of the wall, 2 waists, and decision 54's 2 in the band, which fail.
    [Single-loop proof](./single-loop-proof-decisions.md) decision 5, which bars outline predicates from the export, now
    excepts `contact_open`.
38. **`outline_rules` gains these rows**, each with its `for_solve` row, and proof 55's table names them:
    `keyhole_vertex_vertex`, `keyhole_vertex_edge`, `keyhole_two_rings`, `keyhole_corridor` and
    `keyhole_gap_below_floor`, `notch_short_below_floor`, `notch_short_few_units` and `notch_in_band`, prepared;
    `pinch_two_lobes`, `pinch_and_keyhole`, `pinch_dumbbell`, `pinch_within_bar`, `notch_past_few_units`,
    `notch_past_below_floor` and `spike_inward`, each `diff_03` as `outline_touches_itself`; `crossing_at_vertex`, `crossing_on_edge`, `crossing_shared_run`,
    `crossing_inner_loop`, `crossing_and_pinch` and `crossing_resting`, each `diff_03` as `ambivalent_winding_order`. The
    three existing rows stay as they are.
39. **The data is about 0.5 MB, inferred from today's cases at 5 to 7 KB for 8 to 12 vertices and 1 KB of boundary row,
    within SSC.D535's limit of 3 MB**, and the export reports the true figure before it lands. **The export waits on
    SSC.D528**: it runs here once the Linux export has matched `tests/oracle`, and otherwise on Windows with its data
    returned by bundle. The unit merges only with the family green, so it waits with it.
40. **Two tests of the correct result are added to the manifest as `known_red Notes/core/ISSUE-inside-pinch-refused.md`,
    in the unit that lands the check** (SSC.D10), with no skip or expected failure. Each asserts that `solve_skeleton`
    returns a complete result with no blocking diagnostic and the maximum offset below within 1e-12:
    - `skeleton.solve_contact.inside_pinch.two_lobes`: (0,0) (-8,-6) (-8,6) (0,0) (8,6) (8,-6), maximum offset 3, each
      lobe being a triangle of area 48 and semi-perimeter 16.
    - `skeleton.solve_contact.inside_pinch.notch_tip`: (38,-12) (-4,-36) (-30,-18) (-32,14) (17,-24) (4,32) (28,24),
      maximum offset the greater of its two pieces' when solved alone, 11.883661706000668 *(measured)*.
41. **The `diff_03` rows of an inside pinch are not pins of the defect**: a refusal by name is the deviation the register
    holds until the cure, and the cure turns those rows and the reds over together, as CLAUDE.md's figure then requires.
42. **Hand rows named `skeleton.boundary.contact_check.<shape>` hold decision 20's five examples, decision 10's repeated
    vertex, decision 23's cancelling lobes, decision 24's straight crossing, a corridor, a shared run each way, a tip short,
    exact and past by a few units, and a waist either way**, read
    through `prepare_boundary`, so the rule has a test before the export, and each holds under a rotation and a mirror.

### What was measured

43. **All figures are upstream at the pin, on Node 22.24, with the check run as written here in scratch scripts of this
    unit's writer, 2026-12-24.** Limits: star-shaped or rectilinear shapes; completeness and maximum offset rather than
    skeletons compared; this library's solver not run on them. Every shape was read in twelve more views, six rotations
    each also mirrored, and no shape in the table changed its kind in any view. A gap "by floors" is along the tip's line,
    scaled by the shape's own exponent, and "unit" is unit space.

    | Family | Shapes | The check | Clean on upstream |
    |---|---|---|---|
    | Vertex on vertex, vertex on edge, outside | 1,000 | solved | 1,000 |
    | Two rings on the wall; a ring on a ring | 600 | solved | 600 |
    | Corridor of shared wall, 0, 1 and 3 mid-points | 900 | solved | 900 |
    | Rectilinear keyhole; shared run, not crossed | 600 | solved | 600 |
    | Keyhole, gap under the floor, 0.01 to 0.9 floors | 1,600 | solved 1,595; 3 `self_intersecting`; 2 crossing, from the generator's unfiltered shapes | all 1,595 |
    | Keyhole tip moved the other way by half a floor | 200 | solved | 200 |
    | Notch tip exactly on the far wall | 500 | touches | 212 |
    | Notch tip short by 0.01 to 0.9 floors | 800 | solved | 800 |
    | Notch tip short by 1e-15 to 1e-10 and 5e-9 unit | 1,000 | solved | 1,000 |
    | Notch tip short by 1.05e-8, 1.2e-8 and 1.5e-8 unit, in or near the band | 600 | solved | 34, 38, 154 of 200 each |
    | Notch tip short by 1.9e-8 and 1e-7 unit | 400 | solved | 400 |
    | Notch tip past the wall by 1e-15 to 5e-7 unit | 1,200 | touches | 0 |
    | Notch tip past the wall by 9e-7 unit | 200 | touches 171, `self_intersecting` 29 | 0 |
    | A ring and a notch tip moved short of the wall | 100 | solved | 100 |
    | One ring and one notch tip; two notch tips, exact | 600 | touches | 219 |
    | Two lobes at a corner; two lobes on a shared run | 700 | touches | 0 |
    | A waist or a bridge, exact or within the bar | 600 | touches | 210 |
    | A waist or a bridge, short by 1e-8 to 0.45 floors | 800 | solved | 800 |
    | A waist or a bridge, overlapping by 1e-13 to 0.45 floors | 1,200 | touches | 0 |
    | Spike inward, outward | 600 | touches | 0, 29 |
    | Ring resting its far corner on the wall, three forms, grid | 5,760 | touches | 0 of 120 unrotated |
    | Crossing at a vertex, on an edge, like-sized lobes | 900 | ambivalent | 0 |
    | Crossing in a pocket; a chain of three lobes; an inner loop wound alike | 250 | ambivalent | 0 |
    | Crossing and a ring, a notch tip or a spike | 300 | ambivalent | 0 |
    | Crossing on a shared run, 0 and 2 mid-points | 400 | ambivalent | 0 |
    | Crossing resting on the wall, two forms, grid | 3,840 | ambivalent | 0 of 80 unrotated |

    The grid is 40 shapes by 24 rotations, each mirrored. Outside the band's three rows, every shape the check solves at unit
    weight and `normalise` is clean on upstream, 8,195 of 8,195. A reversed keyhole under `as_given` also reads solved, 200
    of 200. On all 500 exact notch tips both pieces are clean, and on the 212 whose whole solve is clean the whole's maximum
    offset is within 2.3e-16 of the greater piece's, in unit space.

### Exact contact

44. **An alike contact is an inside pinch only at exact contact or past it** (SSC.D588): below the floor and short of the
    wall, the contact reads short, the check passes it, and the solve follows upstream, its failures included.
45. **Exact means the pair's least distance of decision 7 is at most `detail::exact_contact_bar`, 4 units of roundoff,
    about 4.44e-16**, read on the prepared ring in unit space, where the check reads everything else, so normalisation's
    rounding is inside the reading and the caller's scale is not. A contact this wide is needed because an oblique wall has
    no exact midpoint: a tip placed on it lies up to 2.24 units off over 13 views, and is on neither side reliably.
46. **The bar falls where upstream's failures stop** *(measured)*: a tip short by under 1 unit is clean 4,348 of 4,681, by 1 to
    2 units 4,270 of 4,276, and by 2 units or more all 12,130. So the sweep's rows at 5e-17 and 1e-16 of a side, about half a
    unit and one, are exact and refused, where upstream is clean 263 and 298 of 300; the row at 5e-16, about 5 units, reads
    short. That small loss is what keeps the kind from turning with rotation.
47. **Past the bar, the floor does not decide the side: the contact point's side of the other branch does.** A tip on the
    interior side reads short, and any other reads past and stays `outline_touches_itself`, whose figures are 0 clean of
    1,400 past the wall and 0 of 1,200 overlapping *(measured)*. This can be done cleanly: no shape in the table turned.
48. **The other branch for that test runs through the foot of the contact point on the other edge.** Its apex is the end
    of that edge where the foot lies within the floor of it, and the foot otherwise; its back ray walks from the edge's
    start and its forward ray from the edge's end, each to the first vertex not within the floor of the apex.
49. **The interior side is the widdershins sector from the back ray to the forward ray on a clockwise ring**, and the
    widdershins sector from the forward ray to the back ray on a widdershins one, by decision 19's "before" alone. Worked
    example: the clockwise ring (0,0) (0,10) (10,10) (10,0) (6,0) (5,y) (4,0) travels its wall from (0,10) to (10,10), so the
    back ray points along -x and the forward along +x, and going widdershins from -x passes -y before +x. A tip at
    (5,9.999), whose direction from the apex is -y, lies in the sector and is short; a tip at (5,10.001) lies outside it and
    is past.
50. **A keyhole does not read exact**: an opposite contact is solved at any gap under the floor, as SSC.D588 amends only the
    pinch, and upstream is clean on every one (decision 43).
51. **A crossing still reads within the floor, because nothing else can**: `find_first_crossing` forgives a crossing within
    the floor of an edge's end, and rays that alternate round a sub-floor neighbourhood mean the branches do cross inside
    it, so the reading is a fact and not a tolerance. A sub-ring with no area also reads by its floor-scaled bar, unchanged.
52. **Two limits are stated, not cured.** Far from the origin the input has no exact contact to read: the notch tips translated
    by 1e6 read 134 touches and 66 solved of 200, by which side their coordinates fell. And at a gap equal to the floor, to
    within rounding, the contact test itself flips: a waist overlapping by 1.00 floors reads `outline_touches_itself` in 531
    views and `ambivalent_winding_order` in 514 of 1,045, both refused, where this rule changed nothing; at 0.90 floors no
    view turns *(measured)*.

### The band

53. **The failure band near 1e-8 of a side is upstream's, and the check passes it**: a tip short of the wall by 1e-8 to under
    2e-8 in unit perpendicular distance solves with causality violations or fails a step, by the space between
    `HELD_SIMULTANEITY_WINDOW` and `ARITHMETIC_SAME_POINT_BOX`. It follows unit space, and
    [its issue](./ISSUE-window-box-gap-band.md) holds the trace. This library reproduces it until parity (scope 25).
54. **Two tests of the correct result are added to the manifest as `known_red Notes/core/ISSUE-window-box-gap-band.md`, in
    the check's unit** (SSC.D10), with no skip or expected failure, each asserting a complete result with no
    diagnostic and the maximum offset within 1e-6:
    - `skeleton.solve_contact.gap_band.causality`: (38,-12) (-4,-36) (-30,-18) (-32,14) (16.999999618965294,-23.999999333189265)
      (4,32) (28,24), maximum offset 11.88366.
    - `skeleton.solve_contact.gap_band.step_failure`: (32,-12) (8,-30) (-8,-34) (-32,-14)
      (29.999999240930535,0.9999998832200825) (-34,20) (-10,38) (8,30) (28,14), maximum offset 12.51742.
55. **The sweep and the spec's earlier 800 of 800 agree once both are read as a perpendicular unit distance** *(measured)*.
    The 800 held the tip at 0.01, 0.1, 0.5 and 0.9 floors along its line, which is 7.6e-9 to 9.99999e-9, then 7.6e-8 upward,
    perpendicular: its closest row stops just under the band, and no row lands in it. The sweep's fraction of a side lands
    in it: at 9e-9 of a side, the tip is at 1e-8 or more perpendicular on exactly the 98 shapes of 300 that fail.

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
| 3 | An inside pinch below the floor is refused at a real parity cost. Does it stay refused? | **SSC.D588: refused only at exact contact.** Below the floor and not touching, the solve follows upstream, its failures included, and the band near 1e-8 of a side is a known defect with its note and failing tests. |
| 2 | One-vertex nesting is wrong where that vertex is a second contact: 1,093 of 3,840 rotations of a crossing passed the check, 2,808 of 5,760 loops with no crossing read as crossed, and an inner loop read alike. What replaces it? | **SSC.D586: branch alternation, by orientation tests.** Any crossing on a loop takes `ambivalent_winding_order`. Cancelling lobes stay `outline_without_area`, and the mid-edge figure eight stays `self_intersecting`. |
