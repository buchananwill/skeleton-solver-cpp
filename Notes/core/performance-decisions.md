---
title: "Performance: Fixed Design Decisions"
type: decision-spec
area: core
status: proposed
date: 2026-12-22
part_of: [standalone-solver-roadmap.md]
---

# Performance

This spec traverses node 18, Performance, of the [roadmap](./standalone-solver-roadmap.md), under the
[scope spec](./standalone-solver-scope-decisions.md) ("scope n") and the user's rulings SSC.D413 and SSC.D415 to
SSC.D423. The node times the main sections of the library, derives from the algorithm a lower bound for each timing,
and studies four aims: the price of determinism, architecture, the layering of calculations and predicates, and
vectorisation. **The studies propose, and every change is ruled before it is made.** Its component spec,
[measurement](./performance-measurement-decisions.md) ("measurement n"), fixes the inputs, the tools, `bench` and the
experimental branches. Each fixes declarations (§1, in code blocks) and behaviour (§2, in numbered requirements), and
carries no function bodies.

The C++ was read at `028e612`, and none of it was built or run. *(read)* is a reading of that code, *(interpretation)* a
reading of a ruling, *(documented)* a claim of public documentation, and *(observed)* a read-only look at this machine
on 2026-12-22. §5 holds the open questions, and a decision that rests on one names it.

## 1. Type Roster

**Notes the node delivers, on the feature line (SSC.D420)**

```text
Notes/core/performance-baseline.md            commentary: the audit
Notes/core/performance-lower-bounds.md        technical-reference: the operational analysis
Notes/core/performance-determinism-study.md   commentary: aim 1
Notes/core/performance-architecture-study.md  commentary: aim 2
Notes/core/performance-layering-study.md      commentary: aim 3
Notes/core/performance-vectorisation-study.md commentary: aim 4
```

**A proposal, one row in its study's table**

```text
id               P<aim>.<n>
sections         the sections it touches
change           what would change
gain_clang       on windows_clang
gain_msvc        on windows_msvc
bound            the lower bound it approaches
changed_cases    how many cases move a bit, topology or completeness
amends           the rule or claim it would amend, or none
version_class    patch, minor or major, under scope 57
maintainability  what it costs to maintain
recommendation   make it, do not, or ask
```

## 2. Decisions / Specification

### The node

1. **The node has two pieces of groundwork and four studies**: the baseline audit, the lower-bound analysis, and one
   study for each aim. Each delivers its note in §1.
2. **A study changes nothing in the library.** It may use experimental branches, whose code never merges.
3. **Each study ends in a table of proposals in §1's form**, with no field left blank, so that proposals of different
   aims can be ruled side by side.
4. **The user rules each proposal, and the ruling is a journal decision.** Each recommendation weighs the three
   pillars: raw performance, maintainability and reliability (SSC.D249).
5. **A ruled change gets its own decision spec and lands after node 12**, as a clean change on a `feature/` branch
   (SSC.D415, SSC.D417). A change of output follows scope 49.
6. **The node is complete when three things hold**: every section of decision 11 has its timing beside its bound on
   both cited presets, every proposal has a ruling, and every approved change has merged with its effect on output
   proved or recorded.
7. **This node takes over the faster algorithm and the caches that scope §3 and node 7's spec defer until cost is
   measured.** Node 14 still publishes its size-against-time figure, using this node's harness.

### What may start before node 12

8. **Measuring may start before parity on any section that is production-ready and that no downstream node will
   change** (SSC.D415). Bounds, experiments and study findings about such a section may start with it.
9. **Production-ready means merged to the feature line with its unit's closing verification passed.** It does not wait
   for node 1's gate *(interpretation, question 1)*.
10. **A downstream node will change a section when an unfinished spec, a node's roadmap text or a held change names code
    that the section runs.** An unruled candidate cure does not, and neither does a fusion probe appended to the
    environment check *(interpretation, question 1)*.
11. **Each section starts as this table says**, from the rosters of nodes 7, 8 and 10 and the code at `028e612`
    *(read)*:

    | Section | What it times | Code | May start |
    |---|---|---|---|
    | `primitive` | the kernels of measurement 5 | node 5's sources | now |
    | `environment` | `skeleton_solver::detail::is_fp_environment_supported`, with the number of probes | `fp_environment` | now |
    | `boundary` | `skeleton_solver::detail::prepare_boundary`, and apart its normalisation, canonicalisation, loop relations and outline rules | node 6's sources | now |
    | `measures` | Geometry's three merged measures | `geometry_measures` | now |
    | `initialisation` | `skeleton_solver::detail::make_solver_state` and `skeleton_solver::detail::initialise_wavefront`, the wall bounds included | `solver_state`, `exterior_graph`, `bisection` | when node 7's units 15 to 20 are merged and verified, as they change it |
    | `pricing` | pair pricing, split validation, event order and coincidence, on the first wavefront | `collision`, `split_*`, `arrivals`, `event_order`, `event_precedence`, `coincident_events` | when node 7 is complete; again if the held hypotenuse switch lands (SSC.D314) |
    | `finishing` | `skeleton_solver::detail::find_causality_violations` and `skeleton_solver::detail::denormalise_graph` | `causality_*`, `graph_denormalisation` | when node 7 is complete |
    | `steps` | the driver, layer, handlers, links and births, and pricing within each step | the driver and layer sources | when node 8 is complete, as it changes them |
    | `solve`, `solve_stepped` | the two public solves, and the holed guard apart | the pipeline | when node 8 is complete, as it changes `solve_observed` |
    | `offsets` | node times, the offset projection and strips | node 10's sources | when node 10 is complete, unless node 11's spec changes them |
    | `recursion` | a whole tree, and its share inside solves | node 11's sources | when node 11 is complete |

12. **A figure holds only for the commit it names.** A later change to code that a section runs puts the section back
    on the audit's list.
13. **The measurement spec's work may land before node 12**, because it changes no library code.

### Groundwork 1: the baseline audit

14. **The audit times every section of decision 11 once it may start, on both cited presets**, per family, and per size
    where measurement 4 gives the section a ladder.
15. **Each section is timed from outside with Google Benchmark**, and gets its share of a whole solve once whole solves
    may be timed.
16. **Time inside a step is read from Tracy zones** (SSC.D418), through `bench trace profile_zones`: one zone for each
    of pricing, validation, ordering, resolution, births and links, acceptance, and children.
17. **No zone sits in a per-element primitive.** A zone costs about 2.25 ns *(documented)*, which is about one such
    primitive. Each report gives the zone count and that estimated overhead.
18. **The audit reports each whole's unexplained remainder**: the whole's time less its parts'.
19. **The audit reports work counts beside times**, from `bench bits work_tally`: each `work_kind`, with vertices,
    nodes, edges and steps per case. A tally build is never timed.

### Groundwork 2: the lower-bound analysis

20. **Every timed section, zones included, has three bounds**, so that each gap points at an aim:

    | Bound | What it counts | The gap above it belongs to |
    |---|---|---|
    | as written | every operation the present algorithm must do, in the lanes the timed binary uses, with calls, branches, allocation and cache misses free | measured time over it: aims 1 and 2 |
    | distinct | each distinct value computed once, in those same lanes | as written over it: aim 3 |
    | vector | the distinct work wholly in lanes, of 2 and of 4 doubles | distinct over it: aim 4 |

21. **Each bound states its work as a formula in the case's counts** (vertices, live bisectors per step, steps,
    segments and candidates), then as a number of instructions by class: add or compare, multiply, divide, square root,
    load and store. The audit's tallies check the formulas.
22. **Cycles are the greatest of three floors**: instructions over AMD's published dispatch width for the processor,
    the busiest execution resource, and the longest chain of forced dependencies.
23. **An instruction's cost is the smaller of two figures**: [uops.info](https://uops.info/table.html)'s Zen 2
    measurement and the pinned [llvm-mca](https://llvm.org/docs/CommandGuide/llvm-mca.html)'s `znver2` model. A square
    root's reciprocal throughput is 8.5 cycles measured *(documented)* and 10.0 modelled *(observed)*, and the larger
    would overstate a lower bound.
24. **A latency published only as an upper limit is never used as a lower bound.** Zen 2's root and divide are given as
    at most 20 and 13 cycles *(documented)*, so a chain prices each at its reciprocal throughput.
25. **Time is cycles over the processor's maximum boost clock**, 4.6 GHz on the Ryzen 9 3900X *(documented)*, because
    the 3.8 GHz base clock would give a bound above the true floor.
26. **The slack is the measured median over the bound.** A measured minimum below an as-written bound means the
    analysis or the measurement is wrong, and neither is cited until it is explained.
    *Worked example*: SSC.F115's plain root of squares had a minimum of 1.11 ns per element, vectorised in 2 lanes. The
    root alone bounds it at 8.5 / 2 / 4.6 = 0.92 ns. 1.11 is above that, so the bound is valid and the slack is at
    least 1.20. A scalar bound, 8.5 / 4.6 = 1.85 ns, lies above the measurement, so it is wrong for that binary.
27. **A bound is compared with the binary that was timed.** Its lanes are read from that preset's assembly, and cycles
    and instructions from `bench counters` stand beside it where they exist.
28. **The analysis sets each section's predicted growth with size beside the ladder's**, so that a cost of the
    algorithm's order is told from a constant factor.

### Aim 1: the price of determinism

29. **The deliverable is a price list and a set of offers.** The list gives each mechanism's cost alone and as a share
    of a solve:

    | Mechanism | Compared with |
    |---|---|
    | the guard (precise, no contraction) | no guard and probes answering true, on `fused` (SSC.D422) |
    | the environment check and its probes | no check |
    | the owned hypotenuse | the plain root and `std::hypot` |
    | the owned stable sort, and sorting to take a first | `std::stable_sort`, and a scan for the minimum |
    | ordered containers and insertion order | contiguous and hashed look-ups |
    | out-of-line primitives, which per-source guarding and float-free headers lead to | the unity baseline (question 4) |
    | the last pass over signed zeros and infinities | no pass |

30. **An offer pairs a claim with an input domain**, and the study prices three claims:
    - the same bits on every platform, as scope 47 promises now;
    - the same bits for one platform, compiler and build;
    - the same topology, numbering and completeness, with coordinates within a stated distance.
31. **Each claim is priced with the freedoms it would allow**: contraction, reassociation, reordered reductions and
    platform maths, each alone and together.
32. **The narrower domains studied are coordinate precision on a lattice, least feature clearance in floors, least
    turn, greatest weight ratio and greatest size**, alone and together, as ways to keep the solver from liminal values.
33. **The study measures how near the corpus comes to each threshold**: for each tolerance test, the distribution of
    the value's distance from its bar, and how it moves as the domain narrows.
34. **An offer states six things**: its gain, the cases that change bits, topology or completeness, whether its safety
    is proved or only observed, how a caller learns that an input is outside the domain, the wording of its claim, and
    the rules it would amend (scope 28, 29, 47 or 72).
35. **An observation over a corpus is never reported as a guarantee**, because on tie-heavy input one bit in the last
    place changed topology and completeness (SSC.F27).
36. **Determinism stays permanent until the user amends scope 47 and [CLAUDE.md](../../CLAUDE.md)** (question 8). The
    study itself weakens nothing.

### Aim 2: architecture

37. **The deliverable is an inventory of the hot loops, worst slack first, with a proposal for each worth changing.**
    Each entry gives iterations, branches, mispredictions where counted, allocations and data layout.
38. **Each entry says what could be computed up front so that branching leaves the loop**, with that value's memory and
    the invariant that keeps it valid.
39. **The inventory examines at least these candidates** *(read)*:
    - every bisector's birth scans every wall, with up to two ray intersections each;
    - `is_face_closed` and `find_linked_segments` scan every interior edge, and `find_node_at_point` every node;
    - the collision memo is an ordered map that holds and returns a vector per pair, and a reflex instigator skips it;
    - rank, reflexity, source offset, rate and weight are derived at each read inside the pairing loops;
    - canonicalisation rescans the ring and erases from a vector once per removed vertex;
    - per-pair calls pass variants, optionals and fresh vectors.

### Aim 3: the layers

40. **The deliverable is a map of values against layers.** For every derived value and predicate it gives where it is
    computed, the layers that read it (boundary, initialisation, pricing, validation, ordering, resolution, causality,
    Geometry), evaluations per solve against distinct values, and the layer that could own it.
41. **The map examines at least these candidates** *(read)*:
    - lengths of unit bases recomputed by the sine, lateral-offset and along-ray predicates;
    - a separation normalised and then multiplied by its length again;
    - a wall intersected forward and reversed from one separation;
    - source offsets and birth times recomputed by pricing, validation and ordering;
    - arrivals derived again by causality, and distances to walls by each reader.
42. **Every reuse is classed as same bits or changed bits by digest, never by algebra**: a length that is 1 in
    mathematics need not be 1 in a double.

### Aim 4: vectorisation

43. **The deliverable is an inventory of loops against compilers and targets.** For each loop it gives the lanes
    possible at SSE2, AVX2 and NEON, what clang and MSVC did, from their vectorisation reports and the assembly, the
    reorganisation that would help, and what an ISPC kernel could hold that they conservatively miss.
44. **Each blocker is named by kind**: a call, possible aliasing, an early exit, an array of structs, a root that may
    set `errno`, an order-sensitive reduction, or a NaN or signed-zero rule of `minimum`.
45. **A difference in vectorisation between clang and MSVC is a prime ISPC candidate** (SSC.D422), so that every
    platform vectorises alike.
46. **An ISPC kernel is held to the determinism claim**: no fast maths, FMA disabled, no approximate reciprocal or
    root, no ISPC maths library, and no reduction whose order follows the gang width.
47. **An ISPC kernel's bits are compared across targets** (SSC.D422): `bench bits` gives equal digests on every preset
    and for every instruction set built.
48. **An ISPC proposal prices the ways it could ship** (question 6), because `solver/` is standard library only, builds
    as plain sources with no generated header, and fetches nothing (scope 12, 18, 45):

    | Way | What it would amend |
    |---|---|
    | standard C++ rewritten to the kernel's shape | nothing |
    | ISPC as a build requirement of `solver/` | scope 12, 18 and 45 |
    | generated objects committed per platform | scope 18 and 59, and scope 28, as the kernel is outside the guard |
    | an optional accelerated target outside `solver/` | the API, which needs a seam, and scope 45 if results depend on it |

## 3. Deferred (explicitly out of scope)

- Making a proposed change: that change's own spec, after its ruling and node 12.
- Parcels and the input sanitiser: nodes 15 and 13 write them after parity, and the audit adds each by amendment.
- Multithreading within a solve: none of the four aims asks for it.
- A public cost-estimate function: new API, still open under SSC.D221.

## 4. Retirement

- None in code. Measurement §4 retires the earlier harness draft.

## 5. Questions for the user

| # | Question | Recommendation |
|---|---|---|
| 1 | What do "production-ready" and "will change" mean in SSC.D415? | **Merged and verified, and not named by planned work.** Waiting for node 1's gate, or counting every possible cure and appended fusion probe, would leave almost nothing to measure before parity. |
| 2 | May Google Benchmark v1.10.0 and Tracy v0.15.1, with Tracy's matching viewer binary, be downloaded? | **Yes**, pinned by SHA-256 and for development only. ISPC waits until aim 4 names its first kernel. |
| 3 | May numpy 2.5.4 and scipy 1.18.1 be installed for Google Benchmark's `compare.py`? | **Yes, in an environment of their own under `build/`**, as SSC.D418 chose proven tools for comparisons. Without them a gain would need medians further apart than the spread, which this machine's noise rarely allows (SSC.F115). |
| 4 | May the harness time a unity build of the unmodified sources, though SSC.D416 makes comparisons by directive? | **Yes**: it copies and swaps nothing, and no directive can express it. SSC.F115 found that placement, and not the guard's semantics, costs about 4 times on kernels, so the price list needs it. |
| 5 | May libpfm be installed in WSL, and are Windows counters recorded? | **Install libpfm. Record on Windows only for a gap nothing else explains**, run by you, as recording is expected to need elevation. Decisions still cite the Windows presets' times. |
| 6 | May an ISPC kernel ship in `solver/`? | **Decide per kernel, and prefer standard C++ rewritten to its shape.** ISPC on an experimental branch shows what is reachable. Shipping ISPC itself would amend the promise of standard library only and vendoring by copying alone. |
| 7 | Is the `CLAUDE.md` wording of measurement 47 approved? | **Yes, as quoted there.** |
| 8 | What form may an offer of less determinism take? | **An explicit opt-in only, with today's claim as the default.** The study prices every claim, and scope 47 is amended only when you choose an offer. |
| 9 | Does node 17, the first release, wait for this node? | **No.** It needs none of these gains, and before 1.0 a later change of output raises the minor version (scope 57). |
