---
title: "Core Index"
type: technical-reference
area: core
status: active
date: 2026-12-17
---

# Core Index

- [Standalone skeleton solver](./standalone-solver-vision.md): the vision, drafted from the user's charter.
- [Standalone solver scope](./standalone-solver-scope-decisions.md): the targets, the public API and the project-wide
  decisions.
- [Standalone solver versioning](./standalone-solver-versioning-decisions.md): the scope spec's component, split from it:
  what a version promises and what counts as a change.
- [Standalone solver roadmap](./standalone-solver-roadmap.md): the nineteen nodes: foundation to parity, then
  hardening, packaging, the first release and performance.
- [Foundation](./foundation-decisions.md): node 1's spec: the layout, the self-guarding floating point, the tests,
  the one command and the local gate.
- [Lint](./lint-decisions.md): node 1's lint spec, split from foundation: formatting, lint and when each runs, the text
  rules, the waivers, and unit 2's helper, raw-pointer and suppression rules.
- [Warning sets](./warnings-decisions.md): node 1's component spec: each compiler's warning set, fatal linker warnings
  and their plants.
- [Verification tiers](./verification-decisions.md): node 1's component spec: what is verified in the loop, as a unit
  closes and as a node closes.
- [LLVM 22 toolchain](./llvm-22-toolchain-decisions.md): node 1's component spec: the move of the pinned LLVM to
  22.1.8 on Windows and WSL, its install and checks, and the query-based custom checks it makes available.
- [Linux workspace](./linux-workspace-decisions.md): node 1's component spec: `dev.py` on Linux, its provisioned
  toolchain, the presets it runs and what stays Windows's.
- [Reference retirement](./reference-retirement-decisions.md): node 2's spec: the difference rulings, the capabilities
  a replacement covers, the upstream defects that get issue notes and the conditions for retiring the C++ reference.
- [Difference register](./difference-register.md): the deliberate deviations from upstream and the candidate changes
  held for after parity, as `DIFF-nn` rows.
- [Oracle](./oracle-decisions.md): node 3's spec: the exporter, the committed format, the corpus and its proof.
- [Headless demo](./headless-demo-decisions.md): node 4's spec: the SVG command and the oracle's C++ reader.
- [Interactive demo](./interactive-demo-decisions.md): node 9's spec, completed: editing, replay and live solve, steps,
  diagnostics and the canvas, with the user's rulings on its questions.
- [Interactive demo session](./interactive-demo-session-decisions.md): node 9's component spec, completed: the
  declarations of the interaction, split from the demo spec.
- [Interactive demo worker](./interactive-demo-worker-decisions.md): node 9's component spec, completed: the live solve
  on a worker thread, its two boxes, the generations and the dimmed skeleton.
- [Interactive demo canvas](./interactive-demo-canvas-decisions.md): node 9's component spec, completed: zoom with unit
  size and fit, the readable look, one id numbering and insertion on the edge.
- [Interactive demo viewer](./interactive-demo-viewer-decisions.md): node 9's component spec, completed: the window, SDL3
  and Dear ImGui with their pins and licences, and the preset.
- [Interactive demo exit](./interactive-demo-exit-decisions.md): node 9's component spec, completed: the tests, the
  viewer's operations, the gate's share, completion and the waits.
- [Numeric foundation](./numeric-foundation-decisions.md): node 5's spec: the primitives, owned maths, sort and vectors.
- [Boundary and public types](./boundary-decisions.md): node 6's spec: validation, refusals, normalisation,
  canonicalisation, winding, loop tables and maps.
- [Boundary proof](./boundary-proof-decisions.md): node 6's component spec: the oracle data, the tests and tiers, and
  the order of work.
- [Self-contact check](./self-contact-check-decisions.md): one unit, approved (SSC.D611), under SSC.D576: an
  outline whose every
  contact separates the outside is solved as upstream; the predicate, its open points and its tests.
- [Single-loop solver](./single-loop-decisions.md): node 7's spec: the two public solves, failed steps, the driver,
  causality, the result and the seam with node 8.
- [Single-loop events](./single-loop-events-decisions.md): node 7's component spec: wavefront links, bisectors, events
  and their order and the layer.
- [Single-loop layer](./single-loop-layer-decisions.md): node 7's component spec, split from events: the links of a
  layer and the generic layer.
- [Single-loop terminal cases](./single-loop-terminal-decisions.md): node 7's component spec, split from events: the
  pair, the triangle and their ladder.
- [Single-loop proof](./single-loop-proof-decisions.md): node 7's component spec: the oracle data, the tests, the known
  reds, the parity check and the demo's move to the C++ solver.
- [Offsets and faces](./offsets-faces-decisions.md): node 10's spec, approved: node times, the offset wavefront, strips
  with grouping and merging, and the measures; the corner correction moved to Parcels (SSC.D645).
- [Offsets and faces proof](./offsets-faces-proof-decisions.md): node 10's component spec, approved: the oracle data,
  the `atan2` vectors, the tests, the invariants and the known reds.
- [Recursive subdivision](./recursive-subdivision-decisions.md): node 11's spec, approved: the driver over results, its
  levels, floors, streams and region ids, and what the two demos need to show a tree level by level.
- [Recursive subdivision proof](./recursive-subdivision-proof-decisions.md): node 11's component spec, approved: the tree
  data and its size, the tests, the root-floor issue note and a report against upstream's trees; out of the parity
  milestone, after node 14 (SSC.D706).
- [Godot package](./godot-package-decisions.md): node 16's spec, approved: the GDExtension over `solver/`, its GDScript
  surface with doubles on the boundary, `dev.py godot check`, and verification on Linux then Windows at the release.
- [Bevy package](./bevy-package-decisions.md): node 19's spec, approved: the crate over a hand-written C interface, its
  Bevy plugin, `dev.py bevy`, the test of "simple and workable", and verification on Linux then Windows at the release.
- [Holed solver](./holed-solver-decisions.md): node 8's spec, approved: steps of several rings, cross-ring merges,
  third fronts, flat rings, components, the named refusals and the holed guard.
- [Holed solver proof](./holed-solver-proof-decisions.md): node 8's component spec, approved: the holed families, the
  tests, the known reds, parity over the holed cases and the exit.
- [Node 8 seam report](./node8-seam-report.md): commentary, `archived`: where node 7's specs and unit plan
  met node 8's paths.
- [Node 8 solver units](./node8-solver-units.md): workflow: the implementation plan splitting node 8's solver, its proof
  and the exporter work into units, with the first wave and the questions that need a ruling.
- [Node 10 offsets and faces units](./node10-offsets-units.md): workflow: the implementation plan splitting node 10
  into units.
- [Sweep suite](./sweep-suite-decisions.md): node 14's component spec, proposed: seeded cases from four generators, a
  time budget, the list of validated seeds and their replay before a release.
- [Performance](./performance-decisions.md): node 18's spec, approved: the baseline audit, the lower bounds, the four
  studies, what starts before parity and the rules for vendoring ISPC kernels, off by default.
- [Performance measurement](./performance-measurement-decisions.md): node 18's component spec, approved: the fixed
  inputs, Google Benchmark and Tracy, `bench`, the experimental branches and their `check-full` rule.
- [Lost collapse, collinear walls](./ISSUE-collinear-walls-lost-collapse.md): issue, high: a collapse between nearly
  collinear walls is lost and the solve completes with a wrong skeleton and no diagnostic.
- [Extreme scale overflow](./ISSUE-extreme-scale-overflow.md): issue, high: inside the accepted extent, scale blinds the
  causality check, gives an infinite magnitude and will give wrong offsets.
- [Public non-finite values](./ISSUE-public-non-finite-values.md): issue, high: public functions and one solve return
  NaN or infinity, and 21 green rows expect it.
- [Inside pinch exhibits](./inside-pinch-sanitiser-exhibits.md): commentary: a pinch's refusal is the solve's contract,
  and these two are exit tests of node 13's sanitiser.
- [Window and box gap band](./ISSUE-window-box-gap-band.md): issue: a tip held about 1e-8 short of a wall fails between
  the held window and the held box.
- [Holed courtyard's silent area loss](./ISSUE-holed-courtyard-silent-area-loss.md): issue, high: node 8's 43rd bad
  cell completes with no diagnostic and area missing.
- [Holed far translation causality](./ISSUE-holed-far-translation-causality.md): issue: holed shapes translated by 1e11
  to 1e13 complete with causality violations.
- [Holed jitter unsound](./ISSUE-holed-jitter-unsound.md): issue: thirteen jittered holed shapes are blocked by the
  guard, or complete with a self-loop or a causality violation.
- [Weighted splits missed](./ISSUE-weighted-split-missed.md): issue: on weighted input edges run backwards in time, or
  the solve fails.
- [Straight bisector between collinear walls](./ISSUE-straight-bisector-collinear-walls.md): issue: a self-loop left
  unculled, a ring that cannot close or a misplaced node.
- [Discarded request unobservable](./ISSUE-worker-discarded-request-unobservable.md): issue: no public path
  shows what the worker discards, an overwritten or stopped request or an overwritten outcome (CT.R15).
- [Three-run vertex event refused](./ISSUE-three-run-vertex-event-refused.md): issue: a valid event across two rings is
  declined by name.
- [Coaxial completion dead end](./ISSUE-coaxial-completion-dead-end.md): issue: `Offset Cross Junction` fails a step at
  the default options.
- [Near-floor jitter backwards](./ISSUE-near-floor-jitter-backwards.md): issue: samples just off an edge give a complete
  solve that runs backwards.
- [Collinear samples backwards](./ISSUE-collinear-samples-backwards.md): issue: with canonicalisation off, samples along
  an edge do the same.
- [Far translation causality](./ISSUE-far-translation-causality.md): issue: near-regular shapes far from the origin
  complete with causality violations.
- [Jittered ring clearance](./ISSUE-jittered-ring-clearance.md): issue: a jittered 32-gon completes with a node past
  its clearance.
- [Translated shape malformed skeleton](./ISSUE-translated-shape-malformed-skeleton.md): issue: some translations of
  near-regular shapes complete cleanly with a skeleton that is no tree over its walls.
- [Jittered outline malformed skeleton](./ISSUE-jittered-outline-malformed-skeleton.md): issue: some jittered outlines
  do the same.
- [Consumer bars in caller units](./ISSUE-consumer-bars-in-caller-units.md): issue: at small scale offset rings vanish
  and strips are not clipped.
- [Offset rings lost beside an event](./ISSUE-offset-rings-lost-beside-event.md): issue: an offset a few ulps below an
  event time closes no ring.
- [Leftover .saving directory](./ISSUE-leftover-saving-directory.md): issue: a directory a crashed save leaves
  behind blocks saving that path, and the staged-write refusal has no test.
- [agent-check hand-parsed header](./ISSUE-agent-check-hand-parsed-header.md): issue: agent-check reads front matter by
  hand where the notes tooling uses a YAML parser.
- [Anchor pair guard unreached](./ISSUE-unreached-anchor-pair-guard.md): issue: no test reaches coincidence's guard
  against two anchors within the floor.
- [Snap leaves a phantom in-edge](./ISSUE-snap-phantom-in-edge.md): issue: a node keeps the in-edge of a bisector that
  was retargeted after its snap.
- [Acceptance returns unreachable](./ISSUE-acceptance-returns-unreachable.md): issue: no call reaches pricing's own
  acceptance check.
- [Snap retry untestable](./ISSUE-snap-retry-untestable.md): issue: no input tells the pair's snap retry from no retry.
- [Known-defect label on an edited case untested](./ISSUE-known-defect-label-edited-case-untested.md): issue: no
  row can fail on the label's edited-case condition before node 7.
- [Slicer origin cap](./ISSUE-slicer-origin-cap.md): issue: a long frontage gets one parcel far wider than the maximum.
- [Split spellings unobservable](./ISSUE-split-spellings-unobservable.md): issue: two ported split rules that no test
  can fail on, ruled to need none (SSC.D629).
- [Signed zero in max_offset untested](./ISSUE-max-offset-signed-zero-untested.md): issue: no input shows that a birth's
  `minimum` keeps -0 over a held +0.
- [Fast hypotenuse contract untested](./ISSUE-fast-hypotenuse-contract-untested.md): issue: no test violates the
  `assert` of `compute_hypotenuse`.
- [Failure not memoised untestable](./ISSUE-failure-not-memoised-untestable.md): issue: no input tells "a failure is
  not memoised" from "a reflex instigator is never memoised".
- [Session 1 journal](./standalone-solver-journal-01.md): the `SSC` arc's first session.
- [Session 2 journal](./standalone-solver-journal-02.md) records the second session.
- [Session 3 journal](./standalone-solver-journal-03.md) records the third session.
- [Session 4 journal](./standalone-solver-journal-04.md) records the fourth session.
- [Session 5 journal](./standalone-solver-journal-05.md) includes the handover for nodes 7 to 10.
- [Session 6 journal](./standalone-solver-journal-06.md) records lint scheduling and the lint lock.
- [Session 7 journal](./standalone-solver-journal-07.md) records the audit repair and node 7 revisions run from Codex.
- [Session 8 journal](./standalone-solver-journal-08.md) records session 8.
- [Session 9 journal](./standalone-solver-journal-09.md) records session 9.
- [Session 10 journal](./standalone-solver-journal-10.md) records session 10.
- [Session 11 journal](./standalone-solver-journal-11.md) records the merge gate and node 7's completion.
- [Session 12 journal](./standalone-solver-journal-12.md) records the Linux workspace's port and node 8's approval.
- [Session 13 journal](./standalone-solver-journal-13.md) records node 8's first wave.
- [Session 14 journal](./standalone-solver-journal-14.md) records node 8's second wave and the self-contact rulings.
- [Session 15 journal](./standalone-solver-journal-15.md) is the current head of the `SSC` arc: the freeze and the
  consolidation of the notes.
