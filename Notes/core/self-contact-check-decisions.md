---
title: "Self-Contact Check: Fixed Design Decisions"
type: decision-spec
area: core
status: iterating
date: 2026-12-26
part_of: [standalone-solver-roadmap.md]
---

# Self-Contact Check

This spec is the contract for one small unit: the check that decides whether an outline that touches itself is solved or
refused. It asks one exact question of the prepared ring, do two of its edges share a point (SSC.D610). If none do, the
outline is open and is attempted, however narrow. If some do, a loop that separates the outside is solved, and a pinch,
a zero-width spike or a crossing is refused by name, with the place. It fixes declarations (§1) and behaviour (§2),
without function bodies.

"Scope n" is the [scope spec](./standalone-solver-scope-decisions.md), "boundary n" the
[boundary spec](./boundary-decisions.md), "proof n" the [boundary proof](./boundary-proof-decisions.md) and `DIFF-nn` a
row of the [register](./difference-register.md). Upstream is read at the pin `6ae0121`. *(measured)* marks a figure of
decision 43. **Only the user approves this spec. §5 lists the rulings it carries and the three choices that are new in
it.**

## 1. Type Roster

**`solver/include/skeleton_solver/input_refusal.h`, in namespace `skeleton_solver`.**

```cpp
enum class refusal_kind
{
    too_few_vertices, non_finite_vertex, weight_count, weight_not_finite_positive, weight_ratio,
    weight_change_without_corner, mis_wound_loop, loop_conflict,
    self_intersecting, outline_touches_itself, outline_without_area,
    invalid_option, input_too_large, unsupported_floating_point_environment,
    extent_out_of_range,
    ambivalent_winding_order, // new, last (scope 76): a loop crossing itself where it touches
};

using other_edge_index = strong_value<struct other_edge_index_tag, input_edge_index>; // new

struct input_refusal
{
    refusal_kind kind{};
    std::optional<loop_index> loop;
    std::optional<std::variant<input_vertex_index, input_edge_index>> index; // a weight's edge, or the first of two
    std::string detail;                                                      // for people; not a contract
    std::optional<other_edge_index> other; // new, last: the second edge, where two edges meet
};
```

**`solver/src/shared_point.h`, new, in namespace `skeleton_solver::detail`.**

```cpp
// Exact: closed segments, no tolerance, and right for every finite double.
[[nodiscard]] bool do_edges_share_point(segment first, segment second);
```

**`solver/src/loop_crossing.h`, in namespace `skeleton_solver::detail`.**

```cpp
struct edge_pair // was: loop_crossing
{
    first_edge_index first;
    second_edge_index second;
};
[[nodiscard]] std::optional<edge_pair> find_first_crossing(std::span<vector2 const> ring,
                                                           perceptual_floor_length floor);
```

**`solver/src/outline_contact.h`, new, in namespace `skeleton_solver::detail`.**

```cpp
inline constexpr int contacts_per_vertex = 4; // decision 31

struct outline_refusal
{
    refusal_kind kind{};
    std::optional<edge_pair> edges; // of the prepared ring; none for outline_without_area
};

// Empty for a ring with no contact, and for one whose every contact separates the outside.
[[nodiscard]] std::optional<outline_refusal> find_contact_refusal(std::span<vector2 const> ring,
                                                                  perceptual_floor_length floor);
```

**`solver/src/outline_rules.h`, in namespace `skeleton_solver::detail`.**

```cpp
// was: returned std::optional<refusal_kind>
[[nodiscard]] std::optional<outline_refusal> find_outline_refusal(std::span<vector2 const> outline,
                                                                  perceptual_floor_length floor);
```

**`solver/src/refusal.h`, in namespace `skeleton_solver::detail`.**

```cpp
struct refusal_place
{
    std::optional<loop_index> loop;
    decltype(input_refusal::index) index;
    decltype(input_refusal::other) other; // new
};
```

**`solver/src/loop_relations.h`**: one declaration moves here from the top of `loop_relations.cpp`, unchanged.

```cpp
[[nodiscard]] bool are_neighbouring_edges(first_edge_index first, second_edge_index second, ring_size count);
```

**`skeleton_solver_oracle/outline_predicate.h`, in the boundary reader.**

```cpp
enum class outline_predicate {
    crossing, degenerate, zero_perimeter, contact, contact_open, contact_ambivalent }; // in this order
```

**`tests/boundary_rows.h`.**

```cpp
// was: returned deviation. Empty where the outline meets contact alone and the check passes it.
[[nodiscard]] std::optional<deviation> place_outline(std::vector<skeleton_solver_oracle::outline_predicate> const& holding);
```

**The places that name every kind or print a refusal's place:**

- `solver/src/refusal.cpp` — decision 21's two sentences.
- `demo/drawing/src/spellings.cpp` — the new kind's spelling.
- `demo/drawing/src/report_lines.cpp`, `demo/drawing/src/input_elements.cpp` — both edges, named and marked.
- `tools/oracle_reader/src/result_names.h` — `refusal_names`, from 15 entries to 16.
- `tests/headless_demo_report_tests.cpp` — `refusal_spellings`, from 15 entries to 16.
- `solver/CHANGELOG.md` — decision 29's lines.
- `solver/src/loop_crossing.cpp`, `tests/numeric_planar_evaluations.cpp`, `tests/numeric_pun_checks.cpp` — `edge_pair`'s
  name, with no change of behaviour.

`tests/oracle/cases/contact_check/` — the parity family of decision 37.

[ISSUE-window-box-gap-band.md](./ISSUE-window-box-gap-band.md) — the note the known reds of decision 54 name.

## 2. Decisions / Specification

### The rule

1. **`find_outline_refusal`'s third rule becomes `find_contact_refusal`**, in the place the one-loop
    `find_loop_conflict` call holds today, so `self_intersecting` and `outline_without_area` still run first.
2. **A contact is two edges of the prepared ring that share no vertex index and share a point** by
   `do_edges_share_point`. No tolerance takes part: touching and past are contacts, and any gap is none (SSC.D606,
   SSC.D607).
3. **Each contact is read, by ascending first edge and then second, as one of four: crossing, no area, opposite or
   pinch.**
4. **The first crossing read ends the walk as `ambivalent_winding_order`**, over every other reading, because a cure for
    a pinch would not solve a loop that crosses.
5. **With no crossing, the first contact read as no area or pinch makes it `outline_touches_itself`.**
6. **With no contact, or with every contact opposite, `find_contact_refusal` is empty and the outline is solved as
   upstream solves it.**

### Reading one contact

7. **The contact point is one vertex of the pair**: the endpoint of least distance to the other edge, in the order first
   edge's start, its end, second edge's start, its end, by strict `<`, so the earliest wins a tie.
8. **Alternation is asked first, so a crossing is never read by its area or winding.**
9. **Otherwise the contact splits the ring into two sub-rings, each a run of the ring's vertices followed by the contact
   point**: vertices `i + 1` to `j`, and `j + 1` to `i`, cyclically, for edges `i < j`, keeping any coincident vertex.
10. **A contact reads no area where `is_degenerate_ring` holds of either sub-ring or either's perimeter is zero**, the
    outline rule's own test. It is only ever asked of edges that share a point, so an open feature is attempted however
    thin (SSC.D607), and repeated vertices at a zero noise floor stay refused.
11. **Otherwise it reads opposite where one `compute_signed_area` is negative and the other positive, and pinch where
    both have one sign.**

### Alternation

12. **Each edge of the pair carries one branch of the loop through the contact point, and each branch has two rays, back
    along the ring and forward along it.** Alternation reads these four rays and nothing else.
13. **At an edge's interior the rays run to the edge's own two ends**: where neither end of the edge lies within the
    floor of the contact point, the branch passes straight through it.
14. **At a vertex the rays walk the ring, one each way, from the end of the edge within the floor of the contact
    point**, and each stops at the first vertex not within the floor of it, by `compute_distance` and strict `<`.
15. **So direction at a contact comes only from vertices at or past the floor**: a repeated vertex and a sub-floor edge
    set none. The floor chooses which reading a contact has and never whether there is a contact.
16. **Two rays of different branches coincide where they point the same way, `dot > 0`, and the nearer far point lies
    within the floor of the segment from the contact point to the farther one**, by `compute_distance_to_segment`, so no
    angle tolerance is added.
17. **Coincident rays are a run, and a run counts as one point**: the origin moves to the nearer far point, each ray
    walks on past the floor of the new origin, and this repeats until the rays no longer coincide.
18. **Where the two walks meet, the loop has doubled back on itself and the contact reads no crossing**: that is a
    spike, which then reads no area.
19. **The four rays alternate where they take branches in turn going round the point, read by orientation alone.** "`u`
    before `w` going widdershins from `d`" is the half-plane of `u` and `w` by `cross(d, ·)`, with a zero cross on the
    far side counted in the upper half, and otherwise `cross(u, w) > 0`. No angle is computed.
    - With no run: the second branch's rays lie one before and one after the first branch's forward ray, going from its
      back ray.
    - With one run, from the contact point to the run's end: the two rays left at the contact point in order from the
      run's direction, then the two at its end in order from the direction back along it, must take turns.
    - With two runs, the contact lying inside a shared stretch: the two rays at each end, each in order from the
      direction towards the other end, must take turns.
20. **Worked examples**, a negative area being clockwise (boundary 29):

    | Loop | The two edges | Reading |
    |---|---|---|
    | (0,0) (0,10) (4,10) (5,6) (3,6) (3,2) (7,2) (7,6) (5,6) (6,10) (10,10) (10,0) | meet at (5,6) | ring +16, rest -96, opposite: **solved** |
    | (0,0) (0,-10) (-10,-10) (-10,0) (0,0) (4,1) (4,4) (1,4) | meet at (0,0) | branches take turns, crossing: **`ambivalent_winding_order`** |
    | (0,0) (-10,-2) (-12,10) (0,18) (12,10) (10,-2) (0,0) (-3,4) (0,8) (3,4) | meet at (0,0) | branches take turns, crossing: **`ambivalent_winding_order`** |
    | (0,0) (0,10) (10,10) (10,0) (6,0) (5,10) (4,0) | the tip is on the wall at (5,10) | both negative, pinch: **`outline_touches_itself`** |
    | (0,0) (0,10) (5,10) (5,4) (5,10) (10,10) (10,0) | overlap from (5,4) to (5,10) | no area: **`outline_touches_itself`** |
    | (0,0) (0,10) (4.999999,10) (5,5) (5.000001,10) (10,10) (10,0) | none share a point, though 2.5e-7 apart | no contact: **solved** |

### The kinds, and what a refusal says

21. **Two `detail` sentences are fixed, and are patch to change (scope 74).** `ambivalent_winding_order`: "The outline
    crosses itself where it touches, so its winding has more than one reading; say which is meant."
    `outline_touches_itself` becomes "The outline touches itself, to within rounding.", as preparation's rounding can
    close a gap (SSC.D610).
22. **An inside pinch and a zero-width spike are `outline_touches_itself`, as the solve's contract and with no failing
    test** (SSC.D607, SSC.D608), and `ambivalent_winding_order` has none either, as no one result is correct (SSC.D583).
23. **`outline_without_area` stays a test of the whole ring and runs first** (SSC.D44), whether or not it touches: a
    crossing whose lobes cancel stays that kind, as (0,0) (-10,6) (-10,-4) (0,0) (10,5) (10,-5) does, and so does an
    open outline thinner overall than the floor *(measured)*.
24. **A crossing that `find_first_crossing` finds stays `self_intersecting` (DIFF-02)**, as does one whose branches run
    straight through a vertex, which canonicalisation removes: (0,0) (0,-10) (-10,-10) (-10,0) (0,0) (4,0) (4,4) (0,4)
    *(measured)*. Where that kind ends is candidate DIFF-74, for after parity.
25. **A refusal that two edges cause says where** (new in this spec): `self_intersecting`, `outline_touches_itself` and
    `ambivalent_winding_order` carry `loop` 0, the first edge in `index` as an `input_edge_index` and the second in
    `other`. The pair is the one whose reading ended or decided the walk. Each is the caller's edge, being the least
    caller index that the loop's map sends to that prepared edge, so canonicalisation and reversal are seen through.
    `outline_without_area` names the loop alone.
26. **The rule reads winding relatively and alternation as a cyclic order, so it does not depend on the winding
    policy.**
27. **Weights are not read.**
28. **A holed input is untouched** (boundary 41): upstream's `loop-conflict` still refuses by the floor there, so a hole
    a gap under the floor from a wall is refused where the same gap within one outline is attempted.
29. **`solver/CHANGELOG.md` gains lines under `0.1.0-dev`.** API: `refusal_kind::ambivalent_winding_order`,
    `other_edge_index` and `input_refusal::other`, the last marked breaking as an appended field. Output: an outline is
    refused for self-contact only where two prepared edges share a point and do not separate the outside; a crossing at
    a contact takes the new kind; the three kinds of decision 25 name their edges; and decision 21's sentence. They cite
    SSC.D576, SSC.D583, SSC.D586, SSC.D606 to SSC.D608 and SSC.D610.
30. **`find_loop_conflict` is unchanged and still serves holed inputs.**
31. **The check is quadratic in the ring's vertices** (CSAFE.R24; new in this spec): every pair of edges is asked once,
    and at most `contacts_per_vertex` times the vertex count of contacts are read, each in linear time. One contact more
    ends the walk as `outline_touches_itself`, naming the first refusing pair, or that contact if none refused yet. No
    outline measured reached the limit but the star of rings built to reach it *(measured)*. It can misname an outline
    that visits one point about eight times or more.
32. **The solve does not change**: an outline that is attempted reaches the ported path and follows upstream, its
    failures included, registered corrections apart (scope 25, SSC.D602).
33. **Nothing is repaired here**: splitting a pinch, and solving both lobes of a crossing with a warning, are the
    caller's explicit choices at node 13's sanitiser (SSC.D583, SSC.D608).

### The tests

34. **The exporter writes a second word after `contact` in a case's `outline` line**, `contact_open` where the check
    passes the outline and `contact_ambivalent` where a contact crosses, computed by its own implementation of this rule
    with the shared point in integer arithmetic, so the reader is an independent check of the C++. `contact` keeps its
    meaning, upstream's contact within the floor.
35. **Two committed rows change**: `near_contact_below_1` and `near_contact_below_2` are tips short of the wall, so they
    become `outline 2 contact contact_open` and move from `skeleton.boundary.diff_03.*` to `skeleton.boundary.oracle.*`
    in the manifest. `pinch_touching` is exact and stays `outline 1 contact` *(measured)*. The format's version stays 1.
36. **[tests/boundary_rows.cpp](../../tests/boundary_rows.cpp) changes in two places.** `place_outline`: `contact` with
    `contact_open` returns empty and runs as `skeleton.boundary.oracle.<id>`, `contact` with `contact_ambivalent` is
    `diff_03` with `ambivalent_winding_order`, and `contact` alone stays `diff_03` with `outline_touches_itself`. The
    `diff_02` and `diff_03` rows of decision 25's kinds expect their two edges.
37. **The parity check gains the family `contact_check`, 32 single-loop cases, compared with upstream by bits, sound or
    not**: 6 keyholes vertex on vertex and 6 vertex on edge, 2 two-ring, 2 chained, 2 corridors, 2 rectilinear, 2 open
    slits, 2 weighted, 2 under `as_given`, 2 notch tips short of the wall, 2 waists and decision 54's 2.
    [Single-loop proof](./single-loop-proof-decisions.md) decision 5, which bars outline predicates from the export, now
    excepts `contact_open`.
38. **`outline_rules` gains these rows**, each with its `for_solve` row, and proof 55's table names them.
    - Prepared: `keyhole_vertex_vertex`, `keyhole_vertex_edge`, `keyhole_two_rings`, `keyhole_corridor`,
      `keyhole_gap_below_floor`, `notch_short_below_floor`, `notch_short_few_units`, `notch_in_band`, `slit_open`,
      `slot_open`, `spike_open` and `crossing_misread_open`, the exhibit of SSC.F190.
    - `diff_03` as `outline_touches_itself`: `pinch_two_lobes`, `pinch_and_keyhole`, `pinch_dumbbell`, `pinch_exact`,
      `notch_past_few_units`, `notch_past_below_floor` and `spike_inward`.
    - `diff_03` as `ambivalent_winding_order`: `crossing_at_vertex`, `crossing_on_edge`, `crossing_shared_run`,
      `crossing_inner_loop` and `crossing_and_pinch`.
39. **The data is about 0.5 MB, inferred from today's cases, within SSC.D535's limit of 3 MB**, and the export reports
    the true figure before it lands. **The export waits on SSC.D528**, and the unit merges only with the family green.
40. **An inside pinch has no red test** (SSC.D608). The two [exhibits](./inside-pinch-sanitiser-exhibits.md) are exit
    tests of node 13's sanitiser.
41. **The `diff_03` rows of an inside pinch are green on the contract and pin no defect** (SSC.D608).
42. **Hand rows named `skeleton.boundary.contact_check.<shape>` test the rule before the export, through
    `prepare_boundary`**: decision 20's six, decision 23's and 24's, repeated vertices, a corridor, a shared run each
    way, a tip one unit in the last place short, on and past, and a star of rings at decision 31's limit. Each holds
    under a quarter turn, a half turn, a mirror, a reversal and a renumbering, with the same caller edges named where
    the view keeps their order.

### What was measured

43. **The rule as written was run over 39,523 outlines**, in script on upstream's preparation at the pin, Node 22.24,
    2026-12-26 (SSC.F194). This library has not run it.

    | Family | Outlines | Attempted | Touches | Other refusal |
    |---|---|---|---|---|
    | Waists, open | 5,117 | 5,117 | 0 | 0 |
    | Waists, touching | 301 | 0 | 301 | 0 |
    | Slits and narrowed features, open | 5,300 | 5,300 | 0 | 0 |
    | Narrowed to zero width | 400 | 0 | 400 | 0 |
    | Notch tips, exactly on in the caller's numbers | 658 | 105 | 553 | 0 |
    | Notch tips, short | 1,798 | 1,512 | 286 | 0 |
    | Notch tips, past | 1,444 | 185 | 1,259 | 0 |
    | Notch tips, seeded apart | 500 | 292 | 208 | 0 |
    | Keyholes of five forms | 1,900 | 1,900 | 0 | 0 |
    | Corridors | 600 | 600 | 0 | 0 |
    | A keyhole and a pinch; two pinches | 600 | 300 | 300 | 0 |
    | Lobes; spikes in and out | 900 | 0 | 900 | 0 |
    | Random, open within the floor | 20,000 | 19,837 | 45 | 117 without area, 1 crossing |
    | The first five of decision 20 | 5 | 1 | 2 | 2 ambivalent |

    - No ring that is open once prepared is refused for contact. 107 are refused as without area, by decision 23.
    - No kind changed under a quarter turn, a half turn, a mirror, a reversal, a renumbering or a scale by 2^20.
    - Of 35,149 attempted, none is proved a silent failure by SSC.F186's rules. 1,230 say they failed, and 186 are
      proved wrong with a flag and are still complete, which is node 14's to close (SSC.D609).
    - The most contacts on an attempted outline was 0.64 a vertex, against the limit of 4. A star of rings at 400
      vertices takes 49 ms in the script with the limit, and at 196 takes 23 ms against 134 without it.

### The exact question

44. **Exact is exact in the prepared ring's own numbers, in unit space** (SSC.D610): the numbers the solve solves, so
    the check and the solve cannot disagree about what touches.
45. **`do_edges_share_point` has the sign of each orientation exactly, for every finite double, subnormals included**,
    from basic IEEE operations under the floating-point guard, with no fused operation and no wider type. It takes its
    method from the published error-free transformations, cited in its source.
46. **Its test is vectors made in integer arithmetic**: points on, one unit in the last place either side and far from a
    segment, collinear overlaps, shared ends, zero-length edges, and magnitudes down to subnormals. The plain
    error-free sum was right on 2,000,000 signs down to 2^-440 and wrong near subnormals *(measured)*, so the vectors
    must reach them.
47. **A shared end, a vertex resting on an edge, a proper crossing and a collinear overlap all share a point**, so
    touching and past need no test of their own and no side is computed.
48. **A shape meant to touch is attempted or refused by how it rounded, and that is accepted** (SSC.D606): no bar holds
    its answer under rotation on translated, float32 or rounded input (SSC.F187).
49. **Preparation can close or open a gap of a few roundoffs, or under the floor where it removes a vertex, and the
    check follows it** (SSC.D610). The first is refused with decision 21's sentence and the second attempted.
50. **A keyhole is solved whether it touches or is past by under the floor**, as both of its readings are opposite
    (SSC.D576): each of 2,428 was attempted and none was proved wrong *(measured)*.
51. **A crossing is read only of edges that share a point**, so branches that merely approach inside the floor are no
    crossing (SSC.F190).
52. **The floor has two uses left in the check**: a sub-ring's area bar, and how far a ray walks for its direction.
    Neither can make a contact.

### The band

53. **The failure band near 1e-8 of a side is upstream's, and the check passes it**: a tip short of the wall by 1e-8 to
    under 2e-8 in unit perpendicular distance solves with causality violations or fails a step.
    [Its issue](./ISSUE-window-box-gap-band.md) holds the trace. This library reproduces it until it is ruled a
    correction or parity passes (scope 25).
54. **Two tests of the correct result are added to the manifest as `known_red Notes/core/ISSUE-window-box-gap-band.md`,
    in the check's unit** (SSC.D10), with no skip or expected failure, each asserting a complete result with no
    diagnostic and the maximum offset within 1e-6:
    - `skeleton.solve_contact.gap_band.causality`: (38,-12) (-4,-36) (-30,-18) (-32,14)
      (16.999999618965294,-23.999999333189265) (4,32) (28,24), maximum offset 11.88366.
    - `skeleton.solve_contact.gap_band.step_failure`: (32,-12) (8,-30) (-8,-34) (-32,-14)
      (29.999999240930535,0.9999998832200825) (-34,20) (-10,38) (8,30) (28,14), maximum offset 12.51742.

## 3. Deferred (explicitly out of scope)

- The cure of a pinch, and any repair: node 13's sanitiser (SSC.D608, DIFF-73).
- A flat slot's end under the floor becoming a point: canonicalisation's question, node 13's and the user's (SSC.F189).
- Closing "solved and wrong": node 14 (SSC.D609).
- Where `self_intersecting` ends and `ambivalent_winding_order` begins: DIFF-74, after parity (SSC.D586).
- Contact between loops, and the edges of a `loop_conflict`: scope §3 and upstream's rule (decision 28).

## 4. Retirement

- The one-loop `find_loop_conflict` call and its copy of the ring in `find_outline_refusal`.
- The name `loop_crossing`, for `edge_pair`.

## 5. Rulings, and what approval rules

| Ruled by the user | What it fixed |
|---|---|
| SSC.D576 | A contact that separates the outside is solved; one that pinches the inside is refused by name. |
| SSC.D583 | A crossing at a contact is returned to the caller by its own kind, with no failing test. |
| SSC.D586 | Branches that alternate tell a crossing from the rest. Cancelling lobes and the mid-edge figure eight keep their kinds. |
| SSC.D588, SSC.D606 | An inside pinch is refused only at exact contact or past it, and exact is zero, with no bar. |
| SSC.D607 | "No area" refuses only at exact contact. |
| SSC.D608 | The refusal of a pinch is the contract, and the sanitiser is the cure. |
| SSC.D610 | One exact question on the prepared ring: do the two edges share a point. |

**New here, and ruled only by approving this spec:**

| | The choice | Its cost |
|---|---|---|
| N1 | Refusals say where: both edges, in the caller's numbering (decision 25). | A field appended to `input_refusal`, breaking before 1.0, and boundary 8 amended. |
| N2 | At most 4 contacts a vertex are read, so the check is quadratic (decision 31). | An outline visiting one point about eight times or more can be refused, or refused under the less specific kind. |
| N3 | The sentence "The outline touches itself, to within rounding." (decision 21). | None but the wording, which is no contract. |
