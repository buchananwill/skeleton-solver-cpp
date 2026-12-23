---
title: "Standalone Solver: Session 11 Journal"
type: workflow
area: core
status: active
date: 2026-12-22
record_of: [standalone-solver-vision.md, standalone-solver-roadmap.md, standalone-solver-scope-decisions.md]
---

# Standalone Solver: Session 11 Journal

**This is the head of the thread**, continuing [session 10](standalone-solver-journal-10.md). Decisions continue at 490
and findings at F140, cited project-wide as SSC.D490 and SSC.F140.

## Reading order for a fresh context

1. §2, §4 and §5 below, then §3 for the operational manual.
2. Earlier decisions and findings only where this journal cites them, each with `journal.py show <id>`. **Do not read
   any journal end to end**, this one included.

## 1. The arc's charter

Convert the UE C++ straight-skeleton package into a standalone, MIT-licensed C++20 library with a host-free demo (SSC.D1
to SSC.D4). The vision is standalone-solver-vision.md, the scope is standalone-solver-scope-decisions.md and the route
is standalone-solver-roadmap.md, all beside this journal.

## 2. State as at bootstrap

Checked on 2026-12-22 at session 11's bootstrap, on feature/standalone-solver at 338fcce before this journal was opened:
the working tree is clean and HEAD is level with origin, so the pushes that SSC.D489's session left to the user are
done. main is d736cb1; nothing merges to it until nodes 1 to 9 are complete (SSC.D375). The arc head holds waves 1 to 3:
node 7 units 1 to 21 and node 9 units 1 to 15. The test figures are inherited from SSC.D488 and were not re-run: 7,463
passed on each of windows_msvc, windows_clang_sanitised and linux_gcc_fma with none red and identical pictures at
26278d9; check and viewer check pass at 6e3e5d8; tooling passed 590 at 50ce402. The other twelve presets and check-full
have not run since wave 1. No delegate has been dispatched this session.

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

1. **Start with the user's first use of the demo window** (`python Scripts/dev.py viewer run [case id]`). Record what
   they say about its look. Revert the quadrilateral line painting if it makes no visible difference on the GPU renderer
   (SSC.D485).
2. **Dispatch wave 4** (SSC.D451). Node 7: units 22 (suites; recheck proof 17's 33 known reds, which predate the reflex
   fix), 23 (parity; its CLAUDE.md line goes to the user) and 24 (the demo's move to a solved source). Node 9: units 16
   to 19 and 20, unblocked now that node 7's unit 20 is merged; unit 21 waits on node 1's unit 3, and unit 22 closes the
   node. Expect the first whole-corpus comparison to find mismatches.
3. **What unit 16 to 20 briefs carry:** a dimmed node or edge is never picked (owed since unit 5); exit 6 turns the
   frame check's colour row from `skeleton` to `unresolved` for a holed case once the window solves live (SSC.D481), and
   wants the drag's edit to reach a current outcome within 60 s; holed-solver proof decision 25 says the same frame
   check and is checked then.
4. **Lint work:** the rule rejecting a type name defined twice in one namespace (approved, SSC.D473), and the clang-tidy
   query check for an `optional` of an unsigned type built from a signed argument, proved against the past failures
   (SSC.D473).
5. **The Opus audit** waits until the rest of nodes 7 and 9 is written (SSC.D425), from 2715295.
6. **All fifteen presets and `check-full` wait until nodes 7 and 9 are ready to be marked complete** (SSC.D427). Add
   `/utf-8` to the MSVC builds then (SSC.D480).
7. **Node 18's first change** (SSC.D443): the harness, `bench`, the `check-full` experiment rule, the CLAUDE.md Branches
   line and the `bench` row's wording for the user. Google Benchmark, Tracy and its viewer, numpy, scipy and libpfm are
   approved (SSC.D430, SSC.D431, SSC.D433). Measuring the numeric and boundary code waits on nothing.
8. **The sweep of rosters for types whose members must agree** (SSC.D409) is not started; `session::preview` and
   `previewed` are one candidate (SSC.D412).
9. **Housekeeping:** retire the many merged worktrees beside the repository and the two wave integration trees, copying
   ignored notes out first (SSC.D265); delete docs/benchmark-spec's branch with the user's word, as it is superseded.
10. **Spec tidying owed:** single-loop's status is still `approved` while it is built; `value_comparison.h`'s move and
    `is_split_event`'s are in no spec; `shown_snapshot_count.h` and the window headers of units 12 and 13 are in no
    roster; `_index-core.md` omits the newest journals.
11. **The Bevy crate** (SSC.D389) may now be widened to the solve, node 7's public solves being merged; its other
    adoption conditions stand. The per-file lint cache (SSC.D359) is not started.
12. **A fine-grained UI clean-up session, once nodes 7, 8 and 9 have all landed in full** (the user). Start from the
    text clippings and look again at the line painting (SSC.D485). The user's first use of the window is done: item 1 of
    this list is answered.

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
17. Upstream: the reflex fix is committed as 531ca56 on fix/weighted-reflex-test, unreviewed and unpushed; switch that
    checkout to 206b78d before any oracle run. Node 8's proof spec and SSC.D328 keep fuzz 199 red: amend them when the
    fix is ported.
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

## Decisions

- **490. The user, 2026-12-22: Wave 4 is dispatched as six drafts written side by side, ahead of every build.**
  - A: node 7 unit 22. B: node 9 unit 16, with `solve_stepped`. C: node 9 units 17 and 19. D: node 9 unit 18. E: node 9
    unit 20. F: the two lint rules of SSC.D473.
  - C, D and E are written against the specs' rosters before unit 16 is built, as wave 3 was (SSC.D445); the user
    accepts the repair risk.
  - Node 7 unit 23 is written after unit 22, and unit 24 after unit 16, which owns `solve_stepped`.
  - Each branch is cut from the arc head into Saved/worktrees, gets both reviews, and merges in dependency order: 22;
    16, 17 and 19, 18, 20.
- **491. The 26 unnamed cases that fail soundness on upstream's own records are known reds, under notes grouped by
  symptom, not by a presumed cause.** Unit 22 stopped on them under proof 10 (a scratch Python replay of proof 9 over
  the committed records; nothing built).
  - The 11 `fine_circle48` and `fine_rosette40` cells get a new note of their own. They do not extend
    far-translation-causality, as a shared cause is unshown.
  - The 8 `ladder` cells and `offedge_plus_k7_s31676` get a second new note.
  - Family: `roster_reversed` `offset_cross_junction` extends coaxial-completion-dead-end only if its symptom is that
    dead end. The other five go in a third new note, each with its own symptom, unless one matches an existing note's
    symptom.
  - The built suite decides: a row that passes loses its mark, and a failing row outside the named set comes back to the
    lead.
  - Why: these records are upstream's, so a faithful port reproduces them, and SSC.D10 keeps the failing test of the
    correct result. Waiting for diagnosed causes would hold the suites.
  - Proof 8's count and proof 17's table are amended with the unit.
- **492. Three seams between the wave 4 session units are assigned before their revisions.**
  - Unit 18's revision owns gating an earlier outcome everywhere, `select_diagnostic` and `select_refusal` in
    `session_shown.cpp` included, which its file list omits (worker 19). Unit 17's `get_shown_outcome` now returns
    earlier outcomes, so until 18 merges the session treats one as current.
  - Unit 17's draft switches the frame check's opened case to `recorded`; unit 20 removes that switch, as its check
    reads the live solve.
  - At the merge of 16 and 17, the two tests' wait helpers become one shared test header.
- **493. The jump to the first failed step reads the current solve alone, so it is unavailable while solving.** Unit 18
  left it reading the earlier outcome.
  - Worker 20 lets an earlier outcome's steps be moved through, which the slider and step buttons already do.
  - The jump points at another input's failure, which worker 18 does not show as the input's.
  - Unit 18's revision makes the change.
- **494. Two lint rules are adopted, the decision that llvm-22 toolchain decision 39 asks of a new custom check**
  (SSC.D473, approved by the user).
  - `custom-signed-to-unsigned-optional` refuses a signed value that constructs, or is assigned to, an unsigned
    `std::optional` other than of `bool` (SSC.D469).
  - `skeleton-duplicate-type` refuses a class, struct, union or enum defined twice in one namespace anywhere in the
    linted tree (SSC.D472).
  - The implementer ran the lint tests and clang-tidy directly to prove the query, against its role; none of that counts
    as a verifier record.
- **495. Unit 16 is built first, on its own branch, while unit 22 is still in review.** It depends on nothing else in
  wave 4, so it sets aside only the order of SSC.D490 between 22 and 16.
  - Its build is `check` and the filtered `interactive_demo` suite under `windows_clang_sanitised`; `verify` runs once
    on the merged node 9 stack (SSC.D427).
- **496. Wave 4 is assembled on integration/wave-4, in Saved/worktrees/w4-int, and reaches the arc branch once
  verified.** Unit 16 is its first merge: `check` passed and the 1,773 `skeleton.interactive_demo` rows passed under
  `windows_clang_sanitised` on a5b9aa2, records under Saved/Reviews/w4-unit-16/.
  - The lint rules merge next, once verified, so that the stacked node 9 units are linted with them. Then 17 and 19, 18,
    20, then unit 22.
  - The verifier's caveat that its filter missed the worker rows is wrong: they are
    `skeleton.interactive_demo.worker.*`.
- **497. The user, 2026-12-22: The user signs off for the night and authorises the arc to continue: finish wave 4, close
  out nodes 7 and 9, and potentially start node 8 after that.**
  - Unchanged: no push, no publication and no merge to `main` (SSC.D375), and `CLAUDE.md` wording is the user's, so it
    is drafted and held.
  - Node 9's exit 14 is the user's own run of the window, so node 9 is not marked complete without them.
  - Units 23 and 24 are written now, their predecessors being drafted and revised: 23 on a branch cut from unit 22's, 24
    on one cut from integration/wave-4.
- **498. The lint rules are verified and merged into integration/wave-4.** On 76c6d5e `check` passed with no findings,
  `tooling` passed 598 and `viewer check` passed; records under Saved/Reviews/w4-lint-rules/.
  - Node 9's remaining units are merged by one implementer in the integration worktree, as their joins are code, not
    conflict markers.
  - Unit 23's seven `skeleton.single_loop.parity.*` rows are accepted; proof decision 11's table gains them when the
    unit is merged.
- **499. CTest runs a preset's suites in parallel, bounded at eight, and neither time limit is raised.** The split of
  SSC.F140's three suites leaves the sanitised test stage at an estimated 6,300 s run serially against the 1,800 s stage
  limit.
  - The bound is under this machine's 24 cores, so that load does not cause a timeout; verification decision 11 asks
    that it be set from a measurement, so the first runs record the slowest suite's time, and the bound moves if a suite
    comes near 270 s.
  - The split itself stands: suites named by feature, then by seed or size (proof 16), and one solve per step row
    serving the trace and W1 to W4.
- **500. Node 7's units 22 to 24 merge into integration/wave-4 before the closing verification, so one `verify` covers
  the whole wave.** The node 9 stack is green on 1a830b2: `check` passed, 1,813 `skeleton.interactive_demo` rows passed
  under `windows_clang_sanitised` with none red, and `viewer check` passed; records under Saved/Reviews/w4-integration/.
  - The merge also delivers the `skeleton.single_loop.demo.<id>` rows that unit 24 left owed to unit 22's suite (proof
    11).
- **501. Node 1's unit 3, the merge gate, is dispatched on feature/n1-unit-3-gate, cut from integration/wave-4 at
  587c7b5, while the wave is verified** (SSC.D497).
  - It carries node 9 unit 21's share and what the roadmap's node 1 row says the gate owes. Nodes 1, 4, 5, 6, 7 and 9
    wait on it.
- **502. Wave 4 is merged into feature/standalone-solver, and the Opus audit deferred by SSC.D425 runs now, as nodes 7
  and 9 are fully written.** Its range is 2715295 to the merge, split into two reviewers by module: `solver/` with its
  tests, and the demo, the window and the lint and test tooling.
  - The gate is built next, on its branch with the arc head merged in; its own `check-full` and `verify all` are the
    closing sweep of nodes 7 and 9 (SSC.D427).
- **503. Rulings on the solver half of the Opus audit of 2715295..81670de (Saved/Reviews/audit-s11-solver/report.md, 9
  findings): it found no divergence from upstream and no lifetime, ownership or undefined-behaviour defect.** The fixes
  go to fix/audit-s11-solver.
  - Accepted: F1 (the 202-vertex comb row SSC.D330 requires is missing), F2 (the unreached list cites rows the manifest
    does not hold, and nothing checks), F4, F5, F6.
  - F3 is declined as SSC.D404 ruled it: the rows keep upstream's bit-identical phantom in-edge under an issue note.
  - F7 is accepted for the forgiven first `-0` alone: a repeat solve is compared by bits. `detail` sentences stay
    outside the comparison.
  - F8 and F9 amend the specs: single-loop decisions 22 and 23 list the `bear_births` refusal that SSC.D405 accepted,
    and decision 6 records that the comb solves complete in one-ring steps under the recorded-cuts bound.
- **504. Rulings on the demo half of the Opus audit (Saved/Reviews/audit-s11-demo/audit.md, 12 findings): no lifetime,
  ownership or race defect across the worker, session and window, by reading.** The fixes go to fix/audit-s11-demo.
  - F1 (exit 17's ThreadSanitizer row is missing) is met by the gate's draft (SSC.D501), not by this branch.
  - Accepted: F2, F3, F5, F6, F8, F9, F10, F11.
  - F4: a refusal that names an index and no loop means loop 0, as the canvas already marks it, and a press on it
    selects that element.
  - F7 is declined: the frame check drives the canvas and keys, the panels hold no logic of their own (viewer 18), and
    what they call is tested in the interaction.
  - F12: the window is resizable, as viewer 20, 24 and 34 describe its behaviour at a resize.
- **505. Single-loop proof decision 5 allows `no_row`: an unreached upstream block that no case and no stage row can run
  without a test seam names an issue note in place of a row** (SSC.D503's F2 and its review).
  - It covers the snap retry and the two acceptance returns (ISSUE-snap-retry-untestable.md,
    ISSUE-acceptance-returns-unreachable.md).
  - The revision's style F4 rebuttal is upheld: the unreached list's name pattern stays until the gate's cited-row check
    is on the arc.
- **506. The user, 2026-12-23: The user has run the window with live solving and is pleased with it: it is robust to
  grabbing a corner and moving it about.** It was the build of fix/audit-s11-demo, in its worktree. They remark that the
  library took a little under six days to get here from a standing start.
  - This is not exit 14, which is a run from a fresh clone as node 9 closes, over its listed actions.
- **507. The user, 2026-12-23: Node 8 starts in a fresh session, once node 9 has cleared the gate and merged.** This
  session does not dispatch node 8 work, which narrows SSC.D497's "potentially starting node 8".
  - The lead reads the merge as the one into the arc branch: no merge to `main` comes before nodes 1 to 9 are complete
    (SSC.D375), node 8 among them.

## Findings

- **F140. The C++ single-loop solver matches upstream bit for bit on 849 of 850 single-loop cases, the other being the
  registered deviation DIFF-67 (`sort_regular_27`); 357 holed cases await node 8.** (the unit 23 verifier run on
  a16289b, windows_clang_sanitised, 2026-12-23) Printed `parity 850 equal 849 excused 1 awaiting 357`.
  - It was on unit 23's branch with `check` passing. Unit 22's three whole-corpus suites each exceeded the 270 s limit
    in the same run, so their rows, the 59 known reds among them, are still unconfirmed.
- **F141. Wave 4 is verified: 11,841 passed and 59 known reds on each of windows_msvc, windows_clang_sanitised and
  linux_gcc_fma, the same 59 names as the manifest, with pictures identical, parity 849 equal and 1 excused of 850,
  `viewer check` passing and `tooling` passing 604.** (the wave 4 verification of a195245, 2026-12-23) The 59 confirm
  unit 22's scratch replay.
  - The slowest suite is `skeleton.headless_demo` at 205.7 s of 270 under the sanitised preset with eight suites in
    parallel; the rest are far under. It is the one to split or to unload if a run times out.
  - Records: Saved/Reviews/w4-integration/record.txt.
- **F142. The gate's first full run passes fourteen presets with 11,854 passed and the manifest's 59 known reds, and
  every stage but two; nodes 7 and 9 are not yet closed.** (the gate run on 962a5b3, 2026-12-23)
  - `linux_gcc_exceptions_rtti` fails to build on GCC 15's `-Wnull-dereference` in two tests comparing vectors through
    `EXPECT_EQ`.
  - `plant_guard` reports `linux_gcc_fma without the guard's end: the smoke` as undetected, the risk the gate's draft
    named.
  - Records: Saved/Reviews/n1-gate/gate-run-3/.
- **F143. The merge gate passes and is merged into the arc branch with both audits' fixes: every stage, and 11,854
  passed with the manifest's 59 known reds on each of all fifteen presets.** (the gate run on 31af37a, 2026-12-23) Unit
  3 of node 1 and node 9's unit 21 are done.
  - Slowest suites against 270 s: `skeleton.headless_demo` at 197.8 s under windows_clang_sanitised,
    `skeleton.solve_steps_large_offedge_s47514` at 130.1 s under linux_clang_sanitised.
  - The gate finished in far less than the three hours first estimated. Records: Saved/Reviews/n1-gate/gate-run-5/.
  - Not covered by an Opus audit: the gate and the audit fixes, from 81670de. It is owed before a merge to main.
