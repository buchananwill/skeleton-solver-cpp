---
title: "Standalone Solver Roadmap"
type: roadmap
area: core
status: approved
date: 2026-12-17
part_of: [standalone-solver-vision.md]
---

# Standalone Solver Roadmap

The route to the [vision](./standalone-solver-vision.md), within the [scope spec](./standalone-solver-scope-decisions.md).
Each node gets its own decision spec before code is written. The order is an estimate and binds nothing.

It has two halves. **Nodes 1 to 12 reach parity:** the TypeScript is the frontier, and a differing bit is a porting bug.
**Nodes 13 to 17 lead:** this repository is the frontier, and is hardened, packaged and released for vendoring.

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

## State of the nodes

As of 2026-12-18, at the arc's journal 4. The arc lead updates this table whenever a node changes state, and the
journals and each spec's `status` stay the record: where they disagree with this table, they win.
`python Scripts/notes_schema.py report` derives the frontier from the specs alone, so it cannot show nodes without one.

| Node | Name | Spec (status) | State | Blocked on |
|---|---|---|---|---|
| 1 | Foundation | [foundation](./foundation-decisions.md) (implementing), with [warnings](./warnings-decisions.md) and [verification](./verification-decisions.md) (implementing) | Unit 1 and unit 2's jobs are merged and verified. On the arc branch `windows_clang_sanitised` and `linux_arm64_gcc` pass. The audit's operations, lint and oracle fixes are merged; its C++ fixes passed five presets, both MSVC ones among them, and are being verified again with node 6 before they merge (SSC.F87). A fix for the refusal on a second configure waits behind that (SSC.F89). Unit 3, the gate, has not started. | Unit 2 closes on all fifteen presets (SSC.D86), after the move to LLVM 22 (SSC.D173). Unit 3 waits on unit 2. |
| 2 | Retire the C++ reference | [reference-retirement](./reference-retirement-decisions.md) (completed) | Complete. | Nothing. |
| 3 | Oracle | [oracle](./oracle-decisions.md) (implementing) | The exporter, corpus and two `dev.py` operations are merged and verified. The Opus audit's oracle fixes are merged, with the regenerated vectors (SSC.F80). The merged head is verified (SSC.F83). | The audit's C++ fixes merging (SSC.D165). |
| 4 | Headless demo | [headless-demo](./headless-demo-decisions.md) (implementing) | The public headers and reader are merged and verified (SSC.F81). The drawing and command are revised and in their first verification on feature/demo-drawing, MSVC left out until the C++ fixes merge. | That verification, then the MSVC presets. The node completes after node 1's gate. |
| 5 | Numeric foundation | [numeric-foundation](./numeric-foundation-decisions.md) (implementing) | The vectors are merged. The C++ is written, reviewed and revised on feature/numeric-foundation (1a9263b), never built. | Merging the C++ fixes, then resolving and verifying this branch. The node completes after node 1's gate. |
| 6 | Boundary and public types | [boundary](./boundary-decisions.md) (implementing) | Units one and two are merged and verified (1,576 tests, SSC.F86). Unit three, the C++ stage, is being written on node 5's unmerged branch (SSC.D192). | Unit three merges only after node 5. |
| 7 | Single-loop solver | [single-loop](./single-loop-decisions.md) (approved), with [events](./single-loop-events-decisions.md) and [proof](./single-loop-proof-decisions.md) | Spec approved and merged (SSC.D191). No code. | Node 5 and node 6's unit three, merged and verified. |
| 8 | Holed solver | None | Not started. | Node 7. |
| 9 | Interactive demo | None yet; being written | The spec is being written (SSC.D192). A viewer spike exists, evidence only and never merged. | Its spec and approval. The node 6 types it replays over are merged; it completes only once it runs on node 7. |
| 10 | Offsets and faces | None | Not started. | Node 6, which it needs for public results. |
| 11 | Recursive subdivision | None | Not started. | Nodes 7, 8 and 10, by roadmap order. |
| 12 | Parity milestone | None | Not started. | Nodes 1 to 11. |
| 13 | Input sanitisation | None | Not started. | Node 12. |
| 14 | Hardening | None | Not started. | Node 12. |
| 15 | Parcels | None | Not started. | Node 12. |
| 16 | Godot package | None | Not started. | Node 12. |
| 17 | First release | None | Not started. | Nodes 13 to 16. |
