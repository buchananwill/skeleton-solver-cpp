---
title: "Standalone Solver Roadmap"
type: roadmap
area: core
status: approved
date: 2026-12-22
part_of: [standalone-solver-vision.md]
---

# Standalone Solver Roadmap

The route to the [vision](./standalone-solver-vision.md), within the [scope spec](./standalone-solver-scope-decisions.md).
Each node gets its own decision spec before code is written. The order is an estimate and binds nothing.

It has two halves. **Nodes 1 to 12 reach parity:** the TypeScript is the frontier, and a differing bit is a porting bug.
**Nodes 13 to 18 lead:** this repository is the frontier, and is hardened, packaged, released for vendoring and made
faster. Node 18's measuring may start before parity (SSC.D415), and its changes follow the first release, node 17
(SSC.D438).

1. **Foundation.** The two layers (`solver/`, vendorable alone, and `demo/`, which depends on it and never the reverse),
   CMake targets, presets, warnings, the self-guarding floating point, the test harness with known reds held by
   name, third-party notices and the paper's citation, the versioning policy with its version header and changelog
   inside `solver/`, and one local verification command as the merge gate, with no hosted CI. The gate runs
   Windows x64 (MSVC, Visual Studio's clang), Linux x64 in WSL (GCC, clang), Linux ARM64 under QEMU (GCC, clang), an x64
   build with FMA available, and ASan with UBSan on Windows and Linux, and it fails on any fused multiply-add in the
   library's cross-compiled ARM64 object code. A smoke target builds with exceptions and RTTI off, as one unity
   translation unit, beside macros that a host such as Unreal defines.
   *Exit:* the gate passes from a fresh clone on the development machine and from a copy of `solver/` alone built with
   default flags, catches a deliberately fused build, and refuses fast floating-point wherever the guard cannot undo it.

2. **Retire the C++ reference.** The differences between upstream and `ue-src` are listed once, from the bootstrap
   audits, and each is ruled: follow upstream, keep as a deliberate deviation, or hold as a candidate change for after
   parity. The capabilities that the library must cover to be able to replace the port are listed too. `ue-src` is then
   retired, and every later node works from the TypeScript. The register lives on only as the list of deliberate
   deviations and candidate changes. Separately, each known upstream defect becomes an issue note, so that its failing
   test has one to name. None of these documents carries engine detail.
   *Exit:* every listed difference has a ruling, and the user has moved `ue-src` out of the working directory.

3. **Oracle.** An exporter in this repository reads a pinned, clean upstream checkout and writes inputs, options, graphs,
   diagnostics, refusals and per-step state for the rosters and the sweep cells.
   *Exit:* two exports are byte-identical and reproduce upstream's 81 pinned digests.

4. **Headless demo.** A command-line tool writes SVG files, with no window and no rendering library. Until the C++
   solver exists, it draws the oracle's files: each input polygon with the skeleton and steps that the TypeScript computed
   for it. From node 7 it draws the C++ solver's own results through the public API.
   *Exit:* every roster fixture renders, skeleton and steps included.

5. **Numeric foundation.** Vector arithmetic, the owned `hypot`, the normalisation exponent, the total stable sort,
   tolerances, planar predicates and intersections.
   *Exit:* each primitive is bit-identical to upstream's vectors on every supported platform.

6. **Boundary and public types.** Validation, refusals, normalisation, canonicalisation, weights, winding, loop tables
   and loop maps.
   *Exit:* every refusal kind and every boundary result matches the oracle.

7. **Single-loop solver.** Wavefront links, events and their ordering, step handlers, terminal cases, the driver,
   causality and stepped output, unweighted and weighted.
   *Exit:* clean single-loop fixtures match bit for bit at every step, and known defects fail by name.

8. **Holed solver.** Join and divide, simultaneous rings, flat rings, the third front and the holed guard.
   *Exit:* the holed roster and sweep match, and every named refusal has a green test.

9. **Interactive demo.** A minimal in-house viewer on SDL3 and Dear ImGui edits outlines, holes and weights, steps a
   solve, and shows diagnostics.
   *Exit:* a fresh clone reaches a running viewer through one CMake preset on Windows, and `solver/` is unchanged by it.

10. **Offsets and faces.** Offset projection, offset rings and strip decomposition, as a layer over results.
    *Exit:* the layer's invariants hold over the corpus, and its values match upstream bit for bit, as recursion needs.

11. **Recursive subdivision.** A region is solved and cut into strips and residue rings, and each of those is solved
    again, as upstream does. It is both the showpiece of the demos and the solver's hardest conformance test, because it
    feeds output back as input: the corpus becomes thousands of solves, and one wrong bit spreads through a whole tree.
    Upstream's open root-floor exhibits get issue notes and failing tests.
    *Exit:* whole trees match upstream bit for bit over the rosters, depth fractions, merge groups and levels on every
    supported platform, and both demos show a tree level by level.

12. **Parity milestone.** The whole differential is run once more at the pinned upstream commit, and the frontier passes
    to this repository. The oracle's expectations become this repository's reviewed goldens, the differential becomes a
    report outside the merge gate, and every document, skill and agent definition that calls the TypeScript the source of
    logic is amended.
    *Exit:* Core, Geometry and recursion match upstream outside the registered deviations, the user agrees the milestone,
    and that commit is tagged.

13. **Input sanitisation.** Core gains an explicit sanitiser, so that users need not write their own: dirty loops go in,
    and regions the solve accepts come out, with a report of what was repaired and where each edge came from. It is new
    work with no upstream, and the demos gain a switch for it.
    *Exit:* over a dirty-input corpus and fuzzed loops, every returned region passes the solve's boundary, sanitising
    twice changes nothing, and results are bit-identical on every supported platform.

14. **Hardening.** Fuzzing under the sanitisers, hostile input, cross-platform determinism over the fuzz corpus,
    measured solve cost, and cures made here for the defects the parity half carried as known reds. A change to output
    is a recorded decision with reviewed goldens.
    *Exit:* no crash, hang or undefined behaviour in the fuzz budget, bit-identical results on every supported platform,
    a ruling on each known red, and a published size-against-time figure.

15. **Parcels.** Parcel slicing, as an optional target, which completes the surface of the reference C++ package. The
    TypeScript is its source and is compared by report.
    *Exit:* seeded results are bit-identical on every supported platform and the area is translation-invariant.

16. **Godot package.** A GDExtension over the public API, with 64-bit coordinates available, packaged as a descriptor and
    per-platform binaries. It is the first engine host, and one that agents can build, read and test.
    *Exit:* a blank Godot project loads the package and, run headless in the local gate, gets the goldens' bits.

17. **First release.** An install and package config, a guide to vendoring `solver/` and to updating a vendored copy, API
    documentation and the Godot package, released below 1.0 under the versioning policy. Wrapping for Unreal happens
    downstream, outside this repository.
    *Exit:* an outside CMake project, a bare copy of `solver/` and a blank Godot project each consume a tagged release
    and report its version, and the library covers every capability listed in node 2.

18. **Performance** (SSC.D413). A baseline audit times the main sections of the library, and an operational analysis
    gives each timing an expected lower bound to compare it with. Four studies then propose: what determinism costs and
    what a weaker claim or a narrower domain could offer, refactors that take work out of hot loops, whether the layers
    repeat calculations, and where code could vectorise, by the compiler or as ISPC kernels. Measuring starts before
    parity on code that is production-ready and that no later node will change (SSC.D415). The changes leave TypeScript
    parity behind, because C++ has a different performance floor for algorithm design. They wait for node 17, which
    does not wait for this node (SSC.D438), and each is ruled before it is made.
    *Exit:* every section has a measured time beside its lower bound on clang and MSVC, every proposal of the four
    studies has a ruling, and every approved change has merged with its effect on output proved or recorded.

## Spikes

A spike answers a question and ships nothing. It is not a node: no node waits on it, and it is scheduled by the user.

- **Bevy wrapper** (done: findings accepted 2026-12-22, SSC.D389). Can [Bevy](https://bevyengine.org), a Rust game
  engine, use this library through a wrapper over `solver/`, or would it need a Rust port? A wrapper works and a port is
  not needed: 20,261 numeric rows and 190 boundary cases match the oracle bit for bit on MSVC, the pinned clang, and GCC
  and clang under WSL including ARM64 under QEMU. A C interface beats `cxx` for the surface. `wasm32-unknown-unknown`
  fails as it stands and builds with a borrowed libc++; for the web, the TypeScript solver with three.js is enough for
  now, and that route is not taken further.
  - The vision and `CLAUDE.md` are to be amended to allow a Bevy engine package, a second engine package beside Godot.
    `CLAUDE.md` is edited in a scheduled change, and the user applies the vision's wording.
  - The package keeps the hand-written C interface only, if it proves simple and workable.
  - Adopting the crate waits on node 7 (to widen the interface and run the solve goldens), a lint scope, a `dev.py`
    operation, a pinned Rust version and vendorable paths in `build.rs`.

## State of the nodes

As of 2026-12-22, at the arc's journal 11. The arc branch has 7,463 passed on the three closing presets, none red,
with their pictures byte-identical and `check`, `tooling` and `viewer check` passing (SSC.D488). The last run of all fifteen
presets was on wave 1: 6,802 passed (SSC.F134, SSC.F135). The new-code
freeze is lifted (SSC.D376), and no merge to `main` comes before nodes 1 to 9 are complete (SSC.D375). Until nodes
7 and 9 are ready to be marked complete, a unit closes on `verify`'s three presets (SSC.D427). The last Opus audit covered `d5d81f9..2715295` (SSC.D372 to
SSC.D374), and another is due before any merge to `main`. The arc lead updates this table whenever a node changes
state, and the journals and each spec's `status` stay the record: where they disagree with this table, they win.
`python Scripts/notes_schema.py report` derives the frontier from the specs alone, so it cannot show nodes without one.

| Node | Name | Spec (status) | State | Blocked on |
|---|---|---|---|---|
| 1 | Foundation | [foundation](./foundation-decisions.md) (implementing), with [warnings](./warnings-decisions.md) and [verification](./verification-decisions.md) (implementing) | Unit 1 and unit 2's jobs are merged and verified, as is the [move to LLVM 22](./llvm-22-toolchain-decisions.md). Unit 2 is closed: all fifteen presets are built and pass (SSC.F134, SSC.F135). Unit 3, the gate, has not started: it owes the planted per-source fusion builds and the unity probe's source list (SSC.D185), the recorded-compiler reach gap for MSVC and GCC (SSC.F89), node 9's ThreadSanitizer row and sixteenth preset (SSC.D204), and the demo and reader in the gate's snapshot. | Unit 3, the gate, has not started. |
| 2 | Retire the C++ reference | [reference-retirement](./reference-retirement-decisions.md) (completed) | Complete. | Nothing. |
| 3 | Oracle | [oracle](./oracle-decisions.md) (completed) | Complete (SSC.F90). | Nothing. |
| 4 | Headless demo | [headless-demo](./headless-demo-decisions.md) (implementing) | Merged, drawing and command included: 2,895 passed, none red, on five presets, pictures byte-identical (SSC.F100). | Node 1's gate, before the node completes. The user viewed the rendered page and approved it on 2026-12-19 (SSC.D209). The other ten presets are built and green (SSC.F135). |
| 5 | Numeric foundation | [numeric-foundation](./numeric-foundation-decisions.md) (implementing) | Merged: 1,795 passed, none red, on five presets, bit for bit with upstream's vectors (SSC.F93). | Node 1's gate, before the node completes. The other ten presets are built and green (SSC.F135). |
| 6 | Boundary and public types | [boundary](./boundary-decisions.md) (implementing) | All three units are merged: 4,541 passed, none red, on five presets (SSC.F101). | Node 1's gate, before the node completes. The other presets are built and green (SSC.F135). |
| 7 | Single-loop solver | [single-loop](./single-loop-decisions.md) (approved), with [events](./single-loop-events-decisions.md) and [proof](./single-loop-proof-decisions.md) | Units 1 to 21 and the test data are merged, with the `jittered-ring-clearance` issue note (SSC.D388). A single-loop solve runs end to end through the public API, and a holed input is refused by name; two recorded cases match upstream bit for bit. Unit 22, the suites over the whole corpus, is drafted, reviewed and revised on its own branch, unbuilt (SSC.D490, SSC.D491). Still to do after it: unit 23, the parity check, and unit 24, the demo's move to a solved source. The fast hypotenuse is held back (SSC.D314). | The remaining units follow the lifted freeze (SSC.D376). |
| 8 | Holed solver | None | A spec is proposed and on the arc branch, its questions approved and amended (SSC.D328). No code. | Node 7. |
| 9 | Interactive demo | [interactive-demo](./interactive-demo-decisions.md) (approved), with [viewer](./interactive-demo-viewer-decisions.md), [worker](./interactive-demo-worker-decisions.md), [canvas](./interactive-demo-canvas-decisions.md) and [exit](./interactive-demo-exit-decisions.md) | The drawing's move, `demo/document`, `demo/replay`, the viewer build and the interaction target with units 1 and 2 (selection, edits and canvas view) are merged, and the drawing's `index_lookup.h` is public. Units 3 to 15 are merged: the session, picking and editing, the canvas and every panel, and the frame check passes. The window shows recorded results; an edited shape is not solved. Units 16 to 20, live solving, are written, reviewed and revised on their own branches, none merged (SSC.D490); unit 16 is in its first build (SSC.D495). The user has used the window: it looks good and is usable apart from a few text clippings (SSC.D489). | The gate (unit 21) takes the sixteenth preset and a ThreadSanitizer row, and waits on node 1's unit 3. |
| 10 | Offsets and faces | [offsets-faces](./offsets-faces-decisions.md), with [proof](./offsets-faces-proof-decisions.md) | The geometry target, its `atan2` port, its strip types and measures and their test data are merged (SSC.D356). The offsets, rings, faces and grouping that use them are not written. | The rest follows the lifted freeze (SSC.D376). |
| 11 | Recursive subdivision | None | Not started. | Nodes 7, 8 and 10, by roadmap order. |
| 12 | Parity milestone | None | Not started. | Nodes 1 to 11. |
| 13 | Input sanitisation | None | Not started. | Node 12. |
| 14 | Hardening | None | Not started. | Node 12. |
| 15 | Parcels | None | Not started. | Node 12. |
| 16 | Godot package | None | Not started. | Node 12. |
| 17 | First release | None | Not started. | Nodes 13 to 16. |
| 18 | Performance | [performance](./performance-decisions.md), with [measurement](./performance-measurement-decisions.md) (approved) | Added on 2026-12-22, in the arc's journal 10 (SSC.D413). Not started: no harness and no figure from a whole solve. | Measuring the numeric and boundary code waits on no node, single-loop whole solves are timed provisionally after node 7, the rest follows nodes 7, 8, 10 and 11, and every change waits on node 17 (SSC.D442). |

## Units of the live nodes

✅ done (merged to the arc branch), ⏳ in progress, ❌ not started. The arc lead updates these with the table above.

### Node 7: single-loop solver

| Unit | What it delivers | State |
|---|---|---|
| 1 | State and graph | ✅ |
| 2 | Wall time, causality, denormalisation | ✅ |
| 3 | Wavefront links | ✅ |
| 4 | Arrivals | ✅ |
| 5 | Bisectors | ✅ |
| 6 | Splits | ✅ |
| 7 | Pair pricing and the memo | ✅ |
| 8 | Event order | ✅ |
| 9 | Coincidence | ✅ |
| 10 | Terminal ladder | ✅ |
| 11 | Terminal case: the pair | ✅ |
| 12 | Terminal case: the triangle | ✅ |
| 13 | Layer links: births and gaps | ✅ |
| 14 | Layer links: splits and partitions | ✅ |
| 15 | Merges: vertex and whole events | ✅ |
| 16 | Layer events and collision handling | ✅ |
| 17 | Births and children | ✅ |
| 18 | The layer | ✅ |
| 19 | The driver | ✅ |
| 20 | Pipeline and public solves: the first whole solve | ✅ |
| 21 | Test support: index, invariants and solve comparison | ✅ |
| 22 | Test suites and known reds | ⏳ |
| 23 | Parity check | ❌ |
| 24 | The demo's move to a solved source | ❌ |

### Node 9: interactive demo

| Unit | What it delivers | State |
|---|---|---|
| 1 | Selection and edits | ✅ |
| 2 | Camera and mapping | ✅ |
| 3 | Session: history, preview, opening | ✅ |
| 4 | Session: position, origin, selecting | ✅ |
| 5 | Pointer: picking, drag, insertion | ✅ |
| 6 | Fill and look | ✅ |
| 7 | Canvas composition | ✅ |
| 8 | Id labels | ✅ |
| 9 | Inspection and report lines | ✅ |
| 10 | Third-party code, preset, `viewer check` | ✅ |
| 11 | Window host and frame check | ✅ |
| 12 | Canvas panel and step bar | ✅ |
| 13 | Canvas controls | ✅ |
| 14 | Case, file and input panels | ✅ |
| 15 | Report and inspection panels | ✅ |
| 16 | Solve worker | ⏳ |
| 17 | Live solve in the session | ⏳ |
| 18 | Display while the next solve runs | ⏳ |
| 19 | Comparison | ⏳ |
| 20 | Window on the worker | ⏳ |
| 21 | Merge-gate checks | ❌ |
| 22 | Node close | ❌ |
