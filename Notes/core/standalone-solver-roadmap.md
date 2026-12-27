---
title: "Standalone Solver Roadmap"
type: roadmap
area: core
status: approved
date: 2026-12-23
part_of: [standalone-solver-vision.md]
---

# Standalone Solver Roadmap

The route to the [vision](./standalone-solver-vision.md), within the [scope spec](./standalone-solver-scope-decisions.md).
Each node gets its own decision spec before code is written. The order is an estimate and binds nothing.

It has two halves. **Nodes 1 to 12 reach parity:** the TypeScript is the frontier, and a differing bit is a porting bug
unless registered, as an objective error of upstream's may be corrected before parity (SSC.D602).
**Nodes 13 to 19 lead:** this repository is the frontier, and is hardened, packaged, released for vendoring and made
faster. Node 18 takes no action before node 12 exits (SSC.D624, in place of SSC.D415), and its changes follow the first
release, node 17 (SSC.D438).

1. **Foundation.** The two layers (`solver/`, vendorable alone, and `demo/`, which depends on it and never the reverse),
   CMake targets, presets, warnings, the self-guarding floating point, the test harness with known reds held by
   name, third-party notices and the paper's citation, the versioning policy with its version header and changelog
   inside `solver/`, and one local verification command as the merge gate, with no hosted CI. The gate runs
   Windows x64 (MSVC, the pinned clang), Linux x64 in WSL (GCC, clang), Linux ARM64 under QEMU (GCC, clang), an x64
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

10. **Offsets and faces.** Offset projection, offset rings and strip decomposition, as a layer over results: strips are
    skeleton faces clipped at a depth, grouped by a neutral predicate that node 11's merge groups use. Upstream's corner
    correction is not ported here; it moves to Parcels (SSC.D645). Its names, and node 11's, are geometric, of walls,
    faces, strips, runs, groups and depths, and none couples the problem to streets (SSC.D682).
    *Exit:* the layer's invariants hold over the corpus, and its values match upstream bit for bit, as recursion needs.

11. **Recursive subdivision.** A region is solved and cut into strips and residue rings, and each of those is solved
    again. It is both the showpiece of the demos and the solver's hardest test, because it feeds output back as input:
    the corpus becomes thousands of solves, and one wrong bit spreads through a whole tree. **It is built after node 14,
    outside the parity milestone (SSC.D706)**: tree parity would reproduce each upstream defect at every level, so
    recursion is held to this repository's own invariants, and upstream's trees are compared by report, never as a gate.
    Upstream's open root-floor exhibits get issue notes and failing tests (one note, by SSC.D584).
    *Exit:* this library's tree invariants hold over the rosters, depth fractions, merge groups and levels on every
    supported platform, a report against upstream's trees is written, and both demos show a tree level by level.

12. **Parity milestone.** The whole differential is run once more at the pinned upstream commit, and the frontier passes
    to this repository. The oracle's expectations become this repository's reviewed goldens, the differential becomes a
    report outside the merge gate, and every document, skill and agent definition that calls the TypeScript the source of
    logic is amended.
    *Exit:* Core and Geometry match upstream outside the registered deviations (recursion is not in the milestone,
    SSC.D706), the user agrees the milestone,
    and that commit is tagged.

13. **Input sanitisation.** Core gains an explicit sanitiser, so that users need not write their own: dirty loops go in,
    and regions the solve accepts come out, with a report of what was repaired and where each edge came from. It is new
    work with no upstream, and the demos gain a switch for it. It is also the cure for an outline pinched on
    its inside, by splitting it at the contact, the refusal being the solve's contract (SSC.D608, DIFF-73), and
    [its two exhibits](./inside-pinch-sanitiser-exhibits.md) are exit tests here. A call of its own composes sanitising
    and solving, so that a caller who wants that pipeline need not wire it (SSC.D608). For a loop crossing itself at a
    contact, which the solve
    refuses as `ambivalent_winding_order`, solving both lobes with a warning is a policy the caller opts into here, and
    never a default (SSC.D583).
    *Exit:* over a dirty-input corpus and fuzzed loops, every returned region passes the solve's boundary, sanitising
    twice changes nothing, and results are bit-identical on every supported platform.

14. **Hardening.** Fuzzing under the sanitisers, hostile input, cross-platform determinism over the fuzz corpus,
    measured solve cost, and cures made here for the defects the parity half carried as known reds. A change to output
    is a recorded decision with reviewed goldens.
    *Exit:* no crash, hang or undefined behaviour in the fuzz budget, bit-identical results on every supported platform,
    a ruling on each known red, and a published size-against-time figure.

15. **Parcels.** Parcel slicing, as an optional target, which completes the surface of the reference C++ package. It is
    an original design from the user's framing, not a port of upstream's `sliceStrip` (SSC.D645): cuts placed along the
    frontage by arc length at target widths, run along a low-pass filtered frontage normal, the filter's window setting
    how far frontage wobble reaches the back. Corner handling, if any, is its own, as the corner correction moved here
    from node 10. The TypeScript is compared by report and never for bits (scope 51).
    *Exit:* seeded results are bit-identical on every supported platform and the area is translation-invariant.

16. **Godot package.** A GDExtension over the public API, with 64-bit coordinates available, packaged as a descriptor and
    per-platform binaries. It is the first engine host, and one that agents can build, read and test.
    *Exit:* a blank Godot project loads the package and, run headless in this workspace (SSC.D653), gets the goldens' bits.

17. **First release.** An install and package config, a guide to vendoring `solver/` and to updating a vendored copy, API
    documentation and the Godot and Bevy packages, released below 1.0 under the versioning policy. Wrapping for Unreal
    happens downstream, outside this repository.
    *Exit:* an outside CMake project, a bare copy of `solver/`, a blank Godot project and a blank Bevy project each
    consume a tagged release and report its version, and the library covers every capability listed in node 2.

18. **Performance** (SSC.D413). A baseline audit times the main sections of the library, and an operational analysis
    gives each timing an expected lower bound to compare it with. Four studies then propose: what determinism costs and
    what a weaker claim or a narrower domain could offer, refactors that take work out of hot loops, whether the layers
    repeat calculations, and where code could vectorise, by the compiler or as ISPC kernels. Nothing here starts before
    node 12 exits (SSC.D624, in place of SSC.D415's early measuring). The changes leave TypeScript
    parity behind, because C++ has a different performance floor for algorithm design. They wait for node 17, which
    does not wait for this node (SSC.D438), and each is ruled before it is made.
    *Exit:* every section has a measured time beside its lower bound on clang and MSVC, every proposal of the four
    studies has a ruling, and every approved change has merged with its effect on output proved or recorded.

19. **Bevy package** (SSC.D389, SSC.D589). A crate over `solver/` through the hand-written C interface, kept only if it
    proves simple and workable by the test its spec states (SSC.D621), adopting and widening the spike's crate, with a
    lint scope, a `dev.py` operation, a pinned Rust version and vendorable paths in `build.rs`. Numbered last so that no
    citation moves; node 17 waits on it.
    *Exit:* a blank Bevy project consumes the package and, run headless in this workspace (SSC.D654), gets the goldens' bits.

## Spikes

A spike answers a question and ships nothing. It is not a node: no node waits on it, and it is scheduled by the user.

- **Bevy wrapper** (done: findings accepted 2026-12-22, SSC.D389). Can [Bevy](https://bevyengine.org), a Rust game
  engine, use this library through a wrapper over `solver/`, or would it need a Rust port? A wrapper works and a port is
  not needed: 20,261 numeric rows and 190 boundary cases match the oracle bit for bit on MSVC, the pinned clang, and GCC
  and clang under WSL including ARM64 under QEMU. A C interface beats `cxx` for the surface. `wasm32-unknown-unknown`
  fails as it stands and builds with a borrowed libc++; for the web, the TypeScript solver with three.js is enough for
  now, and that route is not taken further.
  - The vision and `CLAUDE.md` allow a Bevy engine package, a second beside Godot (SSC.D400, SSC.D402).
  - The package keeps the hand-written C interface only, if it proves simple and workable.
  - Adopting the crate waits on node 7 (to widen the interface and run the solve goldens), a lint scope, a `dev.py`
    operation, a pinned Rust version and vendorable paths in `build.rs`.

## State of the nodes

As of 2026-12-26, the close of journal 15: code was frozen for that session (SSC.D596), most of its questions are
ruled (SSC.D613 to SSC.D629) and what is left is its §5. A node now closes on a Linux sweep, with `gate` for `main`
alone (SSC.D617), and the Opus audit can wait until `main` (SSC.D616). "Complete"
below means built and verified as its spec asked, and not that results are right: session 15 found grossly wrong skeletons
returned as clean (SSC.F176). edec000..e34e6f7 has had no range audit and 81670de..e34e6f7 none on Opus (SSC.F180). The
paragraph that follows is journal 14's.

As of 2026-12-25, at the arc's journal 14. The Linux workspace port is merged into the arc branch, and on Linux `check`,
`verify all` over the six Linux presets, `viewer check` and `tooling` pass at d1720cb, with the same 11,854 passed, 59
known reds and parity (SSC.F155). Node 8's first wave is merged at 274881b and passes `check`, `verify all` and `tooling`
on Linux with 12,049 passed and the same 59 known reds and parity (SSC.F159). Its second wave, with the audit's fixes, is
merged at a6228ef and passes `check`, `verify`, `viewer check` and `tooling` on Linux with 12,140 passed and the same 59
known reds and parity (SSC.F170). The user's Windows `check` on a fresh
clone from the port's bundle passes (SSC.F158); their Windows `gate` is still owed (SSC.D533).
Before that, on Windows, as at journal 11: `gate` passed on 31af37a with every stage and all fifteen presets,
`check-full`, the tooling tests and `viewer check` among its stages: 11,854 passed and 59 known reds on each preset, with
pictures byte-identical and parity 849 equal and 1 excused of 850 (SSC.F143). That commit is merged into the arc branch. No
merge to `main` comes before nodes 1 to 9 are complete (SSC.D375), and the new-code freeze is lifted (SSC.D376). The last Opus
audit covered 2715295..81670de (SSC.D503, SSC.D504), and its fixes are merged. The range 81670de..edec000 has been audited
here with its findings fixed (SSC.D572), not on Opus, which the user runs in another workspace before any merge to `main`
(SSC.D584). The arc lead
updates this table whenever a node changes state, and the journals and each spec's `status` stay the record: where they
disagree with this table, they win. `python Scripts/notes_schema.py report` derives the frontier from the specs alone,
so it cannot show nodes without one.

| Node | Name | Spec (status) | State | Blocked on |
|---|---|---|---|---|
| 1 | Foundation | [foundation](./foundation-decisions.md) (implementing), with [verification](./verification-decisions.md) (implementing); [warnings](./warnings-decisions.md), [lint](./lint-decisions.md) and [LLVM 22](./llvm-22-toolchain-decisions.md) (completed) | All three units are merged, and the gate, unit 3, passes (SSC.F143). `CLAUDE.md` gained its `gate` row (SSC.D508). Verification is open on verification 14: `standing-cpp-team` does not name the tiers and `cpp-verifier` does not say it never substitutes a narrower one. The exit's gate run from a fresh clone is not recorded; the bundle for it went to the user on 2026-12-24 (SSC.D533). | The two skill texts, the Linux workspace spec's exit, and a gate run from a fresh clone. `gate` is the check before a merge to `main` (SSC.D523). |
| 2 | Retire the C++ reference | [reference-retirement](./reference-retirement-decisions.md) (completed) | Complete. | Nothing. |
| 3 | Oracle | [oracle](./oracle-decisions.md) (completed) | Complete (SSC.F90). | Nothing. |
| 4 | Headless demo | [headless-demo](./headless-demo-decisions.md) (completed) | Complete. The user viewed the rendered page and approved it (SSC.D209), and the gate passes (SSC.F143). | Nothing. |
| 5 | Numeric foundation | [numeric-foundation](./numeric-foundation-decisions.md) (completed) | Complete: bit for bit with upstream's vectors, the gate and `oracle check` passing. | Nothing. |
| 6 | Boundary and public types | [boundary](./boundary-decisions.md) and [proof](./boundary-proof-decisions.md) (completed) | Complete: the gate and `oracle check` pass. | Nothing. |
| 7 | Single-loop solver | [single-loop](./single-loop-decisions.md), with [proof](./single-loop-proof-decisions.md), [events](./single-loop-events-decisions.md), [layer](./single-loop-layer-decisions.md) and [terminal cases](./single-loop-terminal-decisions.md) (all completed) | Known wrong and silent results: SSC.F176, SSC.F177. All 24 units and the test data are merged, and the gate and `oracle check` pass. A single-loop solve matches upstream bit for bit on 849 of 850 cases, the other being DIFF-67, and a holed input is refused by name (SSC.F140). The 59 known reds keep issue notes (SSC.D491). The fast hypotenuse is held back (SSC.D314). | Complete. |
| 8 | Holed solver | [holed-solver](./holed-solver-decisions.md), with [proof](./holed-solver-proof-decisions.md) (completed) | Every unit is merged, the last three at b7dea8b on a Linux `verify` (SSC.D697, SSC.F208). Holed inputs solve: parity compares 1,245 cases, the corpus and the families, with one excusal (DIFF-67) and no holed difference; 13,617 tests pass with exactly the manifest's 111 known reds, each on an issue note. The oracle exports on Linux (SSC.F203). | Complete. |
| 9 | Interactive demo | [interactive-demo](./interactive-demo-decisions.md), with [session](./interactive-demo-session-decisions.md), [viewer](./interactive-demo-viewer-decisions.md), [worker](./interactive-demo-worker-decisions.md), [canvas](./interactive-demo-canvas-decisions.md) and [exit](./interactive-demo-exit-decisions.md) (all completed) | Complete. The gate passes (SSC.F143), exit 13's fresh-clone check passed (SSC.D511), and the user ruled exit 14 met by their run in the Linux workspace, with its substituted compiler and libraries stated (SSC.D512). | Nothing. |
| 10 | Offsets and faces | [offsets-faces](./offsets-faces-decisions.md), with [proof](./offsets-faces-proof-decisions.md) | The geometry target, its `atan2` port, its strip types and measures and their test data are merged (SSC.D356). The corner correction left the node for Parcels (SSC.D645), and its names left urban planning (SSC.D682). G4, G6, G7 and G8 are written and reviewed; G0, which removes the corner correction and renames the merged types and data, is being written; the probe of SSC.F126 found nothing for G4 to do (SSC.F207). See the units below. | G0, then G4 to G8 stacked on it and one `verify all` (SSC.D699); then G5 and G10; G11 to G13 after the porch correction's excusals are known (SSC.D683). |
| 11 | Recursive subdivision | [recursive-subdivision](./recursive-subdivision-decisions.md), with [proof](./recursive-subdivision-proof-decisions.md) (approved) | Specs approved (SSC.D587), to be amended: the node leaves the parity milestone and is held to this library's invariants (SSC.D706). No code. | Node 14, then node 10's G4, G5 and G10 and the self-contact check (recursive-subdivision 39). The export of upstream's trees as a report corpus is deferred to when the node is taken up. |
| 12 | Parity milestone | None | Not started. | Nodes 1 to 10 (node 11 left the milestone, SSC.D706). |
| 13 | Input sanitisation | None | Not started. | Nodes 12 and 14: hardening comes first (SSC.D652). |
| 14 | Hardening | [sweep suite](./sweep-suite-decisions.md) (proposed), the sweep alone (SSC.D604) | Not started. The corpus's containment test lands ahead of it, with the porch correction (SSC.D605). | Node 12, and it precedes node 13 (SSC.D652). Cases run concurrently. |
| 15 | Parcels | None | Not started. Its spec starts from the user's design, not from `sliceStrip`, and owns the corner handling, if any (SSC.D645). | Node 12. No patent search is required (SSC.D639, amending SSC.D622). |
| 16 | Godot package | [godot package](./godot-package-decisions.md) (approved, SSC.D679) | The probe is done (SSC.F169): godot-cpp comes from the Go proxy at 507ed9d840c0 under MIT, and a GDExtension over `solver/` loads headless under this host's Godot 4.4.1 and returns the solver's doubles bit for bit. The spec is approved; no code of it is written. Windows is verified at the release (SSC.D676). | Its exit on node 12; a parallel track that yields to the solver frontier (SSC.D592). |
| 17 | First release | None | Not started. | Nodes 11, 13 to 16, and 19 (node 11 now after node 14, SSC.D706). |
| 18 | Performance | [performance](./performance-decisions.md), with [measurement](./performance-measurement-decisions.md) (approved) | Added on 2026-12-22, in the arc's journal 10 (SSC.D413). Not started: no harness and no figure from a whole solve. | Node 12's exit, for any action at all (SSC.D624), and node 17 for every change (SSC.D442). |
| 19 | Bevy package | [bevy package](./bevy-package-decisions.md) (approved, SSC.D677) | The spike's crate is on `feature/bevy-spike`, unmerged, and covers numeric and boundary (SSC.D389). The spec is approved; no code of it is written. Windows is verified at the release (SSC.D676). | Its exit on node 12; a parallel track that yields to the solver frontier (SSC.D592). |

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
| 22 | Test suites and known reds | ✅ |
| 23 | Parity check | ✅ |
| 24 | The demo's move to a solved source | ✅ |

### Node 8: holed solver

The units of [node8-solver-units.md](./node8-solver-units.md), in its order of merges.

| Unit | What it delivers | State |
|---|---|---|
| H1 | Failure kinds, antiparallel walls, the merge filter | ✅ |
| H2 | Cross-ring runs | ✅ |
| H3 | The on-wall link | ✅ |
| H4 | Third fronts | ✅ |
| H5 | Ring components | ✅ |
| H6 | Flat rings | ✅ |
| H7 | The holed guard's findings | ✅ |
| H8 | Layer refusals | ✅ |
| H9 | The whole merge | ✅ |
| H10 | Children of several rings | ✅ |
| H11 | The guard in the pipeline | ✅ |
| H12 | The layer of several rings | ✅ |
| H13 | The driver's branch | ✅ |
| H14 | Parity's holed half | ✅ |
| H15 | The corpus's holed suites | ✅ |
| H16 | The families' suite rows | ✅ |
| T1 | Holed families in the case list | ✅ |
| E1 | Exporter: families and coverage | ✅ |
| E2 | Exporter: the run and the data | ✅ |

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
| 16 | Solve worker | ✅ |
| 17 | Live solve in the session | ✅ |
| 18 | Display while the next solve runs | ✅ |
| 19 | Comparison | ✅ |
| 20 | Window on the worker | ✅ |
| 21 | Merge-gate checks | ✅ |
| 22 | Node close | ✅ |

### Node 10: offsets and faces

The units of [node10-offsets-units.md](./node10-offsets-units.md), in their order of merges. G4 to G8 stack on G0 and
close on one Linux `verify all`, as they change the environment check (SSC.D699).

| Unit | What it delivers | State |
|---|---|---|
| G1 | Target, errors, checks, environment | ✅ |
| G2 | `direction_angle`, the owned `atan2` | ✅ |
| G3 | Strip types and measures | ✅ |
| G0 | The corner correction removed, the neutral names, `strip_index` kept, the geometry data regenerated | ⏳ |
| G4 | Node times: `compute_node_offsets`, `compute_max_offset` | ⏳ reviewed |
| G6 | Faces | ⏳ reviewed |
| G7 | Clip and tile union | ⏳ reviewed |
| G8 | Wall runs | ⏳ reviewed |
| G5 | Offset projection: `project_offset_wavefront` and the offset rings | ❌ |
| G9 | Corner correction: withdrawn (SSC.D645) | — |
| G10 | `compute_strips` | ❌ |
| G11 | Geometry reader, digest and comparison | ❌ |
| G12 | Suites and known reds | ❌ |
| G13 | Geometry parity | ❌ |
