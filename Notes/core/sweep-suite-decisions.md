---
title: "Sweep Suite: Fixed Design Decisions"
type: decision-spec
area: core
status: proposed
date: 2026-12-26
part_of: [standalone-solver-roadmap.md]
---

# Sweep Suite

This spec narrows roadmap node 14, Hardening, to the user's sweep (SSC.D604): seeded cases from four generators, a run
sized by a time budget, a growing list of validated seeds and their replay before a release. It fixes declarations (§1)
and behaviour (§2) and carries no bodies. **"(Qn)" marks a recommendation on §5's question n, which the user has not
ruled.** A sweep is one run, a case one input, a check one rule on a result.

| SSC.D604 asks for | Decisions |
|---|---|
| A test that no node lies outside its polygon, against the corpus | 3, 21 |
| Very many cases, cheaply and in parallel; the cost of one with output validations, which no user pays | 1, 7, 30 |
| A budget for a normal check divided by that cost, so that daily work is not halted | 2, 6, 31 |
| Pseudo-random cases from a seed, and another seed on another day | 4, 5, 8 |
| A growing list of seeds validated on solver version X | 9, 37 to 39 |
| Every prior seed re-run before each release, with a much longer time allowed | 40 to 44 |
| Transforms: the same shape in other bits solves or fails as expected | 12, 25, 26 |
| Jittered vertices, especially of exact rectilinear shapes | 11, 13 |
| A feature slid round the perimeter, narrowed to a zero-area sliver, moved along its edge's normal | 14 to 17 |
| Combinations of the three; much richer sweeps, thorough by increments and verifiable en masse | 10, 19, 40 |

## 1. Type Roster

`tests/sweep/sweep_generators.h`, in `skeleton_solver_tests::detail` as are the next two

```cpp
using generator_revision = skeleton_solver::strong_value<struct generator_revision_tag, int>;
using sweep_seed = skeleton_solver::strong_value<struct sweep_seed_tag, std::uint64_t>;
using case_index = skeleton_solver::strong_value<struct case_index_tag, std::uint64_t>;
enum class case_family { transformed, jittered, feature_moved, combined };
enum class feature_move { slid, narrowed, moved_along_normal };
using x_axis_image = skeleton_solver::strong_value<struct x_axis_image_tag, skeleton_solver::vector2>;
using y_axis_image = skeleton_solver::strong_value<struct y_axis_image_tag, skeleton_solver::vector2>;
using origin_image = skeleton_solver::strong_value<struct origin_image_tag, skeleton_solver::vector2>;
struct frame_map { x_axis_image x_axis; y_axis_image y_axis; origin_image origin; };
struct related_input { skeleton_solver_oracle::case_input input; frame_map to_case; }; // compared by decision 26
struct sweep_case { case_family family{}; std::optional<feature_move> move;
                    skeleton_solver_oracle::case_input input; std::optional<related_input> related; };
[[nodiscard]] sweep_case make_sweep_case(generator_revision revision, sweep_seed seed, case_index index);
```

`tests/sweep/sweep_checks.h`

```cpp
enum class input_closeness { clear, nearly_collinear, within_floor, crossing }; // decision 25
[[nodiscard]] input_closeness classify_input(skeleton_solver_oracle::case_input const& input);
[[nodiscard]] std::vector<std::string> find_sweep_breaches(sweep_case const& swept,
                                                           skeleton_solver::stepped_solve_outcome const& outcome);
```

`tests/solve_shape_invariants.h`

```cpp
[[nodiscard]] std::vector<std::string> find_containment_breaches(skeleton_solver_oracle::case_input const& input,
    skeleton_solver::solve_result const& result); // decision 21, shared with the corpus's test
[[nodiscard]] std::vector<std::string> find_shape_breaches(skeleton_solver_oracle::case_input const& input,
    skeleton_solver::solve_result const& result); // decisions 22 to 24
```

`Scripts/sweep.py`

```python
class SweepId(NamedTuple):    # written <revision>.<seed>.<count>
    revision: int; seed: int; count: int
class BudgetRow(NamedTuple):  # a line of tests/sweep_budget.txt; the cost is wall time over cases, run in parallel
    preset: str; budget_seconds: int; nanoseconds_per_case: int; measured_at: str
class SeedRow(NamedTuple):    # a line of tests/sweep_seeds.txt; the digests cover the cases in index order
    sweep: SweepId; input_digest: str; version: str; commit: str; host: str; validated: bool; outcome_digest: str
```

**Programs, operations, files and tests**

```text
skeleton_solver_sweep run <revision> <seed> <first> <count>   a line per case: both digests, family, move, breaches
skeleton_solver_sweep show <revision> <seed> <index>          that case's input, as a case file the demo opens
python Scripts/dev.py sweep | sweep measure <count> | sweep replay <id>|all | sweep record
Scripts/hosts.py    Roster gains `sweep: tuple[str, ...]`, the two presets of today's sweep
build/sweep/        never committed: each run's lines, failing inputs and waiting row
skeleton.solve_containment.<case>, skeleton.sweep.<feature>, skeleton.sweep_exhibit.<name>
```

## 2. Decisions / Specification

### Where it lives, seeds and count

1. **The sweep is test code and tooling alone**: nothing enters `solver/`, so no user pays for a check.
2. **The user's "CI" lands on the local `dev.py sweep`** (Q1), run daily and beside a unit's `verify`, as CI is deferred
   (scope 42). It is outside the manifest, the suites' figure and the verdicts of `verify` and `gate`.
3. **The corpus's containment test does not wait for node 14** (SSC.D605): it lands with the porch correction, a row for
   each returned graph, complete or not, and for holed cases as node 8 makes them solvable.
4. **A case depends on generator revision, seed and index alone**, so no machine, worker count or larger count changes
   it, and a sweep's id is revision, seed and count.
5. **Today's seed is the UTC date as `YYYYMMDD`**, read once at the start, so days differ and a day repeats.
6. **A count is the preset's budget (Q2) over its committed cost per case, rounded down**, never a clock's cut. The id
   carries the reference preset's count, and the sanitised preset runs as many of the first cases as its own count.
7. **The cost is measured by `sweep measure`, with generation, related solves and every check included**. SSC.F185 has
   about 0.67 ms a case on linux_gcc and 41 ms sanitised, one thread each, with file reading and today's checks. The new
   checks and the scaling over threads are unmeasured.
8. **Generation has the same bits everywhere**: `std::mt19937_64`, `std::seed_seq`, no standard distribution, only IEEE
   basic operations, square root and powers of two under the floating-point guard, and a turn from a rational.
9. **A listed generator revision is never edited or deleted**: a change is a new revision, and a replay whose input
   digest differs from the list's fails. The checks are not frozen with it.

### The four families

10. **The four families take equal shares by index**, as do the three moves within theirs.
11. **Bases are small exact rectilinear literals of the revision**: square, rectangle, L, T, U, plus, stair and a square
    with a hole, each also under unequal weights.
12. **A transform is one map over every vertex**: translation, scale over the accepted extent, any turn, mirror or
    renumbering, perhaps then three decimals or float32 (SSC.F176), its rounding moving no vertex by over the floor.
13. **A jitter moves a vertex, every vertex independently, or a whole wall along its normal**, the last staying
    rectilinear, as the step between collinear walls does (SSC.F183).
14. **A feature is a porch or a notch on any wall, a hole's included**, and each position is solved in its own right.
15. **Slid: its position is drawn round the whole perimeter**, both exact ends of each wall included, none by symmetry.
16. **Narrowed: its width goes down through the floor to exact zero**, the zero-area sliver.
17. **Moved along the host edge's normal: its depth goes outwards, through exact zero, and inwards**.
18. **Small magnitudes are drawn by binary exponent, exact zero too**, so the band from 1e-8 to 2e-8 is hit (SSC.F184).
19. **A combined case takes two or all three**, in the order feature, jitter, transform.

### What correct is

20. **No upstream or parity result is consulted**: a returned result passes `find_unsoundness`, so an incomplete one
    fails, `find_unsettled_doubles`, and 21 to 24, which are absolute under either reading of nearly collinear walls.
21. **Containment**: no node is outside the outline or inside a hole, beyond the tests' `rounding_bar`.
22. **Crossing**: no arc leaves the polygon and no two cross or overlap, by more than the floor.
23. **Tiling**: each wall's face is simple and wound as the polygon, their areas sum to its area within floor times
    perimeter, and with equal weights each is monotone along its wall, against SSC.F183's collapsed segment.
24. **Locus**: a node is at one offset time, within the floor, from every wall that its edges name as parents, and an
    arc between walls of one direction is square to them, taken from the input and never from the stored basis: equal
    time alone sees none of SSC.F186's 186 failures, as every point between such walls passes it.
25. **The expected outcome comes from the input before the solve**, in unit space, exact duplicates and collinear
    vertices dropped, by the first row that holds. To "fail as expected" is a refusal named here (Q9).

    | `input_closeness` | The input | Expected |
    |---|---|---|
    | `crossing` | non-adjacent walls cross by more than the floor | one of the refusals below |
    | `within_floor` | a vertex is at most the floor from a wall it does not end | sound, or one of those refusals |
    | `nearly_collinear` | a vertex is off another wall's line by above 0 and at most the floor | sound |
    | `clear` | any other | sound |

    They are `self_intersecting`, `outline_touches_itself`, `outline_without_area` and `ambivalent_winding_order`.
26. **The metamorphic relation of each generator is this**, "same skeleton" being nodes within the floor and equal arcs,
    after mapping and welding.

    | Case | Against | Must hold beside the checks |
    |---|---|---|
    | transformed, or combined with a transform | itself untransformed | the same outcome, unless `within_floor` |
    | the same, both `clear` | the same | the same skeleton too |
    | moved along the normal to exactly 0 | the bare host | the same skeleton |
    | jittered, slid, narrowed | none | nothing: a skeleton may change discontinuously (SSC.F184), but see 27 |
27. **SSC.D603 adds one relation when its spec confirms it** (Q8): walls stepped by at most the floor give step zero's
    skeleton, and nothing is said beyond the floor. On the issue's porch, at 1/1024 to unit space, a step of 1e-4 is
    9.8e-8, within 1e-6: the node at 250 is required, though today's exact 150 is right by arithmetic. A step of 1e-2 is
    9.8e-6, beyond it: the checks alone apply.
28. **These checks prove a skeleton wrong and never right** (Q10): matching no reference is no failure, as 371 valid
    skeletons did not (SSC.F186). Containment sees 24 of 186 proved failures, and 89 are beyond the floor. Adoption
    reports the share all the checks see of that family, and requires that both exhibits and the band of [the porch's
    issue](./ISSUE-collinear-walls-lost-collapse.md) fail. Whether they do is unmeasured.
29. **The suite is itself tested**: `skeleton.sweep` holds each revision's digests and a planted breach for each check,
    `tooling` tests the script, and a check that fails a green corpus case goes to the lead, never loosened to pass.

### A run and a failure

30. **Cases run in parallel as processes over index ranges**, each with its own environment (SSC.F96), so that a crash
    or timeout names its range.
31. **Today's presets are the host's reference and its sanitised closing preset**, equal by bits where both ran.
32. **`FAIL` is any failing case, crash, timeout or differing bit**. It outranks `INCOMPLETE`, which is a part not run
    or a tree not clean on one commit at both ends (SSC.D578).
33. **A verdict is reproduced by commit and id**: both are printed first, and `sweep replay <id>` reads no date.
34. **Every failing index is kept in `build/sweep/` and counted by family, move and check**, with each group's first
    input saved. None is waived by pattern, region or count.
35. **Each distinct defect becomes an issue note and a red `sweep_exhibit` row of literal bits** (SSC.D10), so the
    manifest's list stays exact whatever the day.
36. **While defects are known, a failing case stops a merge if it passes at the merge base** under the same id (Q3).

### The list of seeds

37. **A sweep or replay that ran whole on a clean tree, failed or not, leaves a waiting row under `build/` and writes no
    tracked file**, so it makes neither itself nor `verify` nor `gate` `INCOMPLETE`. A dirty run leaves none.
38. **`sweep record` alone appends waiting rows of commits in `HEAD`'s history, to be committed apart**: a row names the
    commit judged, and none is edited or removed.
39. **`validated` is no failing case on any preset run, at that version and commit** (Q4). A failed seed stays listed.

### Before a release

40. **`sweep replay all` runs every listed id whole before every release, node 17's first too**, without a budget, on
    the presets of Q7, which must agree by bits.
41. **The replay's commit has the release's version and changelog**, and only the list's rows separate it from the tag.
42. **A seed ever validated must pass**, and one never validated ships only on the user's ruling of each failing case by
    id and index, under an issue note (Q5).
43. **A deliberate change of output is judged by today's checks** (Q6): a changed digest needs the changelog's entry and
    the version step of scope 57 and 69 to 72.
44. **A deliberate change of refusal amends 25 by a cited decision before the replay**, and no generator, seed or count.
45. **The implementing change words `CLAUDE.md`'s rows for `sweep` with the user**.

## 3. Deferred (explicitly out of scope)

- The porch's cure and any wider reading of SSC.D603: the correction's spec.
- Shrinking a failing case: id, index and file reproduce it with less machinery.
- Hostile bytes, Parcels, the sanitiser, size against time: node 14's other work.
- Hosted CI and a scheduler: scope §3, and either would run this operation.

## 5. Questions for the user

| # | Question, then its options | Recommended |
|---|---|---|
| 1 | What is "a normal CI check" where there is no CI? | (a): `verify` stays reproducible |
| | (a) a daily operation; (b) a stage of `verify`, varying by day; (c) that, seeded by commit | |
| 2 | What budget per preset? By SSC.F185, a thread-minute is about 90,000 cases, 1,500 sanitised. | (a) |
| | (a) you name it once the full cost is measured; (b) you name seconds now | |
| 3 | What stops a merge while known defects fail sweeps? | (a): catches regressions, costs a second run |
| | (a) a case that passes at the merge base; (b) nothing until node 14's cures; (c) any failure | |
| 4 | What is "fully validated" while defects are known? | (a): though the list may hold none for a while |
| | (a) no failing case; (b) none but cases listed one by one under issue notes | |
| 5 | May a release have a failing seed? | (a): node 14 owes a ruling on each known red |
| | (a) only one never validated, each failing case ruled by you; (b) none | |
| 6 | What must a replay match after a deliberate change of output? | (a): a seed validates correctness |
| | (a) today's checks, with the change in the changelog; (b) old bits, unless the release is breaking | |
| 7 | Where does a release's replay run? ARM64's emulated cost is unmeasured. | (a): every platform |
| | (a) windows_msvc, linux_gcc, linux_arm64_gcc and one sanitised preset; (b) all fifteen | |
| 8 | When is SSC.D603 a relation, as you said "I think"? | (a): it changes 1,217 valid results of 4,000 (SSC.F186) |
| | (a) when the correction's spec confirms it; (b) now; (c) never, taking either reading (needs 10) | |
| 9 | Is an incomplete result near the floor "failing as expected"? | (a): SSC.D10 |
| | (a) no, only a named refusal is; (b) yes | |
| 10 | Is an exact reference needed, as SSC.F184's scratch one was? | (a): least machinery, with the gap stated |
| | (a) decide on decision 28's measurement; (b) build one for a sample; (c) for every case | |
