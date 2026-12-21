---
title: "Standalone Solver: Session 8 Journal"
type: workflow
area: core
status: active
date: 2026-12-21
record_of: [standalone-solver-vision.md, standalone-solver-roadmap.md, standalone-solver-scope-decisions.md]
---

# Standalone Solver: Session 8 Journal

**This is the head of the thread**, continuing [session 7](standalone-solver-journal-07.md). Decisions continue at 316
and findings at F123, cited project-wide as SSC.D316 and SSC.F123.

## Reading order for a fresh context

1. §2, §4 and §5 below, then §3 for the operational manual.
2. Earlier decisions and findings only where this journal cites them, each with `journal.py show <id>`. **Do not read
   any journal end to end**, this one included.

## 1. The arc's charter

Convert the UE C++ straight-skeleton package into a standalone, MIT-licensed C++20 library with a host-free demo (SSC.D1
to SSC.D4). The vision is standalone-solver-vision.md, the scope is standalone-solver-scope-decisions.md and the route
is standalone-solver-roadmap.md, all beside this journal.

## 2. State as at bootstrap

Read on 2026-12-21 in Claude Code. No C++ build or test was run. feature/standalone-solver is based on d736cb1 on main.
Nothing is pushed.

**The line between session 7 and session 8 (SSC.D316).** Session 7's work ends at:
- 650389c on the arc branch: e6c0f5e holds its journal and note amendments, 650389c the AGENTS.md and dev.py tooling.
  The session 6 and 7 journals record the tooling as present at their bootstraps, so it predates session 7.
- e6ec487 on feature/solver-splits: its unfinished revision of 8655727, checkpointed unchanged.

Every commit after these two is session 8's or later.

**The splits checkpoint e6ec487 is unbuilt, unreviewed and unfinished** (a delegate's reading, not compiled):
tests/test_manifest.txt lacks 12 newly registered rows, 31 added lines exceed 120 columns, and the events spec's file
list does not name split_offset.{h,cpp}. All cycle 1 findings have a visible response, none checked for correctness, and
there is no answers file.

fix/audit-3 is at 92aa699, based on 8b24811: the SSC.D315 integration has not happened, and no review report covers
92aa699.

All 48 linked worktrees were clean at the delegate's check once e6ec487 landed, and it found no session 7 build, lint or
test process. `validate-changes: PASS` (481 tooling tests) covers the 650389c tooling
(Saved/Reviews/feature-standalone-solver/session7-precommit.md). SSC.F122 gives 4,706 manifest rows as expected
coverage, not as passes.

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

1. **Start here.** Use the manual, the vision and the standing team. The arc is feature/standalone-solver. Lint
   scheduling and the lock landed at 25772b3. The dispatch pause is over (SSC.D285, SSC.D307, SSC.D310). Bring at least
   25772b3 into each worktree before lint. Dispatch one verifier at a time (SSC.D196). Recheck the worktree, review
   dispositions and verifier record before relying on any revision below.
2. **Integration map at 25772b3.** Of 49 worktrees including the root, 15 held outstanding topics. All are under
   Saved/worktrees/ except the root. Pairwise Git merge previews against that commit conflicted only in node9-doc
   (tests/CMakeLists.txt) and demo-viewer-build (Scripts/lint.py). Preview success does not establish compatibility
   between topics. The unmerged viewer-spike is evidence only. Preserve audit-1, msvc-probe and ignored Saved/ records
   even on merged topics.
3. **Audit repair and node 7.** Track fix-audit3 from 61b4cd9 (SSC.D311) and solver-u6 from 8655727 through revision and
   renewed independent reviews. For the former retain skeleton.solve_stages.state.is_reflex.weighted_defect as the named
   red. The figure in SSC.D299 predates units 3 and 4. Recompute the baseline on integration.
4. **Node 7 continuation.** solver-u5 c02ad14 is a revision, confirm dispositions and coverage gaps. Revise solver-u10
   079dce2 under SSC.D312. Review solver-u89 71932f8 and solver-hypot 865f055 separately, preserving scaled arithmetic
   until SSC.D314 is met. See the unit split for the newly available pricing, triangle and link work. Node 7 data
   eee858b in node7-data is through cycle two (SSC.D278). Obtain an independent oracle check on the updated tree. The
   author's check is not a verifier record. Keep the jittered-ring-clearance issue due with its invariant row.
5. **Node 9.** node9-doc 4bc9334 includes a merge and a saving test change since a69bba2. Resolve the test list and
   cover the resulting changes in review and verification. Revise demo-viewer-build 8f0d78a under SSC.D313, preserving
   the lint lock. Revisit units 1 and 2, page colour, viewer command guidance, the source for the bundled Khronos
   licence text and viewer questions 4 and 9 to 11.
6. **Node 10.** geometry-g1 9011c34 is revised, check dispositions including the probe header roster. Both geometry-g2
   dc5744f and geometry-g3 156a37a contain it. Review their own deltas. node10-data 7a746ab needs review and
   reconciliation with node7-data in the shared exporter before combined proof.
7. **Design.** node8-spec 630c40c and benchmark-spec fe043f1 are proposals. Resolve the node 8 questions including S9
   and S21 and the six benchmark questions before implementation. Public max_offset follows SSC.D300 as corrected by
   SSC.F119.
8. **Gate.** The last recorded Opus audit covered c650acc through 8b24811 (SSC.D290). The follow-up and a head-covering
   Opus audit remain due. Codex role equivalents do not count for that model gate. Keep the outstanding foundation gate
   work, planted fusion builds, compiler reach checks, ThreadSanitizer, tooling and verify all on the integrated tree.
   No push, publication or merge to main without agreement.
9. **Item 3 has advanced.** The revision of 61b4cd9 is committed at 92aa699. Do the SSC.D315 integration first, then
   both reviews.
10. **solver-u6 is now e6ec487.** It is the unfinished revision named in the state section. Finish it (manifest rows,
    line lengths, events spec file list) before its renewed reviews.
11. **fix/audit-3 is integrated at 03cf80b, unbuilt.** The named red is now
    skeleton.solve_stages.state.is_reflex.weighted_convex_vertex_0, not the name items above give.
    solve_stages_arrival_construction_tests.cpp still spells a quiet NaN twice against SSC.D315: fix in the next
    revision. single-loop-events-decisions.md is 501 lines after the merge, over its budget.
12. **solver-u6 is revised at 5619175, unbuilt, in cycle 2 review.** Verifier watch points: a possible
    modernize-use-auto at find_struck_segment, possibly stale include-cleaner waivers for
    solve_stages_splits_pun_checks.cpp, and the unconfirmed lane case non_finite.unmet_forward_ray_is_refused.
13. **solver-u6 is at a4bb605, unbuilt, queued for the verifier behind the audit repair.** The events spec is 513 lines
    there and needs splitting at integration.
14. **HIGH PRIORITY, before the freeze lifts: close node 1's unit 2** with verify all on the arc head, after node 7's
    stack merges.
15. **Owed once node 7's stack is on the arc:** the C++ audit fixes of SSC.D322 (F10 to F18, F27 to F34, F45) with the
    SSC.D323 table, and the step_failure.h amendment to single-loop-decisions.md §1. Then the agent-check and
    validate-changes fixes (SSC.D331).
16. **First after the freeze lifts: finish nodes 7 and 9.** Before that, render the demo pictures for the user once no
    verifier is running.
17. **Order to lift the freeze:** merge nodes 9 and 10 and the C++ audit fixes; fix agent-check and validate-changes;
    close node 1's unit 2 with verify all (SSC.D335); last, the Opus audit from d5d81f9.
18. **Early after the freeze: cheaper lint** (cached per file, ARM64 only where it can differ, a full uncached
    two-target run at the gate before main).
19. **FIRST after the freeze: run the ARM64 lint pass only on files that branch on the architecture.** Then the lint
    cache, then node 7 and the window.

## 5. Open items

The user has already settled the PATH change, rendered demo, history and first push (SSC.D209), the style patch
(SSC.D264), and the GoogleTest comparison (SSC.D265, SSC.F109). Further papers and vision additions are welcome. No
push, publication or merge to main without fresh agreement. Copy out ignored notes and reviews before retiring any spent
worktrees under SSC.D265.

For the lead:
1. **Standing texts of SSC.F34 still to reconcile:** the source-of-logic wording, which is node 12's.
2. Check node 10's atan2 vectors against the chosen source (SSC.D268). Node 15's log, sin and cos still need source and
   licence review (SSC.F34).
3. **Notices:** PNPOLY's and V8's notice obligations on a host's binary go into node 17's vendoring guide (SSC.F55,
   SSC.D115).
4. **Sanitised VS clang cannot catch a C++ exception on this machine** (SSC.F40), cause unknown: no test may depend on
   catching one. Re-check under LLVM 22.
5. **A new thread may not inherit the floating-point rounding mode** (SSC.F96): it bears on the library's host
   documentation.
6. **`tooling` takes about 14 minutes alone**, against about 7 early in session 4 (SSC.F97), unprofiled.
7. **Source checks:** the rule that the smoke includes every library source exists twice and the two differ in edge
   cases (SSC.F78).
8. **Lint covers C++ alone** (lint decision 84). Query-based custom checks become possible with LLVM 22 (SSC.D173): raw
   pointers, static functions and by-value parameters are the candidates to move from text rules.
9. **boundary-decisions.md is at 500 lines**, its budget: the next amendment splits it.
10. **Upstream's root-floor reconciliation package is recorded open** (SSC.F22): node 11 gives its exhibits issue notes
    and failing tests.
11. **Node 17's spec** proposes computing a release's version bump by replaying the last tag's corpus and fuzz seeds
    (SSC.D49).
12. **Bit-exact parity is not yet shown for a whole solve in C++**: node 7 is the first.
13. **No godot-cpp build has been tried here** (SSC.F28), its licence is unconfirmed, and parcel-method patents are
    unsearched.
14. **Document the cost at the size bound** (SSC.D218): node 17's API documentation and host guide state that an input
    near DIFF-05's 2^20 vertices can run for hours in canonicalise_polygon and find_loop_conflict's contact search, as
    upstream's does.
15. **Size-cost warning** (SSC.D221): measure canonicalise_polygon and find_loop_conflict's contact search over a size
    ladder, then set the demo's warning threshold from the table and give node 17's documentation its numbers. Decide
    then whether the library offers an estimate function (new public API).
16. **Stale module list** (SSC.D234): foundation-decisions.md's list of Scripts modules omits pictures.py,
    lint_raw_pointers.py, lint_scopes.py, lint_statics.py and review.py, and names a gate.py that does not exist;
    correct it when the gate unit lands.

## Decisions

- **316. The user, 2026-12-21: Session 7's loose ends are closed, and a clear line drawn between its changes and session
  8's, before any further work.** A delegate does the clean-up.
  - The line is a commit on feature/standalone-solver holding session 7's work alone. Session 8's journal changes are
    committed after it.
  - Nothing is dispatched, integrated or revised until the lead has checked that commit.
- **317. Unit 6's split_offset.{h,cpp} is accepted, and the events spec's file list gains it.** e6ec487 moves offset
  pricing there in answer to the node7-u6 cycle 1 style review, and moves the fusion probe with the arithmetic, as
  single-loop decision 49 requires. The finishing revision amends the file list of single-loop-events-decisions.md.
- **318. The user, 2026-12-21: New code is frozen until the drafted work is woven back together.** Session 6 was an
  aggressive fan-out, and this session integrates it. Session 7 explored vendor-neutral agent tooling.
  - Allowed: revisions reviewers asked for, integration and conflict fixes, fixes for audit findings, and reviews and
    builds.
  - Waiting: anything not yet drafted, including the remaining node 7 units, node 8 and the benchmarks.
  - The Opus audit of 8b24811..d5d81f9 runs now, alongside integration, and again before any merge to main.
- **319. make_vertex_zero_bisector stays in solve_stages_checks.h.** 302e1ee hoisted it where the cycle 2 style finding
  F6 of the audit repair put it, beside hand_bisector and add_hand_bisector. A header and source pair for one helper
  would add more than CPS.R10 saves in a test header.
- **320. The events spec declares split_offset.h's interface, not only its name.** This upholds finding F29 of the unit
  6 cycle 2 style review. A roster that names a header fixes its declarations. This completes SSC.D317.
- **321. wall_queries.{h,cpp} is accepted and stays in the events spec's file list.** a4bb605 adds it in answer to the
  unit 6 cycle 2 style review: it holds the wall basis that had three copies, and it does no arithmetic of its own, so
  single-loop decision 49 gives it no fusion probe. All 32 cycle 2 findings are answered as fixed, so unit 6 waits only
  for the verifier.
- **322. The Opus audit of 8b24811..d5d81f9 is accepted: 45 findings, the two unconfirmed ones upheld.** F44: unlock
  explicitly before closing. F45: cross_multiply breaks single-loop decision 51.
  - Lint lock (F4 to F8, F19 to F22, F35, F41 to F44) is fixed now on its own branch. For F4 the job kills its processes
    when closed. For F5 the lock folder must not depend on the environment.
  - The C++ findings (F10 to F18, F27 to F34, F45) are fixed once the audit 3 repair is on the arc, since both touch the
    same tests.
  - The agent-check and validate-changes findings (F9, F23 to F26, F36 to F40) wait on the user's ruling on keeping
    those operations.
  - F1 to F3 wait on the user's ruling on the upstream defect.
  - A check that waited for the lock does not prove the commit it printed until F6 is fixed. No tree under verification
    is written into.
- **323. The user, 2026-12-21: A step failure's description comes from a table checked at compile time, not from a
  switch.**
  - step_failure_kind gains a last member, `count`, which is no failure.
  - A constexpr array of {kind, description} rows, and a static_assert that its size is count, that row i holds kind i
    and that no description is empty.
  - describe_step_failure is a bounds-checked index. check_failure_sentences and its hand-copied list go.
  - Node 8's diagnostic mapping becomes a column of the same table, and its spec is amended to match.
  - It is made with the C++ audit fixes, after the audit 3 repair is on the arc.
- **324. The audit 3 repair is merged into the arc, and the arc's figure is 4,717 passed with one named red.** The red
  is skeleton.solve_stages.state.is_reflex.weighted_convex_vertex_0, on the three closing presets at 7bdaa3f, and the
  merged tree differs from it under Notes alone. tooling passed 484 tests at 302e1ee. Later topics are measured against
  this.
- **325. Two rulings on the lint lock fix c3b1987.**
  - Kill-on-close applies to lint's clang jobs alone. F4 is about lint's orphans, and killing what a build leaves
    running could take down a compiler helper another build shares.
  - A run whose HEAD moves while it waits for the lock ends INCOMPLETE, closing the rest of F6: its Python rules and
    waivers were loaded before the wait.
- **326. single-loop-terminal-decisions.md keeps the approved status its text had in the events spec.** 54e79ce moves
  decisions 72 to 82 and the terminal declarations there unchanged, to bring the events spec under its line budget.
- **327. The user, 2026-12-21: flat_stretch's from and to share plan_node under CPS.R70's directed-edge exception, and
  are written with designated initialisers.**
  - CPS.R70's exception reads "which are both node ids or node indices".
  - The node 8 spec keeps from and to adjacent and requires designated initialisers for flat_stretch.
  - ridges gets a type distinct from stretches: the two vectors mean different things and no exception covers them.
  - Both spec changes are made with the node 8 amendment of the step failure table.
- **328. The user, 2026-12-21: Every question in §5 of both node 8 specs is approved as recommended.**
  - Decisions spec: 21 appended failure kinds, the flat ring's 12 clauses kept as 12 (Q1); the driver pushes a refusal's
    diagnostic from find_refusal_diagnostic, seam S9 (Q2); several_rings keeps its name (Q3); Q4 is SSC.D327.
  - Proof spec: two new issue notes for the 42 cells (Q1); K2, its sibling and fuzz 199 are red (Q2); the exporter may
    compute the six moved specimens (Q3).
  - Seam S21, node 9's frame-check line, is in neither table: proof decision 25 puts it to the user with node 8's
    implementing change.
  - The spec amendments (SSC.D323, SSC.D327 and these answers) are made to docs/holed-solver-spec when it is integrated.
- **329. Lint lock review, cycle 1: two rulings.**
  - F4 is declined. SSC.D325's refusal of a moved HEAD covers lint and check, which report a commit. The tooling sample
    proof reports none.
  - F5 is upheld as wording only: lint decision 90 states that a holder killed between starting a clang process and
    assigning it to the job leaves a suspended process that never runs.
- **330. The user, 2026-12-21: The walk of cuts in a struck segment is bounded by the number of cuts the layer records,
  not by upstream's 64 hops.**
  - A sound walk passes each cut once, so it ends on every input upstream completes, with the same pieces, and a cycle
    of broken links still ends it.
  - It is a registered difference, with a passing test on the 202-vertex comb of F1 in the Opus audit of
    8b24811..d5d81f9. Whether that input still takes a step of two rings is checked then, which settles single-loop
    decision 6.
  - Events decision 5, single-loop decision 6 and the difference register are amended once the splits unit is on the
    arc, since it moves text in the events spec. layer_links itself waits for the freeze to lift.
- **331. The user, 2026-12-21: agent-check and validate-changes are kept.** The user keeps them if they cause no issue.
  Neither is part of check, test or verify, so no gate depends on them. Their audit findings (F9, F23 to F26, F36 to
  F40) are real faults in their own answers, and are fixed as audit fixes, F36 and F37 by naming them in CLAUDE.md's
  command table and in the foundation spec.
- **332. The user, 2026-12-21: Nodes 7, 9 and 10 are integrated in parallel, with one reconciliation per node, and final
  merging and verification serial.**
  - Each branch finishes review and revision in parallel. Then one integrator per node stacks that node's branches and
    resolves its conflicts once. Stacks merge into the arc and are verified one at a time.
  - The fast hypotenuse stays off node 7's stack until the SSC.D314 comparison.
  - Where nodes share code (the oracle exporter for 7 and 10, the lint configuration for 9 and the lint lock), the stack
    merged later reconciles it.
- **333. Node 7 unit 6, splits, is merged into the arc, and the arc's figure is 4,769 passed with one named red.**
  verify passed at e586e31 on the three closing presets; the red is unchanged from SSC.D324. The amendments SSC.D330
  held back for this merge are now due.
- **334. Fast hypotenuse review, cycle 1: two rulings.**
  - Style F4 is declined: compute_hypotenuse keeps the plain root SSC.D293 gives, rather than calling size_of_vector,
    whose cost there is unmeasured.
  - Safety F2 is upheld: the asserted bounds are not proven for the events 50 and 52 operands, so under SSC.D293 those
    sites use compute_hypotenuse_slow unless the bounds are proven, and the header's claim about unit-space differences
    is corrected.
- **335. The user, 2026-12-21: Closing node 1's unit 2 is high priority, and is done before the new-code freeze lifts.**
  It is `verify all` on all fifteen presets (SSC.D86), run on the arc head once node 7's stack is merged. It also
  settles the fifteen-preset run that SSC.D208 calls for after the splits unit added to the environment check, which was
  closed on three. Nine presets have never been built, so failures are likely.
- **336. Viewer build revision c047c93: its five rebuttals are upheld, and viewer check closing INCOMPLETE is accepted
  until a frame check exists.**
  - Upheld: safety F7 and style F2, F4, F5, F15, F16. The specs place run_viewer and check_viewer in builds.py, the
    exits require the window tidy pass to move, and importing the preset name from builds would be a cycle.
  - Waiting on the user: the Apache-2.0 text in the notices was copied from Git for Windows' local openssl LICENSE file,
    a source SSC.D303 says the user approves.
- **337. Bisector review, cycle 2: two rulings.**
  - Safety F1 stands: find_wall_bound drops its missing-target skip, as upstream has no such guard (SSC.D262).
  - The two-zeros row no input can build (cycle 1 safety F5) is filed as an issue note under CT.R15 and its comment
    corrected. No seam is added for it.
- **338. The event order revision renames its hypotenuse calls to compute_hypotenuse_slow.** coincident_events.cpp:110
  and :146 and event_order.cpp:280 at 71932f8 would otherwise bind to the fast form on merging b92ca0e, with no textual
  conflict (SSC.D314). The hypotenuse revision's rebuttal of safety F3 is upheld: SSC.D293 names the two functions.
- **339. Node 10 data review F19 is upheld:** the numeric gather asks for the geometry queries alone rather than running
  the whole geometry recorder and its checks, so a fault in one data set does not fail the other's export.
- **340. Terminal ladder revision ead99e7 is accepted.** Its rebuttal of style F19 is upheld: the range-for it asks to
  replace would need all_of, which node 7 decision 47 bars. parallel_closure.{h,cpp} and diagnostic_construction.{h,cpp}
  are accepted, and node 7's integrator adds them to the events spec's file list, keeping one get_interior_edge
  overload, to_interior_slot and one not_a_number.
- **341. The user, 2026-12-21: The Apache-2.0 text in the viewer's notices stands, with Git for Windows' local openssl
  LICENSE as its source.** This answers the item SSC.D303 left open and SSC.D336 put to the user.
- **342. Node 7 is stacked on feature/node7-integration:** the arc head, then bisectors b4ffbe5, terminal ladder
  ead99e7, event order 5cda71f and the oracle data eee858b. The fast hypotenuse stays off (SSC.D314). Event order's
  rebuttal of style F5 is upheld: the shared not_a_number arrives with integration (SSC.D315).
- **343. Node 9's demo document revision d910616 is accepted, and node 9 is stacked on feature/node9-integration.**
  - Safety F3 is accepted as a limit: the standard library has no rename that fails when the target has changed, so a
    second writer can be overwritten.
  - Saving stages in a `<path>.saving` directory to close safety F1, which differs from SSC.D237's wording: the
    integrator amends the specs that state it. A directory a crash leaves behind blocks saving that path until it is
    removed, and the staged-write refusal has no row (CT.R15), so both go in an issue note.
- **344. The lint lock audit fixes are merged into the arc.** verify passed at 2b3ecdf with 4,769 passed and one named
  red on the three closing presets, and tooling passed 500 tests. The restriction of SSC.D322 on trusting a check that
  waited for the lock is lifted for trees holding this merge.
- **345. The user, 2026-12-21: The three geometry measures are exempt from the environment refusal.**
  compute_strip_area, compute_ring_area and compute_boundary_scale check nothing, and DIFF-06 and their header say their
  bits are guaranteed only in a supported floating-point environment. This answers safety F5 of the node 10 geometry
  review.
  - The geometry layer calls them only after its entry point has checked, so no solver or geometry output loses the
    guarantee.
  - The user's reason: many small rings are likelier here than one huge one, and the cost of handling a refusal
    outweighs the marginal consistency.
  - Node 10's integrator amends DIFF-06 and the header.
- **346. Node 10's data revision 25cc3bd is accepted, and node 10 is stacked on feature/node10-integration, on top of
  node 7's stack.**
  - Proof decision 4 gains the wording for safety F5: a strips digest takes no street_calls or corner line, and an empty
    projection has no line, so its digest is that of no bytes.
  - The --jitless subset stays (style rebuttal F1 upheld), and geometry proof decision 1 names it.
  - The rebuttals of style F3, F6, F15 and F24 are upheld: the first three name code that arrives with node 7's data.
- **347. The user, 2026-12-21: When the freeze lifts, finishing nodes 7 and 9 is the priority.** Node 7 gives a C++
  solve that runs end to end, and node 9 a window, which can show recorded solves before node 7 is done.
- **348. Node 10's stack 1b5cc4b is built, and data style findings F6 and F15 are now owed.** Their rebuttals held only
  until node 7's data was beside node 10's: one core loader, and one shared case-file half of writtenFiles and
  expectedFiles. They go with node 10's first repair round. compareTrees keeps 25cc3bd's (full, jitless) order, which
  the integrator's brief had from the older commit.
- **349. The user, 2026-12-21: The roadmap gains a spike: a Bevy wrapper.** It asks whether Bevy can use the library
  through a wrapper or needs a Rust port. It is not a node, nothing waits on it, and it is not scheduled.
- **350. The user, 2026-12-21: The Bevy spike launches when the freeze lifts, beside the close of nodes 7 and 9.** A
  failed web build would not by itself rule out a wrapper: the TypeScript solver already serves browsers with three.js.
- **351. Node 7's drafted work is merged into the arc, and the arc's figure is 4,907 passed with one named red.** Units
  5, 8, 9 and 10 and the oracle data join units 1 to 4 and 6. verify and tooling passed at fd04251. Unit 7 and units 11
  onward are unwritten. Now due: node 1's unit 2 close (SSC.D335), the C++ audit fixes (SSC.D322, SSC.D323), and node
  10's verify.
- **352. Audit fixes be0e50b: the rebuttal of style F7 is upheld.** The switches in causality_check.cpp and refusal.cpp
  are not converted to tables in an audit fix. They are candidates for later, under the user's preference behind
  SSC.D323.
- **353. The user, 2026-12-21: An Opus audit runs once nodes 9 and 10 are merged, and is the last item before the
  new-code freeze lifts.** Its range starts at d5d81f9, where the last audit ended.
- **354. The user, 2026-12-21: The reflex defect is fixed in the TypeScript and in C++.** The user authorises a delegate
  to change the upstream repository for this fix alone.
  - The rule: where the two parent weights differ and the parent walls' cross product is outside the angular resolution,
    reflexness is the cross product's sign; otherwise upstream's dot test stands. Equal-weight results are unchanged by
    construction.
  - Upstream first, on its own branch, unpushed. C++ then follows that commit with a re-pinned oracle, once nodes 9 and
    10 are merged. The known red then passes.
  - Measured effect: SSC.F127.
- **355. Node 9's drafted work is merged into the arc, and the arc's figure is 6,178 passed with one named red.** verify
  and tooling passed at 31a87fc, and viewer check built SDL and Dear ImGui and ended INCOMPLETE for want of a frame
  check. The window, its frame check, the interaction and the worker are unwritten.
- **356. Node 10's drafted work and the Opus audit's C++ fixes are merged into the arc, and the arc's figure is 6,348
  passed with one named red.** verify and tooling passed at 28fee53; oracle check passed on the stack before the fixes
  were added, which changed no oracle file. Of the drafted code, only the hypotenuse branch is unmerged. Node 10 changed
  the environment check, so its closing on all fifteen presets falls to the unit 2 close (SSC.D335).
- **357. The user, 2026-12-21: Spent worktrees are retired, keeping only node 7's data search scripts from their ignored
  files.** This narrows SSC.D265: working notes and review copies inside worktrees are process residue and go with them.
  - The scripts, which hunt for inputs that reach untested branches, are copied to Saved/retired-node7-search-scripts in
    the main checkout, untracked. Unit 7 onward will want them.
  - Kept: the audit-1 and msvc-probe worktrees, the viewer spike and any unmerged branch's worktree. Branches are not
    deleted. The main checkout's Saved/ is untouched.
- **358. The user, 2026-12-21: Session 9's headline: node 7 to a first C++ solve as the main line, with node 9's window
  beside it as the early visible result.** Node 7's order is pricing and the simple endings (units 7, 11, 12), layer
  handling (13 to 18), the driver and public solve (19, 20), then proof (21 to 23); unit 7 and units 13 and 14 can be
  written side by side. The window replays recorded solves until unit 20 lands. The Bevy spike runs alongside
  (SSC.D350).
- **359. The user, 2026-12-21: Lint is made cheaper after the freeze lifts, and runs in full at a gate.**
  - The ARM64 pass runs only where it can differ from x86-64: 6 of 472 files hold a preprocessor conditional today.
  - Each file's result is cached, keyed on its contents, everything it includes, the settings and the tool version.
  - A full run, uncached and with both targets on every file, is required at an appropriate gate such as before a merge
    to main. The lead reads the user's "full uncached run" as including both targets.
  - It goes early among the post-freeze work, since it speeds everything after it. Which checks dominate is unmeasured
    and is measured first.
  - **AMENDED by the user, 2026-12-21:** Standard CI is cached and runs ARM64 only for files whose directives branch on
    the architecture, today tests/fp_control_register.h and .cpp, 2 of 472 rather than the 6 that hold any conditional.
    A merge to main lints every file on both targets with no cache.
- **360. The user, 2026-12-21: The first work after the freeze lifts is restricting the ARM64 lint pass to files that
  branch on the architecture.** It is small and removes duplicated work of no value. The per-file cache of SSC.D359
  follows it early. The headline of SSC.D358 is unchanged.
- **361. All the drafted code is merged and the spent worktrees are retired.** The last merge is 0a4a7ea, verified at
  aa495af: 6,351 passed with one named red on the three closing presets, the arc's figure. 50 worktrees are removed;
  audit-1, msvc-probe, viewer-spike and benchmark-spec remain. Node 8's decisions 28 and 41 now name the hypotenuse they
  mean, since compute_hypotenuse is the fast form. The user sets a hard stop: the C++ side wraps here.

## Findings

- **F123. A topic branch's earlier merge can silently drop files and manifest rows, and a later clean merge of the arc
  head keeps the loss.** (the node 7 unit 6 cycle 2 safety review, 2026-12-21) Merge f713b7c on feature/solver-splits
  removed headless_demo_class_tests.cpp and headless_demo_look_tests.cpp from the test target, and eight headless_demo
  rows from the manifest, while test_main.cpp still calls their registrars. The target could not link. Before
  integrating any topic, compare the merged tree with the arc head for removed registrations and manifest rows.
- **F124. Upstream's 64-hop cut walk is reached by a valid single loop, and upstream then solves it incomplete.** (the
  Opus audit of 8b24811..d5d81f9, 2026-12-21) A 202-vertex comb (66 equal notches under a flat wall) gives
  multi_ring_step_refused and 4 unresolved edges on upstream 206b78d, and solves completely with only that bound raised.
  The same input takes a step of two rings, so single-loop decision 6 is false as written. The reproducing input is
  finding F1 of Saved/Reviews/feature-standalone-solver/audit-opus-8b24811-d5d81f9.md. layer_links, which ports the
  walk, is not yet written.
- **F125. The arc head does not build on MSVC.** (the audit 3 repair's verifier run at 302e1ee, 2026-12-21)
  tests/headless_demo_look_tests.cpp line 34, from the unbuilt demo drawing commits and already on the arc before the
  audit repair, draws C4365 (int to uint32_t in a std::pair) under /WX. On the two presets that built,
  windows_clang_sanitised and linux_gcc_fma, 4,717 passed with the one named red. tooling passed with 484 tests. check
  had two include findings in the repair's new reflex rows file.
- **F126. Upstream's arrivalsShareMoment says an infinite arrival shares a moment with a finite one, and the port does
  the same.** (the C++ audit fix implementer, 2026-12-21, reading upstream 206b78d) The comparison comes to Infinity <=
  Infinity. No test pins it. Whether a solve can reach it is unchecked and is to be settled when its callers, unit 7
  onward, are written; until then it is a suspected oracle defect under CT.R12, not a known one.
- **F127. Judging reflexness by the cross product when parent weights differ changes no final graph in the 1,071-case
  corpus and one in the 136-case solve set.** (a measurement delegate, 2026-12-21, on an instrumented scratch copy of
  upstream 206b78d) The changed case is weighted_rosters broken_polygon: its topology changes, it stays complete and its
  four causality-violation diagnostics go. Whether the new graph is correct is unchecked. The candidate keeps upstream's
  dot test when the two parent weights are equal. Along the unpatched run the two tests disagree on 2 edges of 1 corpus
  case and 196 edges of 28 solve-set cases, in both directions, all at unequal weights. Unequal weights are thinly
  covered: 80 corpus cases have them. Scripts and tables were in the session scratchpad.
