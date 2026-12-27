---
title: "Standalone Solver: Session 14 Journal"
type: workflow
area: core
status: active
date: 2026-12-24
record_of: [standalone-solver-vision.md, standalone-solver-roadmap.md, standalone-solver-scope-decisions.md]
---

# Standalone Solver: Session 14 Journal

**Superseded as head by [session 15](standalone-solver-journal-15.md),** closed at session 14's close (SSC.D595) on
2026-12-26 with decision 595 and finding F170. Continues [session 13](standalone-solver-journal-13.md). Decisions
continue at 567 and findings at F160, cited project-wide as SSC.D567 and SSC.F160.

## Reading order for a fresh context

1. §2, §4 and §5 below, then §3 for the operational manual.
2. Earlier decisions and findings only where this journal cites them, each with `journal.py show <id>`. **Do not read
   any journal end to end**, this one included.

## 1. The arc's charter

Convert the UE C++ straight-skeleton package into a standalone, MIT-licensed C++20 library with a host-free demo (SSC.D1
to SSC.D4). The vision is standalone-solver-vision.md, the scope is standalone-solver-scope-decisions.md and the route
is standalone-solver-roadmap.md, all beside this journal.

## 2. State as at bootstrap

As at 2026-12-25, closing session 14, on feature/standalone-solver after the merge of node 8's second wave (a6228ef) and
the notes that follow it, all local: nothing is pushed, as this workspace cannot reach github.com. This is the Linux
workspace (SSC.D513); merges to main need `gate` on the Windows and WSL host (SSC.D523).
- **Node 8's second wave, H9 to H11, with both audits' fixes, is merged,** verified as one batch: on Linux, `check` 0
  findings, `verify` PASS with three presets at 12,140 passed and exactly the manifest's 59 known reds, parity 849 equal
  and 1 excused of 850 with 357 awaiting, pictures PASS, `viewer` PASS, `tooling` PASS with 826 tests and 92 skipped
  (SSC.F170). Measured at 44f06cd; the merge adds notes alone.
- **The audit over 81670de..edec000 is answered** (SSC.D572, D579, D582, D585), with a second safety cycle over the
  revisions (SSC.D590). The Opus requirement is unmet here, and the user runs that audit in another workspace before a
  merge to main (SSC.D584).
- **Node 11's six questions are ruled and its two specs approved** (SSC.D587). **The self-contact door's spec is
  approved and unbuilt** (SSC.D586, D588, D591). No solve reaches H1 to H11 before H13.
- **Tracks pulled forward, which yield to the solver (SSC.D592):** node 19, the Bevy package, is new on the roadmap.
  Node 16's probe loaded a GDExtension over `solver/` on this host's Godot 4.4.1 (SSC.F169), which counts here; known
  provenance is the user's to confirm near release (SSC.D594).
- **Windows:** the user's fresh clone from the port's bundle passes `check` (SSC.F158); `gate` is owed, and the tooling
  changed since that bundle. A new bundle is not yet written.
- **Upstream** is cloned read-only at `/home/me/Uploads/procedural-geometry-ideas`, detached at the pin 6ae0121.

## 3. Operational manual

- **Never run git clean or git stash --all here:** ue-src, the paper and Saved/ are untracked and exist nowhere else in
  this repository.
- **Never read engine source, and never open ue-src** (SSC.D51, SSC.F12). Node 2 works from the bootstrap audits under
  Saved/Audits/bootstrap/.
- **Keep repository-wide searches off ue-src and Saved/:** scope them by path or glob, since an audit quotes locations
  in ue-src.
- **Team:** standing-cpp-team. Clerical changes to specs and rules go to a Sonnet delegate, so the lead's context stays
  free (SSC.D35).
- **CMake:** C:/Program Files/Microsoft Visual
  Studio/2022/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe, with Ninja in the sibling
  Ninja directory.
- **Clang** is pinned to LLVM 22.1.8 via Scripts/dev.py on both platforms. Never use PATH clang.
- **Linux:** WSL Ubuntu has GCC, clang, CMake, Ninja, the aarch64 cross GCC and QEMU. From Git Bash, prefix wsl.exe with
  MSYS_NO_PATHCONV=1. QEMU is slow: allow minutes for a million-case probe.
- **Upstream's core tests** run from packages/core with Jest's cache redirected, --coverage=false and --watchman=false,
  and take about 300 s. Bundle upstream from src, never from dist.
- **An audit over both whole sources exceeds one agent's context.** Split such work by module, and have each delegate
  write its report as it goes.
- **A probe that shows no difference needs a control that does** before it is believed.
- **Bootstrap audits and probes** are kept untracked under Saved/Audits/bootstrap/.
- **Journal pointer:** in a fresh clone, run journal.py use standalone-solver first.
- **Never write into the main tree while a verifier or implementer runs `check` there:** it needs a clean committed
  tree. Delegates work in worktrees under Saved/worktrees (`git worktree add -b <branch> <path> <commit>`), and the
  lead's journal edits are written and committed in one short step.
- **Merge the arc branch into a delegate's branch before it reads new journal ids**
  (`git -C <worktree> merge feature/standalone-solver`): `journal.py show SSC.Dn` resolves only ids in its own tree.
  Merging a parent into a delegate's branch is allowed; merging a delegate's branch into the arc branch is the lead's,
  with `--no-ff -n -m`.
- **A verifier brief never says "stop at the first non-PASS"** where later steps do not depend on it (SSC.F67): name
  what each step needs. Allow for the lint lock wait of up to 60 minutes in addition to run time.
- **The Glob tool does not see Saved/worktrees:** read worktree files with Read and Grep by absolute path.
- **Each `test` run deletes old reports** (foundation decision 29): only the last run's report survives, so a verifier's
  record holds the rest. An unfiltered `test` needs the smoke target; filtered runs select suites by `ctest -R`.
- **Spec wording follows a user ruling in the same session:** when a ruling changes an edge, the lead aligns every spec
  that states it (SSC.D161).

## 4. Next work

1. **Node 8's third wave: H12, then H13,** cut from the arc branch. Every reviewer brief searches all of `tests/` and
   `solver/src` for each new helper name (SSC.D565). H12 owns the row that `attach_third_fronts` runs on several rings
   and not on one (SSC.D573), and H10's function is now `close_rings_into_children`. H13 is what opens holed solving in
   the demo: it changes the frame check's expected class (SSC.D534), rewords `several_rings`' sentence (SSC.D559) and
   gains `complete` false on scan 2072's row. H14 lands straight after it.
2. **Oracle on Linux (SSC.D528):** provision Node 24.6.0 and TypeScript 5.9.3, export at 6ae0121, compare with
   `tests/oracle`. A difference is a finding about reproducibility. E1, E2 and the door's merge wait on it. It changes
   the shared toolchain, so no verifier runs beside it.
3. **The self-contact door's unit** (`self-contact-door-decisions.md`), behind wave 2 and ahead of node 11's code, with
   its known reds (SSC.D10) and two committed oracle rows that change.
4. **Node 19, the Bevy package** (SSC.D592): its own worktree from the arc branch, widening the spike's C interface on
   `feature/bevy-spike` to the solve, matching the oracle's bits. It yields to the solver for the verifier, `Scripts/`,
   the lock, review and the lead's attention.
5. **The rest of node 10, G4 to G13,** then node 11's code, behind the door.
6. **Node 1's two guidance texts** (verification 14): `standing-cpp-team` names the tiers, and `cpp-verifier` says it
   never substitutes a narrower one.
7. **A new bundle for the user's Windows `gate`** (SSC.D533), which also proves: `gate.run`'s tree verdict,
   `check_cited_rows` reading the snapshot, `compile_entry`'s MSVC path, `prove_wrong_hash`'s words on Visual Studio's
   CMake, the snapshot's inner `verify all`, `plant_parity` planting every single-loop known red, and `git ls-files -v`
   in the tree reads (SSC.D578, SSC.D585).
8. **Before any merge to main:** nodes 1 to 9 complete, the Windows `gate`, the user's Opus audit in their other
   workspace, and the user's agreement.

## 5. Open items

No push, publication or merge to main without fresh agreement. Copy out ignored notes and reviews before retiring any
spent worktrees (SSC.D265).

**Waiting on the user, none of it blocking:**
1. Their own pushes: the arc branch was more than 230 commits ahead of origin at session 10's close.
2. A behaviour-only description, in their own words with no engine source, generated files or game code, of their host
   build tool's ISPC handling: default floating-point settings and whether a module can turn off fused multiply-add and
   fast maths; generated header names, include form and namespace; how .ispc files in a vendored folder are discovered;
   macros seen by both C++ and ISPC; ISPC version and target instruction sets (SSC.D435). Not urgent until a first
   kernel is proposed.
3. Their judgement of the window's look (SSC.D485).

**For the lead:**
4. Standing texts of SSC.F34 still to reconcile: the source-of-logic wording, which is node 12's.
5. Check node 10's atan2 vectors against the chosen source (SSC.D268). Node 15's log, sin and cos still need source and
   licence review (SSC.F34).
6. PNPOLY's and V8's notice obligations on a host's binary go into node 17's vendoring guide (SSC.F55, SSC.D115).
7. Sanitised VS clang cannot catch a C++ exception on this machine (SSC.F40): no test may depend on catching one.
8. A new thread may not inherit the floating-point rounding mode (SSC.F96): it bears on the library's host
   documentation.
9. `tooling` takes about 14 minutes alone (SSC.F97), unprofiled.
10. The rule that the smoke includes every library source exists twice and the two differ in edge cases (SSC.F78).
11. boundary-decisions.md is at its 500-line budget, and standalone-solver-scope-decisions.md is over it: the next
    amendment to either splits it.
12. Upstream's root-floor reconciliation package is open (SSC.F22): node 11 gives its exhibits issue notes and failing
    tests.
13. Node 17's spec proposes computing a release's version bump by replaying the last tag's corpus and fuzz seeds
    (SSC.D49), and states the cost at the size bound (SSC.D218, SSC.D221, measured by node 18).
14. Bit-exact parity is shown for two whole solves only: units 22 and 23 show the rest.
15. No godot-cpp build has been tried (SSC.F28), its licence is unconfirmed, and parcel-method patents are unsearched.
16. foundation-decisions.md's list of Scripts modules is stale (SSC.D234); correct it when the gate unit lands.
18. Parked: the fast hypotenuse switch waits for SSC.D314's differential; the rebutted switch-to-table candidates of
    SSC.D352; node 7's search scripts are untracked in Saved/retired-node7-search-scripts.
19. Demo leftovers: the `replace_session` pun check is partly empty (SSC.D475); mark rings still use `AddCircle`;
    `get_input_selection` has no headless row; the six edit and view buttons are never clicked by a test; the frame
    check's double-click row depends on real time.
20. MSVC's throwing `std::filesystem` calls read freed memory in a no-exceptions build (SSC.F139): use the `error_code`
    forms.

**Lessons for the manual:**
21. A verifier brief for a worktree says to `cd` there first: two runs started in the main checkout.
22. A first MSVC build fails on warnings-as-errors that lint cannot see; window files are tidied only by `viewer check`,
    so a new window unit costs several rounds there.
23. Branches written in parallel can define one name twice in one namespace, which links and crashes (SSC.D472).
24. Delegates share the scratchpad's root and have overwritten each other's scripts: every brief names a subfolder.
25. An automated test does not judge how the demo looks before the user has seen it (SSC.D485).
26. **For the user: after unit 24, the 21 holed cases among the 93 rendered pictures show the C++ solver's refused,
    incomplete solve instead of upstream's recorded skeleton, until node 8.** The specs allow it (headless demo 35), and
    the user approved the earlier page (SSC.D209). Not yet seen or run.
27. **For the user: CLAUDE.md wording for unit 23's parity check, drafted and not applied.** In the
    `test <preset> [filter]` row, after the picture check: 'Then the parity check: `skeleton_solver_parity` compares
    every single-loop case of the corpus and the families with upstream by bits, sound or not, and counts the holed
    cases as awaiting node 8. A difference fails the operation, and none of it enters a suite's figure.'
28. **`get_shown_graph` has no production caller since unit 18** and is now read by two tests alone (CT.R13): remove it
    and rewrite those reads. `solve_deadline` is also spelled in both the interaction tests and the frame check.
29. **For the user: does `gate` replace `check-full` as the gate before a merge to `main`?** Foundation 36 and
    verification 5 name `gate`; SSC.D359 and CLAUDE.md name `check-full`. Unit 3's draft runs `check-full` inside
    `gate`, so both hold meanwhile. Drafted CLAUDE.md row, not applied: '`python Scripts/dev.py gate` snapshots the tree
    into build/gate/ and runs check-full, the tooling tests, all fifteen presets, viewer check, the lone copy, the
    host-flag, ARM64 and ThreadSanitizer stages and the planted proofs; a node is verified as a body by it.'
30. **Spec text owed after the demo audit fixes:** interactive-demo-decisions.md's `vertex_box` sample now has strong
    corner types, and the canvas spec's `label_kind` roster gains `not_drawn`.
31. **The open items above were carried from session 11 and not rechecked against the code; one was already stale
    (SSC.D527).** Check each before acting on it, and delete what has been done. Known done: the window's look
    (SSC.D485) still needs the user's confirmation; lessons 21 to 25 belong in the manual.
32. **Lessons of session 12 for the manual.** A delegate's worktree is cut before later journal entries: commit first or
    name the main checkout for the lookup. The journal's `Saved/` citations no longer resolve (SSC.D511). Long role
    output arrives as a preview and a saved file. Hooks do not fire here (SSC.F146), so run `dev.py format` and
    `notes_schema.py check` by hand. Reviews under the SOP found real fragmentation at cycle 1, so the SOP is working on
    tooling; it is unproven on C++.
33. **Lessons of session 13 for the manual.** Keeping both sides of a shared-list conflict is right for the CMake lists,
    the rows and the manifest, but the probe needs its pragma before each source (SSC.F156), `fp_environment.cpp`'s
    chain needs one semicolon, and a shared test source can lose a closing brace: read each resolved hunk. Lint passes
    file by file, so only a link finds one helper defined twice (SSC.F157); an `nm` scan over the failed build's objects
    lists every clash at once. A verifier's session may be cut off while its `dev.py` runs on: resume the agent, never
    start a second copy, and read the log's verdict lines with `grep`, each cut to about 90 characters, as a passing
    preset's line carries all 59 red names. A revision to a unit whose check fails on a sibling's names lints with those
    headers copied in uncommitted.
34. **Drafted for the user, not applied:** CLAUDE.md's Commands could say that on the Linux host `verify all` runs the
    six Linux presets and `dev.py bundle` writes the branch for a Windows clone. Unverified wording; raise it with the
    Windows gate's result.
35. **The node 8 units file's H1 item 2 and H4 item 2 name tests renamed or split in the wave**
    (`check_only_several_rings_is_a_refusal`, `solve_stages_third_fronts_tests.cpp`). Correct them when the file is next
    touched.
36. **For the user: the project has no Python style skill.** The tooling fix's style reviewer held 30 findings on Python
    to `low-entropy-design` alone (SSC.D582). Whether one is wanted is the user's.
37. **For the user: CLAUDE.md wording, drafted and not applied (SSC.D578).** `verify` row, add: "It ends `INCOMPLETE`
    unless the tree was clean at its start and end on one commit." `gate` row, add: "It ends `INCOMPLETE` unless what it
    judges was clean at its start and end on one commit."
38. **Item 15's godot-cpp half is answered (SSC.F169, SSC.D593):** it builds from the Go proxy, and its licence question
    is closed. Parcel-method patents stay unsearched. Node 16 still needs a `dev.py` operation, a preset, a new kind of
    lock entry, hidden exports, no RPATH and a licence notice.
39. **foundation-decisions.md is over its 500-line budget (502):** its next amendment splits it. Item 11 is partly
    stale: boundary-decisions.md was 330 lines at SSC.D586's writing, and the scope spec's versioning decisions have
    moved out.
40. **Spent worktrees to retire,** after copying their ignored `Saved/` out (SSC.D265): `Saved/worktrees/` holds
    node8-h9, node8-h10, node8-h11, node8-wave2, audit-s14-solver, audit-s14-tooling, audit-s14-fix-solver,
    audit-s14-fix-tooling, contact-door-spec and wave2-cycle2. Their reports and verifier records live there alone.
    Scratch scripts of the door's measures (`door.mjs`, `door_table.txt`) are under this session's scratchpad and are
    not tracked.
41. **The node 8 units file's H11 item 1 still says `solve_prepared` calls `find_holed_violations`;** it calls
    `find_violations_if_holed`.
42. **Known limits of the door, accepted by the lead and open to the user's overrule (SSC.D591):** a waist overlapping
    by exactly 1.00 floors turns between two refusing kinds, and notch tips far from the origin have no exact contact to
    read.
43. **Lessons of session 14 for the manual.** Have the verifier run `check` alone first and stop on findings: a lint
    slip otherwise costs a whole sweep. A clean textual merge of parallel branches can still not compile, as when a
    shared helper's signature changes under a sibling's new row. Verifier sessions are cut off about every 30 to 40
    minutes here: brief them to run each operation in the background, check `pgrep` before any start, and resume them.
    After a revision that reorganises tests, run a safety cycle for weakened rows: one caught two. A fix for a measured
    rule should be measured again by a different route: the door's test failed twice before alternation held, and each
    failure was found by scoring against an independent reading. A probe with a CLI that writes to its working directory
    needs a `cd` first: Godot's dumps landed in the repository root.

## Decisions

- **567. The user, 2026-12-24: The user, 2026-12-24: Node 8's second wave begins: H9, H10 and H11 of
  `node8-solver-units.md`, one implementer each, each on its own branch `feature/node8-<unit>` in its own worktree under
  Saved/worktrees, cut from the arc branch after this entry.** The user's words: "Begin wave 2 for Node 8". As in the
  first wave (SSC.D553), the drafts are written and reviewed together, merge in the table's order into
  `feature/node8-wave2`, are verified as one batch on its head, and only then merge into the arc branch.
  - E1 stays out until the Linux oracle comparison of SSC.D528.
  - Every reviewer brief asks for a search of all of `tests/` and `solver/src` for each new helper name (SSC.D565), and
    the lead checks the probe's pragmas after each merge (SSC.F156).
  - H9 and H10 add no probe (`ring_children` compares and calls only); the batch closes on `verify all` only if a unit
    changes the environment check.
- **568. The Opus audit of SSC.D566 runs beside wave 2's writing rather than before it, over 81670de..edec000, split
  into the solver with its tests and the tooling with the demo; wave 2 merges into the arc branch only after its
  findings are ruled.** The user asked for the wave to begin, and SSC.D566's purpose is that no C++ lands unaudited: a
  draft on its own branch has not landed, so the order of landing is kept and nothing stalls. An upheld safety or
  correctness finding is fixed before the wave merges. Its record says the Opus requirement was not met, as this harness
  offers no choice of model, and the user decides whether a run on Opus is owed before a merge to main.
- **569. H10's stop is ruled: a layer of several rings whose final event set is empty fails as a new kind,
  `no_final_event`, raised by `find_children_of_several_rings` before it reads the time, with no diagnostic pushed;
  `find_layer_time` states a non-empty precondition.** The implementer traced this by reading, not running: an infinite
  arrival's NaN difference empties the window while collisions exist, nothing refuses or resolves, and upstream's
  `reduce` with no initial value throws a TypeError that `stepAlgorithm` catches. C++'s `front()` there would be
  undefined behaviour.
  - This fails at upstream's point with upstream's state: births settled, no ring closed. It is no refusal, as upstream
    pushes nothing, so `find_refusal_diagnostic` gives none. Only the sentence differs from the engine's message, which
    DIFF-12 and node 8 8 already cover, so no new register row.
  - Rejected: reusing `no_layer_event`, whose sentence would misdescribe it (LE naming); and a bare precondition, which
    leaves undefined behaviour on a reachable path (CSAFE.R22).
  - H10's roster gains `step_failure.h`, `step_failure.cpp` and the `refusals` rows, for this one kind. The spec's
    decision 9 states it. Whether a real holed input reaches the path is unmeasured: a row plants the state by hand.
  - **AMENDED by decision SSC.D575:** the guard and the kind stand, but the reachability stated here was not shown: a
    non-finite pair arrival turns phantom and a non-finite split fails validation, leaving only overflow near 1.8e300 or
    a direct strike on a parallel first ray with both bisectors along the wall.
- **570. H11's helper `find_holed_reports` stands and is no test seam: style review's unconfirmed finding on it is ruled
  out.** Its production caller is `solve_prepared`, and it holds the one branch decision 35 states, more than one loop,
  so its purpose is not only to be called from tests (CT.R13). The declared adaptation changes no argument or point in
  the pipeline.
- **571. H11's safety review: its unconfirmed F4 is ruled out as SSC.D570 ruled the style finding, and its unconfirmed
  F6, on the row that repeats `solve_prepared`'s gather then `is_complete`, is upheld and goes to the reviser, who may
  rebut it.** Every other finding of both cycle-1 reports stands as reported, including that the gap at
  `solve_prepared`'s own order needs a named home.
- **572. The audit over 81670de..edec000 (SSC.D566, SSC.D568) is in, and every finding of both reports is upheld: 10 on
  the solver and its tests, 17 on the tooling and demo. Both go to fresh implementers on `fix/audit-s14-solver` and
  `fix/audit-s14-tooling`, and wave 2 merges into the arc branch only after their fixes.** The Opus requirement was not
  met or confirmable on this harness, and the user decides whether an Opus run is owed before a merge to main.
  - Solver: no memory-safety, lifetime or arithmetic defect and no divergence from the TypeScript, by reading with
    nothing built or run. All ten are test gaps: nine of coverage, largest on H6's flat rings, and one vacuous assertion
    in `expect_components_refused`.
  - Tooling's two unconfirmed findings are upheld: F10, a gate proof whose `hash` word matches any output, should
    require CMake's mismatch words (SF.R17); F17, that Linux tooling tests need Node at `/usr/local/bin/node`, which
    linux-workspace 9's list of host tools omits, so that exit fails on a host providing only what the spec names.
  - Not reached, as each report states: nothing was executed; older helpers the new units call were taken as ported;
    several tooling test files had only a scan, and waiver reasons were checked in part. The reports stay in Saved/
    under the audit worktrees, and are copied out before those are retired (SSC.D265).
- **573. H9's safety review: its unconfirmed F2, that H9 has no row for a third front attached only on several rings, is
  ruled out for H9 and that row moves to H12.** The condition is upstream's `rings.length > 1` at the call in
  `resolve_layer_events`, which is H12's; H9's function has no ring count to test. The units file's H12 now names the
  row. Every other finding of H9's two cycle-1 reports stands as reported, and the omitted `rings.length > 1` before
  `find_cross_ring_runs` stands, the reviewer having traced it to no change.
- **574. H11's revision rulings: style F11 is upheld, and H11's rows move to their own
  `tests/solve_stages_holed_guard_pipeline_tests.cpp`, as the units file's rule on several files whose middle word names
  the part allows; safety F1's rebuttal is upheld, as no row can fail at H11 while every holed solve blocks, and the gap
  lives in `ISSUE-holed-guard-order-unshown.md` with homes at H13 and H14.** `holed_guard.h` and its pun checks join
  H11's roster with the helper's move, now `find_violations_if_holed`, which SSC.D570's standing covers under its new
  name. H13's scan 2072 row gains `complete` false.
- **575. H10's cycle-1 rulings: safety F1 is upheld as a correction to SSC.D569's stated route, with `no_final_event`
  kept as a defence on what remains reachable; the row's comment states those narrow routes and no wider claim. Safety
  F4, linear membership tests in `ring_children.cpp` where upstream uses a Set, is ruled out: `contains_value` is the
  shared primitive the units file names, `createCollisions`' quadratic pairing dominates, no bit depends on it, and node
  18 owns cost. Style F17 is upheld.** Every other finding of both reports stands as reported. The three rows the author
  calls unobservable are confirmed so by the safety reviewer, by reading, and need no seam.
- **576. The user, 2026-12-24: The user, 2026-12-24: node 11's question 1 and the self-contact door are ruled in four
  parts, amending SSC.D44 and scope 21.** The user's words: "It satisfies both the simpler path (parity till n12) and
  the rigorous one (how it will ultimately be fixed)."
  - **The door narrows now:** an outline whose contact separates the outside is solved, following upstream (SSC.F161,
    SSC.F162). It lands as one small unit behind node 8's second wave and ahead of node 11's code, and the parity check
    compares it with upstream by bits on those shapes.
  - **A contact that pinches the inside stays refused by name until it is cured,** with an issue note and a failing test
    of the correct result from that unit on (SSC.D10).
  - **The cure is splitting at the contact, after parity** (SSC.F163), in node 13's scope, with a candidate row in the
    register. Node 14 remains the fallback home.
  - **A tree records whatever is still refused as `region_failed`,** checks its head bits and excuses its subtree, with
    the stop at 1% of the uniform grid: recursion §5 question 1's recommendation.
  - The test between the two kinds, sub-loops of opposite or alike winding, is the lead's reading and has not been run
    as a predicate; several contacts and contact within the floor are unspecified. The unit's spec amendment fixes them.
  - **AMENDED by decision SSC.D608:** An inside pinch refused by name is the solve's contract and no known defect: it
    has no failing test, and its cure is node 13's explicit sanitiser alone, with node 14 no fallback inside the solve.
- **577. The user, 2026-12-24: The user, 2026-12-24: node 11's question 2 is ruled as recommended: a non-finite root is
  refused as `non_finite_vertex` and a bounding side above 2^500 as `extent_out_of_range` before any node exists, and
  the drift is +0 where the area is 0 (DIFF-72).** The user's words: "I agree A. 'Outlandish' is exactly how I was about
  to describe them."
  - Measured on upstream at the pin, Node 22.24: drift is 0 on squares to side 2^511, and NaN at 2^513, at 2^1000, on a
    NaN or infinite vertex and on three coincident points.
  - Accepted with it: sides between 2^500 and 2^512 solve upstream and are refused here, and a square of side 2^600
    solves plainly under DIFF-68 but cannot be subdivided. The refusal is named. That none of the corpus is near 2^500
    is inferred, not measured.
  - The spec's §5 takes this when node 11's questions are all ruled; the contact door's amendment touches only
    question 1.
  - **AMENDED by decision SSC.D613:** Recursion shares the one limit, 2^-256 to 2^256, in place of 2^500.
- **578. The tooling audit fix's readings stand: a `verify` or `gate` run on a tree that is not clean at both ends of
  one commit ends `INCOMPLETE`, never `PASS`, and `FAIL` outranks it; tooling stays on the live repository with the
  paths it reads joining that judgement (foundation 26); the new `source-unity-probe` check closes SSC.F156's item.** No
  check failed in such a run, but it cannot claim one clean commit. Its review loop follows, it closes on `verify` and
  `viewer check`, and `CLAUDE.md`'s two rows go to the user with the wording drafted at its merge. Five points need the
  Windows run: `gate.run`'s verdict, `check_cited_rows` reading the snapshot, `compile_entry`'s MSVC path,
  `prove_wrong_hash`'s words on Visual Studio's CMake, and the snapshot's inner `verify all`.
- **579. The solver audit fixes' review is ruled: the unconfirmed F1, no row with a first newborn's source away from the
  seed in `flat_ring_closing.cpp`, is upheld and goes to the reviser, who may rebut it if both arms cannot differ; every
  other finding of both reports stands, F1's three-way split of `solve_stages_flat_rings_tests.cpp` among them.** The
  safety reviewer's hand traces confirm each new row answers its audit finding and could fail, and F9's NaN ring of four
  reads as a crossing in upstream too.
- **580. The user, 2026-12-24: The user, 2026-12-24: node 11's question 3 is ruled as recommended: per-node digests over
  the grid with values for 14 small trees, about 3.5 MB, agreed up to 5 MB, above which the size returns to the user
  before it is committed.** The user's words: "A is fine. Now this project is traversing between workspaces regularly,
  the cost of re-generable data goes up."
  - The lead takes the user's reason as a standing weight on oracle data: while work crosses workspaces by bundle, data
    an export can regenerate is costlier to commit.
  - The 3.5 MB is an estimate with nothing exported. The spec's 31,693 nodes include the 720 roots, by the lead's census
    at the pin (SSC.F160), so its 32,400 is about 2% high and changes nothing.
  - The spec's §5 takes this when node 11's questions are all ruled.
  - **AMENDED by decision SSC.D626:** The user confirms the standing weight on regenerable data.
- **581. The user, 2026-12-24: The user, 2026-12-24: node 11's question 4 is ruled as recommended: the spec's
  `depends_on` names node 10 alone, so its driver, data and demos may start before node 8 lands, and completion waits on
  node 8 by decision 39.** The user's words: "A." The spec's §5 takes this when node 11's questions are all ruled.
- **582. The tooling audit fix's cycle-1 reviews stand as reported, 30 style and 7 safety, with no unconfirmed finding,
  and go to a fresh implementer, who may rebut; that the project has no Python style skill is raised as an open item for
  the user, and the Python is held meanwhile to `low-entropy-design` and `spec-fidelity`.** The safety reviewer found no
  case of INCOMPLETE on a run that should pass, `tooling` ended PASS with 819 run and 92 skipped on 4ec870a, no picture
  byte changes through `find_heading`, and `does not match expected value` appears on CMake 3.28 and 3.31.6 on Linux,
  not the Windows build.
- **583. The user, 2026-12-24: The user, 2026-12-24: a loop crossing itself exactly at a vertex, whose lobes wind
  oppositely side by side, is refused by a dedicated kind, `ambivalent_winding_order`: the library returns it to the
  caller to say what they intend.** The user's words: "Return-to-sender, i.e. refuse and ask the user what they intend,
  seems to me like the most rigorous. Depending on the context it could be valid to take the first path, solving both
  and returning with a warning, but I'd reject that policy from a hot path, like a real-time GUI. It needs a dedicated
  refusal message though."
  - The shape has three readings: both lobes, the clockwise lobe alone, or a mistake (upstream does not recognise it:
    incomplete with `step-failure`). It therefore carries no failing test, since no one result is correct.
  - Solving both lobes with a warning is only ever a policy the caller opts into, at node 13's sanitiser, and never a
    default on a hot path.
  - A new public `refusal_kind` is an API change, tracked in `solver/CHANGELOG.md` and the door spec's unit. This
    supersedes the lead's proposal to rename it `self_intersecting`, and the door spec's `outline_touches_itself` for
    this shape. Spikes stay `outline_touches_itself`.
  - Still to test: that opposite winding side by side always means a true crossing, the lead's reasoning, over the 600
    crossing shapes.
- **584. The user, 2026-12-24: The user, 2026-12-24: three rulings. Node 11's question 5 is ruled as recommended: one
  issue note, `ISSUE-root-floor-reconciliation.md`, with proof 13's rows. The Opus audit owed by SSC.D566 and SSC.D568
  will run in another workspace. A new public `refusal_kind` before the first release carries no weight as a cost.** The
  user's words: "it would normally but we're not at release yet so don't sweat it", "Opus audit will happen in another
  workspace" and "Q5 A".
  - Question 5's rows: `near_flat_rectangle_drift` and `seed_15838_drift`, red by inference, and
    `floor_monotone_demo_floor`, red or green as its first run shows; the sliver-ratio table is the note's condition
    with no row.
  - The door unit keeps its one changelog line, as `CLAUDE.md` and every API change so far have it, with no further
    ceremony.
  - This workspace's audits (SSC.D572) stand as recorded, their Opus requirement unmet here and owed there before a
    merge to main. The spec's §5 takes question 5 when node 11's questions are all ruled.
- **585. The tooling fix's revision c97f5f5 is accepted: safety F1's rebuttal is upheld, since catching an edit undone
  before the closing read would take a snapshot build or a watcher at a cost beyond its worth, and the limit is stated
  in `judge_tree` and foundation 26.** It merges into the integration after r2's verdict, never during a run, and it
  closes on `verify` and `viewer check`. For the user's Windows run: `plant_parity` now plants every single-loop known
  red, the tree reads also run `git ls-files -v`, and `viewer_check` compiles revised checks. `CLAUDE.md`'s two rows go
  to the user.
- **586. The user, 2026-12-24: The user, 2026-12-24: the contact door's test is branch alternation, and node 11's
  question 6 is ruled as recommended: "the rosters" of node 11's exit are `single` alone, all 60.** The user's words:
  "Q6: A (your recommendation). Door rule: yes alternation."
  - The door asks at each contact: do the loop's two branches alternate round it? Yes is `ambivalent_winding_order`, and
    any crossing on a loop takes that kind. Otherwise opposite winding separates the outside and is solved, and alike
    winding or a sub-loop with no area is `outline_touches_itself`. This replaces SSC.F164's nesting condition, as
    SSC.F165 found it wrong and rotation-dependent; SSC.D576's four parts and SSC.D583 stand.
  - The rule runs as the door across every family before the lead approves the spec, the gap-within-floor shapes
    included, with orientation tests rather than angles.
  - A crossing whose lobes cancel exactly stays `outline_without_area`, and the mid-edge figure eight stays
    `self_intersecting`, with the kinds' boundary a register candidate after parity.
  - All six of node 11's questions are now ruled: SSC.D576, D577, D580, D581, D584 and this.
- **587. The lead approves three specs under the roadmap rule: the self-contact door, with node 11's recursive
  subdivision and its proof.** `low-entropy-design` was read first. Each question is ruled by the user (SSC.D576, D577,
  D580, D581, D583, D584, D586). Alternation's rays and runs (door 12 to 19) are accepted as essential complexity: the
  door's table shows no view-dependent kind, and a simpler test has failed twice (SSC.F164, F165). Known costs stand as
  recorded: 800 notch tips within the floor stay refused though upstream solves them, and the door's order ahead of node
  11's code rests on recursion 39's text, not on `depends_on`. The door's merge waits on SSC.D528.
  - **AMENDED by decision SSC.D588:** the self-contact door's approval is withdrawn until its amendment for exact
    contact is approved; node 11's two specs stay approved.
- **588. The user, 2026-12-24: The user, 2026-12-24: the self-contact door is reopened, and an inside pinch is refused
  only at exact contact: below the floor but not touching, the solve follows upstream, its failures included.** The
  user's words: "Yes, I agree with your revised recommendation." It amends SSC.D576's second part and door 25, on the
  evidence of SSC.F166, and removes that loss from DIFF-03.
  - The failure band near 1e-8 of a side becomes a known defect with an issue note and a failing test of the correct
    result (SSC.D10), once traced.
  - The amendment fixes what exact means, judged where the door reads it, and how a tip past the wall by under the floor
    stays refused without the floor deciding it, as upstream fails all 200. It traces the band and reconciles SSC.F166's
    sweep with door 25's 800 of 800.
  - The door spec returns to `proposed` until the lead approves the amendment; no code has been written for it. Node
    11's specs stay approved.
- **589. The user, 2026-12-24: The user, 2026-12-24: the roadmap gains node 19, the Bevy package, and node 17, the first
  release, waits on it.** The user's words: "yes to both questions". The vision says the project releases with Godot and
  Bevy bindings (SSC.D389) and the roadmap had carried Bevy only as a finished spike, an omission on the lead's side. It
  takes the last number so that no citation moves; the order binds nothing. Its exit: a blank Bevy project consumes the
  package and, run headless in the local gate, gets the goldens' bits.
  - On this host: cargo 1.97.1 and Godot 4.4.1 are present, neither in the toolchain lock; no godot-cpp build has been
    tried and its licence is unconfirmed (SSC.F28).
- **590. The batch's second safety cycle (SSC.D584's user-approved review, a65edf0 and c97f5f5) found no false `fixed`
  among cycle 1's answers, and its five findings are ruled: tooling F1, F2 and F5 go to a fresh implementer on
  `fix/audit-s14-tooling`; the unconfirmed F3, `guard_leaves_the_graph_unchanged` losing its non-empty-findings check,
  is upheld, restored on the integration after r2's verdict, never during a run; the unconfirmed F4, the halo's colour
  now read from production's `make_paint`, is ruled out, as `find_missing_canvas_colour` still checks that function's
  alpha and channels independently.** Nothing was executed, and the `gate_checks` split was compared by sorted diff with
  its tests.
  - **AMENDED by decision SSC.D590:** the citation of SSC.D584 is wrong: the user approved this review in conversation
    on 2026-12-24, and no entry records it but this one.
- **591. The lead approves the self-contact door's amended spec, under the roadmap rule, with `exact_contact_bar` at 4
  units of roundoff, the sector test for a tip past the wall, and `ISSUE-window-box-gap-band.md` with its two red
  rows.** `low-entropy-design` was read for this spec. The turn between two refusing kinds at exactly 1.00 floors and
  the translated limit are accepted as door 52 states them: neither changes whether a shape solves in a way upstream
  would not, and a cure for either is a second tolerance. The door's merge waits on SSC.D528, and it moves
  `near_contact_below_1` and `_2` to `contact_open` with the export. The user may still overrule these two points.
  - **AMENDED by decision SSC.D606:** The user ruled exact contact to be exactly zero: exact_contact_bar and its 4 units
    of roundoff are withdrawn, and the spec is iterating until the user approves it.
  - **AMENDED by decision SSC.D607:** The user ruled that "no area" refuses only at exact contact, as the inside pinch
    does.
  - **AMENDED by decision SSC.D610:** The sector test for a tip past the wall is withdrawn with the rest: one exact
    predicate on the prepared ring replaces it, and the approval of the rewritten spec is the user's.
- **592. The user, 2026-12-24: The user, 2026-12-24: nodes 16 and 19 are pulled forward as long-game parallel tracks, to
  shorten the critical path to release, and whenever the solver's frontier needs a resource they yield.** The user's
  words: "The aim is to get started early on work that is unblocked, not to slow down work that isn't finished and also
  blocks."
  - After wave 2's merge: node 19 in its own worktree, widening the spike's C interface to the solve and matching the
    oracle's bits. Node 10's and 11's surface wait for those nodes. Node 16 is a small probe alone: can godot-cpp be
    fetched from the mirror, what is its licence, and does a minimal GDExtension load headless?
  - Yielding covers the verifier's queue, `Scripts/` and the toolchain lock, review, and the lead's attention: the
    frontier's unit goes first, a track's work is paused rather than a frontier's delayed, and neither track asks a
    frontier unit to wait.
  - Their exits still close after node 12, as goldens exist only then. The roadmap's table says so.
- **593. The user, 2026-12-25: The user, 2026-12-25: godot-cpp's sources may come from the Go proxy, and godot-cpp's
  licence question is closed.** The user's words: "Yes the Go proxy is fine" and "The license question is settled". The
  user offers to upload Godot files or source them from GitHub or their own Linux machine, so a hand-brought Godot
  binary is available when node 16 pins one. Node 16 is not started beyond the probe (SSC.D592).
- **594. The user, 2026-12-25: The user, 2026-12-25: in this workspace, Godot is `/opt/godot` (4.4.1), and working with
  it counts as working for all verification here; general release needs verification against a Godot of known provenance
  on Windows and Linux, on the same footing as MSVC.** The user's words: "use what you have here. When I download the
  outcomes as we near release, I will treat Godot on the same footing as MSVC: working in theory but needing external
  confirmation."
  - No effort goes to sourcing another Godot for this workspace. It is a stated deviation of this host, as SSC.D520's
    compilers are, and it enters no claim of a supported version.
  - Node 16's exit, and its pinned and hash-checked Godot versions, close on the user's Windows and Linux confirmation
    near release. This replaces the lead's earlier wish to have the user bring a binary here, and with it the version
    choice waits for then.
  - **AMENDED by decision SSC.D653:** the user rules that node 16's exit closes in this workspace on Godot 4.4.1 and
    Linux; other versions, Windows and publication are downstream's
- **595. The user, 2026-12-25: The user, 2026-12-25: this session closes once node 8's second wave is merged into the
  arc branch, with no further work started, and the lead wraps up the journal.** H12, the Linux oracle comparison, the
  door's unit and node 19's worktree fall to session 15.

## Findings

- **F160. A merged strip's boundary does pass through one skeleton node twice, on a demonstrated input, but only where
  the clip depth meets a node; over node 11's uniform grid no tree node repeats a vertex exactly.** (the lead's scratch
  run of upstream's bundled source at the pin, on Node 22.24 rather than the pinned runtime, 2026-12-24) This bears on
  question 1 of node 11's spec, which held both as inferred and unmeasured.
  - Demonstrated: a square of side 20 chamfered at one corner so that the chamfer's face peaks at (15, 15), height 5,
    with maximum offset 10, at depth 5 and merge group 4. The strip of the four other walls has 10 vertices with
    (15, 15) twice. At 4.9 it has no repeat, and at 5.1 it is an outer contour and a hole. Upstream solves that outline
    as child r0.0.
  - Census over `FULL_CORPUS`'s 60 cases, fractions 0.25, 0.6 and 1, groups 1 to 4, three levels: 31,693 nodes, 0 with
    an exact repeat, 29 (0.09%) with a vertex within 1e-6 of its extent from a non-adjacent edge, all at fraction 1, and
    28 failures in upstream, none of them among the 29.
  - The 1e-6 test only approximates `outline_touches_itself`, and crossing and area rules were not tried: this library
    was not run, so the count of nodes it would refuse is still to be measured. The 29 include group 1, where nothing
    merges, so merging is not their only source.
- **F161. The self-contact refusal is a false refusal on the merged strip of SSC.F160: this library refuses it as
  `outline_touches_itself`, while upstream solves it complete with no diagnostics, and by hand its skeleton is right.**
  (the lead's runs of upstream at the pin on Node 22.24, and of this library's built skeleton_svg in build/linux_gcc,
  2026-12-24) The band is 5 wide, its ridge runs at 2.5, and pulling one touching corner 1e-3 apart gives the same nodes
  within about 1e-3, maximum offset 2.5004 against 2.5.
  - Six hand-made contacts on upstream: two keyholes, where the contact separates the outside, complete with no
    diagnostics. Two lobes sharing a corner, a notch tip on the far wall, and a spike out and back, where the contact
    pinches the inside or has no width, each fail a step with no named cause. The same notch 1e-3 short of the wall is
    complete.
  - So the contact rule, SSC.D44, is a door for a class upstream handles unreliably (SSC.F30), not a statement that
    every touching outline is unsolvable. Six shapes suggest the split, outside against inside, and do not prove it.
  - The same keyhole written as an outline and a touching hole is refused by upstream's own contact rule, which scope 21
    cites.
  - SSC.F30 had already measured the door at 0 of 12,758 recursion regions at upstream 206b78d, which question 1's text
    and the lead's first answer missed.
- **F162. Whether a self-contact solves on upstream follows which side it pinches: contacts that separate the outside
  were clean on 1,000 of 1,000 seeded shapes, and contacts that pinch the inside failed on 287 of 500.** (the lead's
  seeded run of upstream at the pin on Node 22.24, 500 shapes a family, scratch script split.mjs, 2026-12-24) This tests
  SSC.F161's six shapes. The loop splits at the contact into two sub-loops, opposite in winding where the outside is
  separated and alike where the inside is pinched (the lead's reading, not yet run as a predicate).
  - Vertex meeting vertex, and vertex meeting edge, 500 each of random star-shaped rings: all complete with no
    diagnostics, and each maximum offset within 3e-5 of the same shape opened by 1e-4.
  - A notch tip landing on the facing wall, 500: 212 clean with maximum offsets agreeing likewise, 287 incomplete with
    `step-failure`, 1 complete but flagged; `causality-violation` on 100 of them. All 500 opened controls were clean, so
    the contact is the cause.
  - Limits: star-shaped, unweighted, one contact each, near no other event. Completeness and maximum offset were
    compared, not skeletons node by node, and this library's solver has not run these, because its door refuses them.
- **F163. An outline pinched on its inside is solvable by splitting it at the contact: both pieces were clean on all 500
  shapes of SSC.F162's family, including the 288 whole solves that failed or were flagged.** (the lead's seeded run of
  upstream at the pin on Node 22.24, 500 shapes, scratch script decompose.mjs, 2026-12-24) Where the whole solve was
  clean, 212 shapes, the larger piece's maximum offset agreed within 7.2e-15, close but not shown bit-equal, so a cure
  made by splitting would need a register row.
  - This withdraws the lead's statement to the user that the solver "has no event" for a region in two pieces at time
    zero: it was a reading, untested, and 212 of the 500 solve whole. The failure seen is `algorithm-complex-cases.ts`'s
    throw when no terminal rung applies, and why some shapes reach it was not traced.
  - Limits as SSC.F162: star-shaped, unweighted, one contact, maximum offset rather than skeletons compared, and this
    library's solver not run. Joining the pieces' graphs at the contact was not tried.
- **F164. The lead's winding test of SSC.D576 is not sufficient: a loop crossing itself exactly at a vertex has two
  side-by-side lobes of opposite winding, `find_first_crossing` forgives it as an endpoint touch, and all 600 such
  shapes are incomplete on upstream.** (the spec writer's scratch runs of upstream at the pin on Node 22.24, a0bfe15 on
  docs/contact-door, checked against its report by the lead, 2026-12-24) Failing case: (0,0) (0,-10) (-10,-10) (-10,0)
  (0,0) (4,1) (4,4) (1,4). The draft adds a nesting condition: both sub-rings have area, their winding is opposite, and
  the lesser ring's vertex farthest from the contact lies inside the greater.
  - With it and every contact of a loop required to separate, the rule opens 2,800 of 2,800 exact outside contacts and
    1,595 of 1,600 gaps within the floor, all clean on upstream, and refuses all 3,000 pinch, spike and crossing shapes;
    460 of those solve clean upstream and stay refused, the cure's concern.
  - Testing the first contact alone would open 159 of 300 mixed loops, 83 of which fail.
  - Weighted keyholes: 544 of 600 clean, and all 56 failures also fail opened, so the contact is not their cause.
    Reversed keyholes under `as_given`: 0 of 400 clean, and 0 of 200 opened, likewise.
  - Limits: completeness and maximum offset compared, not skeletons; this library's solver not run. Notch tips within
    the floor of a wall stay refused though 800 of 800 are clean upstream.
- **F165. The one-vertex nesting test of SSC.F164 gives wrong and rotation-dependent answers, and the lead's claim that
  opposite winding side by side always means a crossing is refuted; the independent reading that held is whether the
  loop's two branches alternate around the contact point.** (the spec writer's scratch runs of upstream at the pin on
  Node 22.24, 9bb1e3e on docs/contact-door, 2026-12-24) A crossing in a pocket whose small lobe's far corner rests on
  the wall opens the door on 1,093 of 3,840 shapes, all incomplete on upstream. When the tested vertex is itself a
  second contact on the greater ring's boundary, `is_point_in_polygon` has no stable answer, so the result turns with
  rotation.
  - Alternation found a crossing in all 950 crossing shapes and all 3,840 resting crossings, and none in 5,760 resting
    rings or 1,800 shapes of the exact-contact opening families. Scored pair by pair, not run as the door, and the
    gap-under-the-floor families were not read this way.
  - A limaçon, an inner loop nested and wound alike, is a crossing under alternation and an `outline_touches_itself`
    under winding; none of 100 is clean on upstream.
  - A crossing whose lobes cancel exactly stays `outline_without_area`, as that rule runs first. An axis-aligned eight
    running straight through its vertex is `self_intersecting`, as canonicalisation removes the vertex first.
- **F166. A notch tip held short of the wall solves on upstream at nearly every gap below the floor, so the door's
  refusal of them is a real parity loss; upstream fails only at contact itself and in a narrow band near 1e-8 of the
  shape's side.** (the lead's seeded sweep of upstream at the pin on Node 22.24, 300 notch-tip shapes a gap, scratch
  script gapsweep.mjs, 2026-12-24) Gap as a fraction of the longest bounding side, clean of 300: 1e-3 to 2e-8, 300 at
  each tested gap; 1.5e-8, 276; 1.2e-8, 152; 1.1e-8, 85; 1e-8, 41; 9e-9, 202; 8e-9 to 5e-16, 300 at each tested gap;
  1e-16, 298; 5e-17, 263; 0, 123.
  - Every clean solve's maximum offset was within 0.05 of the shape opened by 1e-3, a coarse check; skeletons were not
    compared.
  - The band is unexplained and was not traced. The spec's 800 of 800 (door 25) did not show it, though its gaps of 0.01
    to 0.9 floors may not land in it: the gap's measure and scale differ between the two scripts, and this was not
    reconciled.
- **F167. The near-contact failure band of SSC.F166 is the space between two upstream bars, `HELD_SIMULTANEITY_WINDOW`
  and `ARITHMETIC_SAME_POINT_BOX`: a perpendicular gap in unit space from 1e-8 to under 2e-8.** (the spec writer's
  scratch runs and moved bars on a copy of upstream at the pin, Node 22.24, 3a04612 on docs/contact-door, 2026-12-24) It
  fails 770 of 780 at 1.02e-8 and 0 of 780 at both 9.8e-9 and 2e-8, and follows unit space under scaling. Raising the
  window to 1e-7 or lowering the box to 1e-9 removes it; the other two 1e-8 bars change nothing.
  - The mechanism is inferred, not watched step by step: events between the edges fall in separate layers, and
    `findOrAddNode` still joins the later one to the tip's node. Why the bottom edge reads the perpendicular gap is not
    derived. Keyholes show 0 of 100 failures at each of ten gaps; other near contacts were not swept.
  - SSC.F166's sweep and door 25's 800 of 800 are reconciled: the latter stopped just under the band.
  - Exact contact is a least distance of at most 4 units of roundoff on the prepared ring in unit space, as an oblique
    wall has no exact midpoint: a tip short by under 1 unit is clean 4,348 of 4,681, by 1 to 2 units 4,270 of 4,276, by
    2 or more all 12,130.
  - A tip past the wall is told from one short of it by which side of the other branch the contact point lies: past is 0
    clean of 1,400, and overlapping waists and bridges 0 of 1,200.
  - Outside the band, every shape the door solves at unit weight and `normalise` is clean on upstream, 8,195 of 8,195,
    and no shape's kind turned in 12 views. Limits: a waist overlapping by 1.00 floors to within rounding turns between
    two refusing kinds, 531 and 514 views; and notch tips translated by 1e6 have no exact contact to read, 134 refused
    and 66 following upstream of 200. This library's solver has not run any of these.
- **F168. Node 8's second wave, H9 to H11 with the solver audit's test fixes, passes `verify` on Linux at a65edf0:
  `check` 0 findings; `linux_clang_sanitised`, `linux_gcc` and `linux_gcc_fma` each 12,131 passed and exactly the
  manifest's 59 known reds by name; parity 849 equal and 1 excused of 850 with 357 awaiting; pictures PASS.** (the
  verifier's record at a65edf0, Saved/verify/node8-wave2-r2/ in the wave's worktree, checked by the lead, 2026-12-24) It
  adds 84 rows and removes 2, both intended: the planted holed family row split in three, and H9's retired cross-ring
  refusal row. All 84 new rows passed on their first run. No solve reaches this code before H13.
- **F169. godot-cpp can be had from the Go proxy, its licence file is MIT, and a GDExtension over `solver/` loads
  headless under Godot 4.4.1 and returns the solver's doubles with the same bits as a native build.** (the node 16
  probe's runs in a scratch folder, with Godot 4.4.1, at 3a549db, 2026-12-25) This answers SSC.F28's open points for one
  commit; it was not a golden comparison.
  - The Go proxy holds three commits of `github.com/godotengine/godot-cpp` and no tags: 27d9dd23c838, 101ae3803430,
    507ed9d840c0 (used, zip SHA-256 c1116ec0…2e19d). `sum.golang.org` does not resolve, so authenticity is unconfirmed.
    No other ecosystem of the mirror holds it by exact name, and no desktop Godot binary is on the mirror; /opt/godot is
    root-owned and outside the lock. Windows's Godot and godot-cpp sources were not examined.
  - A blank project needs `--headless --import` first, or the class does not resolve. No preset's solver archive links,
    being position-independent in none; a consumer setting `CMAKE_POSITION_INDEPENDENT_CODE` on an unmodified copy of
    `solver/` worked. The extension and solver build as C++20 with no exceptions or RTTI, godot-cpp as C++17.
  - The probe's `.so` exports 5,802 symbols, 969 of them the solver's, and has an RPATH into the toolchain. A shipped
    binary needs godot-cpp's notice, and `bindings/godot` has none yet.
  - The probe's first dump wrote `extension_api.json` and `gdextension_interface.h` to the main checkout's root; it
    moved them about a minute later, and may have touched `~/.local/share/godot`. No verification ran in that checkout.
- **F170. Node 8's second wave with both audits' fixes, integrated at 44f06cd and merged at a6228ef, passes on Linux:
  `check` 0 findings; `verify` PASS, `linux_clang_sanitised`, `linux_gcc` and `linux_gcc_fma` each at 12,140 passed and
  exactly the manifest's 59 known reds by name; parity 849 equal and 1 excused of 850 with 357 awaiting; pictures PASS;
  `viewer` PASS with its frame check; `tooling` PASS, 826 tests with 92 skipped.** (the verifier's logs at 44f06cd,
  Saved/verify/node8-wave2-r4/ in the wave's worktree, read by the lead as its sessions were cut off, 2026-12-25) The
  merge adds notes alone to the verified tree. No solve reaches H9 to H11 before H13. Not run: `verify all`, as no
  environment check, flag or preset changed; `oracle check`; and Windows, whose `gate` stays owed.
