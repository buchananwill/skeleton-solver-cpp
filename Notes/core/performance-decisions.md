---
title: "Performance: Fixed Design Decisions"
type: decision-spec
area: core
status: approved
date: 2026-12-22
part_of: [standalone-solver-roadmap.md]
---

# Performance

This spec traverses node 18, Performance, of the [roadmap](./standalone-solver-roadmap.md), under the
[scope spec](./standalone-solver-scope-decisions.md) ("scope n") and the user's rulings SSC.D413, SSC.D415 to SSC.D423
and SSC.D429 to SSC.D438. The node times the main sections of the library, derives from the algorithm a lower bound for
each timing, and studies four aims: the price of determinism, architecture, the layering of calculations and predicates,
and vectorisation. **The studies propose, and every change is ruled before it is made.** The spec also fixes how an ISPC
kernel ships in a vendored `solver/`, and adds none. Its component spec,
[measurement](./performance-measurement-decisions.md) ("measurement n"), fixes the inputs, the tools, `bench` and the
experimental branches. Each fixes declarations (§1, in code blocks) and behaviour (§2, in numbered requirements), and
carries no function bodies.

The C++ was read at `028e612`, and none of it was built or run. *(read)* is a reading of that code, *(documented)* a
claim of public documentation, and *(observed)* a read-only look at this machine on 2026-12-22. ISPC's documentation is
its [user guide](https://github.com/ispc/ispc/blob/v1.32.0/docs/ispc.rst) and
[example](https://github.com/ispc/ispc/blob/v1.32.0/examples/cpu/simple/simple.cpp) at v1.32.0.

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

**ISPC kernels in `solver/`, created with the first kernel and not by this node's groundwork (SSC.D434, SSC.D435)**

```text
solver/kernels/                        all that is ISPC's, and no .cpp file; the folder may be deleted
solver/kernels/<kernel>.ispc           one kernel and its probe
solver/kernels/kernel_declarations.h   the hand-written declarations
solver/src/ispc_kernels.h              the one include of either form of declarations
solver/src/<owner>.cpp                 the kernel's plain C++ and the choice between the two
SKELETON_SOLVER_ISPC                   the one switch: a macro, and a CMake option of that name
SKELETON_SOLVER_ISPC_DECLARATIONS      optional macro: the quoted name of a host's header of generated declarations
```

`solver/kernels/kernel_declarations.h`

```cpp
#pragma once

#include <cstdint>

namespace ispc // the namespace of a header that ISPC generates
{
extern "C"
{
// For each kernel, this shape, with as many pointers and sizes as it needs:
// void skeleton_solver_<kernel>(double const* input, double* output, std::int32_t count);
// void skeleton_solver_<kernel>_probe(double const* operands, std::int32_t* passes, std::int32_t count);
}
}
```

`solver/src/ispc_kernels.h`

```cpp
#pragma once

#if defined(SKELETON_SOLVER_ISPC) && SKELETON_SOLVER_ISPC
#if defined(SKELETON_SOLVER_ISPC_DECLARATIONS)
#include SKELETON_SOLVER_ISPC_DECLARATIONS
#else
#include "../kernels/kernel_declarations.h"
#endif
#endif
```

`solver/CMakeLists.txt` gains

```cmake
option(SKELETON_SOLVER_ISPC "Build the ISPC kernels in place of their plain C++" OFF)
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
5. **A ruled change gets its own decision spec and lands after node 17, the first release**, as a clean change on a
   `feature/` branch (SSC.D415, SSC.D417, SSC.D438): release first, optimise after. A change of output follows scope
   49, and before 1.0 it raises the minor version (scope 57).
6. **The node is complete when three things hold**: every section of decision 12 has its final timing beside its bound
   on both cited presets, every proposal has a ruling, and every approved change has merged with its effect on output
   proved or recorded.
7. **This node takes over the faster algorithm and the caches that scope §3 and node 7's spec defer until cost is
   measured.**
8. **The first release waits for no part of this node** (SSC.D438). Node 14, which comes before it, may use this node's
   harness for its size-against-time figure and does not wait for it.

### What may start before node 12

9. **Measuring may start before parity on any section that is production-ready and that no downstream node will
   change** (SSC.D415). Bounds, experiments and study findings about such a section may start with it.
   **Set aside by SSC.D624: no action on node 18 before node 12 exits.**
10. **Production-ready means merged to the feature line with its unit's closing verification passed** (SSC.D429). It
    does not wait for node 1's gate.
11. **A downstream node will change a section when planned work names code that the section runs** (SSC.D429): an
    unfinished spec, a node's roadmap text or a held change. An unruled candidate cure does not, and neither does a
    fusion probe appended to the environment check.
12. **Each section starts as this table says**, from the rosters of nodes 7, 8 and 10 and the code at `028e612`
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
    | `solve`, `solve_stepped` | the two public solves, and the holed guard apart | the pipeline | single loops provisionally when node 7 is complete (SSC.D429); all inputs when node 8 is complete, as it changes `solve_observed` |
    | `offsets` | node times, the offset projection and strips | node 10's sources | when node 10 is complete, unless node 11's spec changes them |
    | `recursion` | a whole tree, and its share inside solves | node 11's sources | when node 11 is complete |

13. **Whole solves of inputs without holes are also timed once node 7 is complete, provisionally** (SSC.D429), although
    node 8 will change their code. Their figures and shares are marked provisional wherever they appear, and never count
    as a section's final timing.
14. **Provisional whole solves are retimed when node 8 is complete** (SSC.D429), with both figures side by side. The
    user expects no dramatic shift, so if there is one the audit finds out why and records it before citing the new
    figure.
15. **A figure holds only for the commit it names.** A later change to code that a section runs puts the section back
    on the audit's list.
16. **The measurement spec's work may land before node 12**, because it changes no library code.

### Groundwork 1: the baseline audit

17. **The audit times every section of decision 12 once it may start, on both cited presets**, per family, and per size
    where measurement 4 gives the section a ladder.
18. **Each section is timed from outside with Google Benchmark**, and gets its share of a whole solve once whole solves
    may be timed.
19. **Time inside a step is read from Tracy zones** (SSC.D418), through `bench trace profile_zones`: one zone for each
    of pricing, validation, ordering, resolution, births and links, acceptance, and children.
20. **No zone sits in a per-element primitive.** A zone costs about 2.25 ns *(documented)*, which is about one such
    primitive. Each report gives the zone count and that estimated overhead.
21. **The audit reports each whole's unexplained remainder**: the whole's time less its parts'.
22. **The audit reports work counts beside times**, from `bench bits work_tally`: each `work_kind`, with vertices,
    nodes, edges and steps per case. A tally build is never timed.

### Groundwork 2: the lower-bound analysis

23. **Every timed section, zones included, has three bounds**, so that each gap points at an aim:

    | Bound | What it counts | The gap above it belongs to |
    |---|---|---|
    | as written | every operation the present algorithm must do, in the lanes the timed binary uses, with calls, branches, allocation and cache misses free | measured time over it: aims 1 and 2 |
    | distinct | each distinct value computed once, in those same lanes | as written over it: aim 3 |
    | vector | the distinct work wholly in lanes, of 2 and of 4 doubles | distinct over it: aim 4 |

24. **Each bound states its work as a formula in the case's counts** (vertices, live bisectors per step, steps,
    segments and candidates), then as a number of instructions by class: add or compare, multiply, divide, square root,
    load and store. The audit's tallies check the formulas.
25. **Cycles are the greatest of three floors**: instructions over AMD's published dispatch width for the processor,
    the busiest execution resource, and the longest chain of forced dependencies.
26. **An instruction's cost is the smaller of two figures**: [uops.info](https://uops.info/table.html)'s Zen 2
    measurement and the pinned [llvm-mca](https://llvm.org/docs/CommandGuide/llvm-mca.html)'s `znver2` model. A square
    root's reciprocal throughput is 8.5 cycles measured *(documented)* and 10.0 modelled *(observed)*, and the larger
    would overstate a lower bound.
27. **A latency published only as an upper limit is never used as a lower bound.** Zen 2's root and divide are given as
    at most 20 and 13 cycles *(documented)*, so a chain prices each at its reciprocal throughput.
28. **Time is cycles over the processor's maximum boost clock**, 4.6 GHz on the Ryzen 9 3900X *(documented)*, because
    the 3.8 GHz base clock would give a bound above the true floor.
29. **The slack is the measured median over the bound.** A measured minimum below an as-written bound means the
    analysis or the measurement is wrong, and neither is cited until it is explained.
    *Worked example*: SSC.F115's plain root of squares had a minimum of 1.11 ns per element, vectorised in 2 lanes. The
    root alone bounds it at 8.5 / 2 / 4.6 = 0.92 ns. 1.11 is above that, so the bound is valid and the slack is at
    least 1.20. A scalar bound, 8.5 / 4.6 = 1.85 ns, lies above the measurement, so it is wrong for that binary.
30. **A bound is compared with the binary that was timed.** Its lanes are read from that preset's assembly, and cycles
    and instructions from `bench counters` stand beside it where they exist.
31. **The analysis sets each section's predicted growth with size beside the ladder's**, so that a cost of the
    algorithm's order is told from a constant factor.

### Aim 1: the price of determinism

32. **The deliverable is a price list and a set of offers.** The list gives each mechanism's cost alone and as a share
    of a solve:

    | Mechanism | Compared with |
    |---|---|
    | the guard (precise, no contraction) | no guard and probes answering true, on `fused` (SSC.D422) |
    | the environment check and its probes | no check |
    | the owned hypotenuse | the plain root and `std::hypot` |
    | the owned stable sort, and sorting to take a first | `std::stable_sort`, and a scan for the minimum |
    | ordered containers and insertion order | contiguous and hashed look-ups |
    | out-of-line primitives, which per-source guarding and float-free headers lead to | the unity baseline (SSC.D432) |
    | the last pass over signed zeros and infinities | no pass |

33. **An offer pairs a claim with an input domain**, and the study prices three claims:
    - the same bits on every platform, as scope 47 promises now;
    - the same bits for one platform, compiler and build;
    - the same topology, numbering and completeness, with coordinates within a stated distance.
34. **Each claim is priced with the freedoms it would allow**: contraction, reassociation, reordered reductions and
    platform maths, each alone and together.
35. **The narrower domains studied are coordinate precision on a lattice, least feature clearance in floors, least
    turn, greatest weight ratio and greatest size**, alone and together, as ways to keep the solver from liminal values.
36. **The study measures how near the corpus comes to each threshold**: for each tolerance test, the distribution of
    the value's distance from its bar, and how it moves as the domain narrows.
37. **An offer states seven things**: its gain, the cases that change bits, topology or completeness, whether its safety
    is proved or only observed, how a caller opts in, how a caller learns that an input is outside the domain, the
    wording of its claim, and the rules it would amend (scope 28, 29, 47 or 72).
38. **An observation over a corpus is never reported as a guarantee**, because on tie-heavy input one bit in the last
    place changed topology and completeness (SSC.F27).
39. **Every offer of less determinism is an explicit opt-in, with today's claim as the default** (SSC.D437).
40. **Determinism stays permanent until the user chooses an offer and amends scope 47 and
    [CLAUDE.md](../../CLAUDE.md).** The study itself weakens nothing.
41. **The study tests the user's expectation that relaxing determinism wins little that a unity build does not**
    (SSC.D437), which rests on the algorithm being cubic overall and made of serialised ordering decisions. It sets
    each claim's gain beside the unity baseline's on the same cases and ladder, with the measured growth and the share
    of time spent ordering, and reports the result whichever way it falls.

### Aim 2: architecture

42. **The deliverable is an inventory of the hot loops, worst slack first, with a proposal for each worth changing.**
    Each entry gives iterations, branches, mispredictions where counted, allocations and data layout.
43. **Each entry says what could be computed up front so that branching leaves the loop**, with that value's memory and
    the invariant that keeps it valid.
44. **The inventory examines at least these candidates** *(read)*:
    - every bisector's birth scans every wall, with up to two ray intersections each;
    - `is_face_closed` and `find_linked_segments` scan every interior edge, and `find_node_at_point` every node;
    - the collision memo is an ordered map that holds and returns a vector per pair, and a reflex instigator skips it;
    - rank, reflexity, source offset, rate and weight are derived at each read inside the pairing loops;
    - canonicalisation rescans the ring and erases from a vector once per removed vertex;
    - per-pair calls pass variants, optionals and fresh vectors.

### Aim 3: the layers

45. **The deliverable is a map of values against layers.** For every derived value and predicate it gives where it is
    computed, the layers that read it (boundary, initialisation, pricing, validation, ordering, resolution, causality,
    Geometry), evaluations per solve against distinct values, and the layer that could own it.
46. **The map examines at least these candidates** *(read)*:
    - lengths of unit bases recomputed by the sine, lateral-offset and along-ray predicates;
    - a separation normalised and then multiplied by its length again;
    - a wall intersected forward and reversed from one separation;
    - source offsets and birth times recomputed by pricing, validation and ordering;
    - arrivals derived again by causality, and distances to walls by each reader.
47. **Every reuse is classed as same bits or changed bits by digest, never by algebra**: a length that is 1 in
    mathematics need not be 1 in a double.

### Aim 4: vectorisation

48. **The deliverable is an inventory of loops against compilers and targets.** For each loop it gives the lanes
    possible at SSE2, AVX2 and NEON, what clang and MSVC did, from their vectorisation reports and the assembly, the
    reorganisation that would help, and what an ISPC kernel could hold that they conservatively miss.
49. **Each blocker is named by kind**: a call, possible aliasing, an early exit, an array of structs, a root that may
    set `errno`, an order-sensitive reduction, or a NaN or signed-zero rule of `minimum`.
50. **A difference in vectorisation between clang and MSVC is a prime ISPC candidate** (SSC.D422), so that every
    platform vectorises alike.
51. **An ISPC kernel is held to the determinism claim**: no fast maths, FMA disabled, no approximate reciprocal or
    root, no ISPC maths library, and no reduction whose order follows the gang width.
52. **An ISPC kernel's bits are compared across targets** (SSC.D422): `bench bits` gives equal digests on every preset
    and for every instruction set built.
53. **An ISPC proposal prices the kernel against plain C++ rewritten to its shape**, because that C++ ships in either
    case and is all that a default build gets (SSC.D434).
54. **ISPC is not downloaded until the study names a first kernel** (SSC.D430).

### Vendoring ISPC kernels

55. **An ISPC kernel may ship inside `solver/`** (SSC.D434), once its own proposal is ruled. The rules under this
    heading bind each such kernel, and this spec adds none.
56. **Plain C++ stays for every kernel and defines its bits** (SSC.D434). It compiles with the switch on and off, so a
    kernel can always be removed and always be compared.
57. **Everything that is ISPC's sits in `solver/kernels/`, which holds no `.cpp` file and may be deleted** (SSC.D434).
    With the switch off neither `solver/CMakeLists.txt` nor a source in `solver/src` reads it, so a build from those
    sources never meets it.
58. **One switch, `SKELETON_SOLVER_ISPC`, turns every kernel on, and there is no switch per kernel** (SSC.D434). A
    value of 1 is on, and undefined or 0 is off.
59. **Off is the absence of any setting.** No file in `solver/` turns the switch on, and neither an installed ISPC nor
    the folder's presence does, so a copy compiles out of the box as standard C++ with nothing to switch off or
    download (SSC.D434).
60. **No public header reads either kernel macro**, so code that calls the library compiles the same in both forms.
61. **One private function per kernel chooses between it and its plain C++**, and no caller of that function reads the
    switch.
62. **A kernel's interface takes only pointers to built-in types and sizes as `std::int32_t`, and returns nothing**
    (SSC.D435), because a struct, enum or library type would be declared again by a generated header.
63. **Every exported name begins `skeleton_solver_`**, because C linkage ignores namespaces, so any other name could
    clash with one of the host's.
64. **The hand-written declarations sit in namespace `ispc`**, which ISPC's example opens after including its
    generated header *(documented)*, so that no call changes when a host swaps one for the other.
65. **With the switch on, the hand-written declarations are the default**, so a host needs no generated header to use
    the kernels.
66. **`SKELETON_SOLVER_ISPC_DECLARATIONS` drops the hand-written declarations** (SSC.D435): it names one header of the
    host's, included in their place, which includes what the host's build generated. The library then never reads
    `kernel_declarations.h`, so the two cannot conflict and that file may be deleted, and it assumes no name for a
    generated file.

    | `SKELETON_SOLVER_ISPC` | `SKELETON_SOLVER_ISPC_DECLARATIONS` | What runs | What declares it |
    |---|---|---|---|
    | undefined or 0 | either | plain C++ | nothing in `kernels/` is read |
    | 1 | undefined | the kernels | `kernel_declarations.h` |
    | 1 | a quoted header name | the kernels | that header alone |

67. **That macro's include is the include-form check's one exception**, made by the first kernel's change, because the
    check refuses an include that names no literal.
68. **A CMake host that has ISPC switches on by the option**, which sets the macro and adds the kernels with their
    options and targets. A host that links from a higher directory also enables the ISPC language
    there, as [CMake requires](https://cmake.org/cmake/help/v3.24/command/enable_language.html) *(documented)*.
69. **A host without CMake switches on in three steps**: compile every `kernels/*.ispc` with one set of options, link
    the objects, and define `SKELETON_SOLVER_ISPC=1`. No kernel has options of its own.
70. **That one set of options has `--opt=disable-fma`, no fast-math option and a named list of targets that includes
    each platform's baseline**, because ISPC otherwise targets the most capable instruction set of the building machine
    *(documented)*.
71. **Each kernel source exports a probe of fusion, reassociation and approximated division**, which the environment
    check of its layer runs when the switch is on, refusing as for an unsupported environment. ISPC's guide gives
    options for these and no pragma *(documented)*, and a host may compile a kernel with options of its own. Tests show
    each probe failing under each option it guards against.
72. **A kernel needs no runtime from the host**: it launches no task, prints and asserts nothing, calls nothing back
    and has no mutable global state (scope 15). The first kernel's spec checks ISPC's dispatcher against the same rule
    before a build has several targets.
73. **Both forms give identical bits, tested with the switch on and off** (SSC.D434), on every supported platform,
    compiler and shipped instruction set: the suites, `bench bits`'s digests and the pictures. Each kernel is also
    compared with its plain C++ over NaN, signed zeros, subnormals and every length up to twice its widest gang.
74. **The tests also build against headers that ISPC itself generates** (SSC.D435), through the swap macro, and one
    test source includes both forms, so that a hand-written declaration that differs fails to compile.
75. **The layering gate also builds and calls a copy of `solver/` with `kernels/` deleted and no switch set**, with no
    ISPC compiler offered to it (scope 46).
76. **The vendoring guide and the changelog carry the switch, the swap, the options and the targets**, and every kernel
    added, removed or changed in signature has an upgrade step, because a host that compiles or declares kernels must
    follow it (scope 58).
77. **Scope 12, 18 and 45 are reworded when the first kernel is adopted** (SSC.D434). That kernel's proposal also lists
    scope 11, 28 and 62 under `amends`, for the second language, for kernels that cannot guard themselves in source and
    for the namespace `ispc`.

## 3. Deferred (explicitly out of scope)

- Making a proposed change: that change's own spec, after its ruling and the first release.
- The first kernel, its target list and the presets that build it: that kernel's spec fixes them.
- How a host's build system finds kernels and generates headers: the user checks it downstream (SSC.D435, scope 39).
- Parcels and the input sanitiser: nodes 15 and 13 write them after parity, and the audit adds each by amendment.
- Multithreading within a solve: none of the four aims asks for it.
- A public cost-estimate function: new API, still open under SSC.D221.

## 4. Retirement

- None in code. Measurement §4 retires the earlier harness draft.
