---
title: "Standalone Solver: Session 9 Journal"
type: workflow
area: core
status: active
date: 2026-12-21
record_of: [standalone-solver-vision.md, standalone-solver-roadmap.md, standalone-solver-scope-decisions.md]
---

# Standalone Solver: Session 9 Journal

**Superseded as head by [session 10](standalone-solver-journal-10.md),** closed at a new session, the user boarding the
lead after session 9's wide fan-out on 2026-12-22 with decision 409 and finding F138. Continues [session
8](standalone-solver-journal-08.md). Decisions continue at 362 and findings at F128, cited project-wide as SSC.D362 and
SSC.F128.

## Reading order for a fresh context

1. §2, §4 and §5 below, then §3 for the operational manual.
2. Earlier decisions and findings only where this journal cites them, each with `journal.py show <id>`. **Do not read
   any journal end to end**, this one included.

## 1. The arc's charter

Convert the UE C++ straight-skeleton package into a standalone, MIT-licensed C++20 library with a host-free demo (SSC.D1
to SSC.D4). The vision is standalone-solver-vision.md, the scope is standalone-solver-scope-decisions.md and the route
is standalone-solver-roadmap.md, all beside this journal.

## 2. State as at bootstrap

Measured on 2026-12-22 in Claude Code at the close of session 9. feature/standalone-solver is based on d736cb1 on main
and holds every drafted line of code that was verified: gate 2's tooling fixes, the C++ reflex port with the oracle
pinned to 6ae0121, the Opus audit's fixes, the ARM64 lint scope with `check-full`, and **wave 1 (integration/wave-1,
merged): node 7 units 7, 13 and 14, unit 21's solve_index and invariants, node 9 units 1 and 2.** The roadmap is updated
(merge of docs/roadmap-wave1).
- **Verified figures (SSC.F133, SSC.F135):** `verify all` passed 6,802 on each of the fifteen presets with no named red,
  pictures byte-identical on all fifteen (the verifier's own hashes), `check` (2 of 531 files on ARM64), `check-full`
  (531 of 531, same 21 waivers) and `tooling` (573 tests) PASS. The three MSVC presets passed on 38979e0 after the C4365
  repair; the other twelve on 3ca500a; between the two only a journal changed.
- **The freeze is lifted (SSC.D376). No merge to main until nodes 1 to 9 are complete (SSC.D375).** Pushes are the
  user's: origin/feature/standalone-solver held session 9's early merges when checked; the arc branch was ahead of it by
  30 commits at the end.
- **Wave 2 is written, reviewed and revised once, and nothing of it is merged or built. Every agent had finished at the
  close.** Tips: node 7 unit 15 at 81c02ac, unit 16 at 60442a5, unit 17 at 0c39b8b; node 9 units 3+4 at 96911b4, unit 6
  at 29c94f5, unit 9 at cd2099b, unit 11 at 909d11b. **Node 7 units 11+12 (5127b92) are reviewed twice and not revised:
  their revision is the first dispatch of the next session** (rulings SSC.D404; style findings SSC.F138). Each branch is
  in its own worktree beside the repository (node 9 unit 11's is under Saved/worktrees). Rulings: SSC.D392 to SSC.D397
  and SSC.D401, D403, D405 to D407 (the revisions' own records) for wave 2, SSC.D383 and SSC.D384 for wave 1. **Unit 11
  also needs a small second revision** (SSC.D407: the frame check never shows a window; the show-after-first-frame
  rule is a pure function tested without `SDL_ShowWindow`).
- **Other live branches:** feature/n7-unit-21-wavefront-dormant (17cf516; never merged: unit 19 takes its pair,
  SSC.D379, SSC.D391); feature/bevy-spike (597a16d; not merged: the spike's crate and findings, SSC.D389);
  fix/arm64-lint-scope and the other wave 1 branches are merged and their worktrees can retire after their notes are
  copied out (SSC.D265); docs/benchmark-spec and feature/viewer-spike are older, parked.
- Upstream (procedural-geometry-ideas) is on fix/weighted-reflex-test at 6ae0121, unpushed, its untracked Saved/ (about
  123 MB of earlier review output) untouched.
- The Opus audit last covered d5d81f9..2715295 (SSC.F130). **Three or more work units have completed since, so another
  is due (arc-lead trigger) and is required before any merge to main.**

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

1. **Start here: read what the agents left, then integrate wave 2.** Do not dispatch before this step.
   - For each wave 2 branch (state above) read its tip commit and its newest working note under Saved/Reviews/ (the
     revision note, `*-answers.md`, `revision-note.md` or `working-note-cycle1.md` beside the unit's reports under
     Saved/Reviews/standalone-solver-s9/ and Saved/Reviews/n7-unit-NN or n9-unit-NN). A revision that did not finish
     shows as a tip equal to the pre-revision commit: re-dispatch it from the rulings (SSC.D392 to SSC.D397). Units
     11+12 are ruled (SSC.D404) and need their one revision; unit 11 needs its small second one (SSC.D407). All seven
     other wave 2 revisions had landed at the close, so this step may start with the integration.
   - Merge the revised branches into integration/wave-2 cut from the arc head, in the order node 9 units 3+4 first
     (session.h), then 9, 6, 11; node 7 unit 16 before 17, with 15 and 11+12 around them. Expect textual conflicts at
     the shared registers (tests/CMakeLists.txt, tests/test_manifest.txt, solve_stages_rows.h and
     solve_stages_tests.cpp, solver/CMakeLists.txt, numeric_unity.cpp, unity_smoke.cpp, demo/CMakeLists.txt,
     interactive_demo_*.cpp): keep both sides, then compare source lists, registrations and manifest rows against every
     parent (SSC.F123). Known collisions: `make_diagnostics()` in node 9 units 9 and 3+4 (each is told to rename its
     own); `find_site` and `is_weighted` shared by units 9 and 3+4 through one internal header (the second to merge
     takes the first's); the `layer_link_slots.h` and `exterior_graph` changes by unit 17 against unit 15 and 16.
   - One verifier on the merged tree: `check`, `check-full`, `verify all` (fp_environment.cpp and fusion_probe.h change
     again with unit 11+12's probe), `tooling` (Scripts change again with node 9 unit 11), then `viewer check` once
     units 3+4 are beneath unit 11, and the exit 13 fresh-clone proof. First MSVC builds fail on includes, C4365 and the
     like: expect a repair round. Expected figure: 6,802 plus the wave 2 rows (about 45, 30, 33, 20, 60, 42, 58 and the
     units' own): the verifier reports its count and names any difference.
2. **Rule Q6 with the user:** SSC.D396 decided it provisionally, (b) `select_diagnostic` moves the step to the result;
   the user was asked and had not answered at the close.
3. **The Opus audit is due** over 2715295..the wave 2 head (three work units have completed since the last, and one is
   required before any merge to main), dispatched after wave 2 is verified. Hold its revisions until the next gate
   closes, as SSC.D370 did.
4. **Dispatch wave 3, after wave 2 merges:**
   - Node 7: units 18 (needs 15, 16 and 17), then 19 (the driver and public solve; it takes step_input.h and enables the
     dormant wavefront pair on feature/n7-unit-21-wavefront-dormant: two sources in tests/CMakeLists.txt,
     `add_wavefront_invariants_tests()` and its suites.h line, 12 manifest rows, SSC.D379 and SSC.D391), 20 (the first
     whole solve), then 22, 23 (proof; recheck proof 17's 33 known reds, which predate the reflex fix; `CLAUDE.md`'s
     parity line goes to the user at unit 23), and unit 24 (the demo's move to a solved source, in the roadmap and the
     unit list now). Settle SSC.F126 where unit 8's event order and other callers of `do_arrivals_share_moment` are
     written.
   - Node 9: units 5, 7, 8 and 12 to 15 (written-ahead stack on wave 2), then 16 to 20 after node 7's unit 20. **Q9 is
     the lead's to settle before unit 7**: find "node 4's test table" that `canvas.<id>` counts against (exit 1) in node
     4's spec and tests and record it (SSC.D390). Unit 12's spec line must say holed records replay as recorded (S21
     waits for node 8, SSC.D390). Unit 8's ids come from the shown outcome (Q10 ruled).
   - Node 10's rest, node 8's code and the benchmark spec's six questions stay as the roadmap has them.
5. **Tooling to fix once node 9 unit 11 has merged (it edits Scripts/builds.py):** `compare_pictures`
   (builds.py:320-332, called from dev.py:158) skips a preset with no pictures folder and prints `pictures: PASS`: a
   preset whose test passed but whose folder is missing must fail or end INCOMPLETE (SSC.F135).
6. **Bevy package (SSC.D389):** edit CLAUDE.md's "Godot is the only engine package here" line through a delegate; draft
   the vision's wording for the user to apply (the vision is theirs). The crate on feature/bevy-spike is adoptable after
   node 7, a lint scope for its 71 shim findings, a dev.py operation, a pinned Rust version and vendorable build.rs
   paths. C interface only if it stays simple; bindgen or cbindgen over the C header is untried.
7. **The per-file lint cache (SSC.D359)** is next in the lint line after the ARM64 scope; not started. The full uncached
   two-target run is `check-full`, the merge-to-main gate.
8. **Housekeeping:** retire merged worktrees (copy out ignored notes under Saved/ first, SSC.D265); the stale fix/*
   branches of earlier sessions; the git-ignored Saved/worktrees. Update the roadmap again when wave 2 merges (it lists
   units 15 to 17 and 3+4, 6, 9, 11 as written and in review, and omits units 11+12).
9. **Q6 is settled (the user confirmed (b), 2026-12-22, SSC.D396):** drop item 2 above ("Rule Q6 with the user") and
   treat select_diagnostic moving the step to the result as ruled.
10. **Two follow-ups from node 9 unit 9's revision (SSC.F137):** reconcile `is_record_shown` (unit 9) with the shown-origin accessor units
    3 and 4 add under SSC.D396, so exactly one such function exists; and write the issue note for the label's
    unreachable edited-case condition (CT.R15) per the notes-protocol before the wave 2 merge.
11. **Units 3 and 4's third revision (SSC.D408):** make an empty edit history unrepresentable (`edit_history` as `first`
    plus `later`, `edits` paralleling `later`); check first that `solve_input` has a sensible default for `first`. It is
    small, and runs beside the wave 2 integration.
12. **A one-time sweep of the specs' rosters for types whose members must agree (CPS.R68), ordered by the user
    (SSC.D409):** list each candidate with the invariant it would protect, or the absence of one, judged case by case
    in both directions (a struct whose members must agree; a class that guards nothing); it changes nothing by itself,
    and each change is ruled before it is dispatched. Start with the node 7 and node 9 rosters.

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
17. **Merges drop registrations silently** (SSC.F123), twice this session. Compare source lists, registrations and
    manifest rows with both parents after every integration.
18. **First builds of unbuilt work fail.** Every stack but node 10's second run needed a repair round, mostly on
    includes, incomplete types, MSVC's C4365 and waivers in tooling's scratch copies. Implementers that lint all changed
    files before the verifier saved rounds.
19. **The session scratchpad is shared by delegates, which overwrote each other's scripts and logs.** Give each a
    subfolder of its own.
20. **A verifier killed a healthy run as hung:** dev.py's redirected output is buffered for many minutes. Say so in
    verifier briefs.
21. **Waiting on the user:** the benchmark spec's six questions (docs/benchmark-spec, unmerged); node 9's frame-check
    line at node 8's implementing change (seam S21).
22. **Parked:** the fast hypotenuse switch waits for SSC.D314's differential; standalone-solver-scope-decisions.md is
    over its 500-line budget; the rebutted switch-to-table candidates of SSC.D352; node 7's data search scripts are
    untracked in Saved/retired-node7-search-scripts and are wanted from unit 7 on (SSC.D357).
23. **The upstream reflex fix cures fuzz 199** (uncommitted when the session closed, on fix/weighted-reflex-test). Node
    8's proof spec and SSC.D328 keep fuzz 199 red, and holed-guard's specimen changes: amend them when the fix is
    ported. ISSUE reproducers 2a, 2b, 3a and 3b stay open upstream.
24. **The upstream reflex fix is committed, 531ca56 on fix/weighted-reflex-test**, unreviewed and unpushed; this
    supersedes the note above that it was uncommitted. The delegate was stopped before it reported. The upstream
    checkout is left on that branch: switch it to its default branch at 206b78d before any oracle run. An untracked
    Saved/ there was never accounted for. core's before figure is unchecked.
25. **Session 9's lessons for the manual.** (a) **A new unit's first MSVC build fails on warnings-as-errors** (C4365: an
    int literal initialising an `optional<size_t>`, SSC.F134): implementers lint but cannot build MSVC; expect a repair
    round on every wave. (b) **Merges of parallel branches conflict at the shared registers, always by pure insertion**:
    keep both sides, then check manifest totals (6,378 plus each branch's rows gave 6,803) and the source and
    row-function lists. (c) **An implementer can leave the shared checkout on its own branch**: after each dispatch run
    `git status --short --branch` in the main checkout before merging. (d) **Writing the journal while a verifier runs
    dirties the tree under it**: it touched no build input each time, but a verifier's record may say the tree was
    dirty. (e) **`journal.py show` from a worktree does not resolve this arc's newest ids**: implementers read them from
    the main checkout. (f) **Lint takes turns across worktrees**: eight parallel implementers queue on the clang stage;
    that is slowness, not a fault. (g) **Implementers who re-lint only the last file** after a fix round leave findings:
    briefs say to re-lint every changed file. (h) **The shared "units 13 and 14" hazard**: `count_exterior_steps` and
    `get_adjacent_exterior_edge` read one past `loops` for a wall id past every loop; unit 17's revision guards it
    (SSC.D397); check that unit 15, 16 and 18's callers cannot reach it.
26. **Waiting on the user:** Q6 (SSC.D396, provisional); the vision's Bevy wording (the user applies it, SSC.D389); the
    benchmark spec's six questions (docs/benchmark-spec, unmerged); node 9's frame-check line S21 at node 8's
    implementing change; the user's own pushes. Settled this session: Q4, Q10, Q11, S21's deferral (SSC.D390), the extra
    specimen and scan 2072 red (SSC.D368, SSC.D369), the Bevy rulings (SSC.D389).
27. **Corrections of earlier open items.** "Nothing is pushed" (§2 of earlier journals) was stale: the user pushes
    periodically. Open item 12 of the session 8 list, "bit-exact parity is not yet shown for a whole solve in C++",
    still stands until node 7's unit 20. The audit's F1 (check_graph_shape) has no caller yet: the first geometry entry
    point that calls it records the new refusal in solver/CHANGELOG.md (SSC.D372). The `hypotenuse.h` fast form stays
    held (SSC.D314): no site uses it. `ISSUE-agent-check-hand-parsed-header` is filed and unfixed; node 7's
    `ISSUE-failure-not-memoised-untestable` and `ISSUE-jittered-ring-clearance` are filed.
28. **Two specs are over the 500-line review threshold:** single-loop-events-decisions.md is at 501 lines (the port's
    events decision 12 amendment took it to 500, a later edit one over) and standalone-solver-scope-decisions.md is at
    505 (parked since session 8); the next amendment to either splits it. The third schema warning, lint-decisions.md
    depending on an unfinished foundation spec, is old.

## Decisions

- **362. The user, 2026-12-21: Session 9 works the four gates in order, starting 2026-12-21: gate 1 (reflex fix,
  upstream review first) and gate 2 (audit fixes for agent-check and validate-changes) are dispatched in parallel, as
  they share no files.**
  - Gate 3 (verify all) and gate 4 (Opus audit from d5d81f9) follow in that order, one verifier at a time (SSC.D196).
    The freeze (SSC.D318) holds until gate 4 and its fixes close.
  - The user's instruction: proceed immediately with delegates.
- **363. The user, 2026-12-21: Gate 2 is bounded to one revision cycle.** The user, 2026-12-21: agent-check and
  validate-changes are not high enough priority to hold back real work.
  - After the revision of cycle 1's findings (safety F1 to F6, plus the style report's findings), any further review
    finding on them is filed as an issue note for later, and/or the tooling is quarantined as not yet production-ready.
    A second cycle does not run on them.
  - This bounds SSC.D331's fixes only. It does not move gates 3 and 4 or lift the freeze.
- **364. Gate 2 cycle 1 rulings (revision brief).** Safety F1 to F6 and the style report's findings are accepted and
  fixed, except these rulings.
  - Style F1 (agent_context.py hand-parses front matter instead of using get_frontmatters.py, which needs PyYAML): not
    fixed now; no new dependency for agent-check. Filed as an issue note instead, under SSC.D363's bound.
  - Style F14 (lint decision 95 cites SSC.D331 for viewer check's lock): fixed by citing SSC.D310, which owns the lock.
  - Safety F2 and F4 (unconfirmed): accepted as real. Style F2, F3, F4, F6 and F7 are fixed by consolidating: one shared
    git listing, one source-check path, one test helper, one description of validate-changes that the other places point
    to.
  - After this revision no second review cycle runs (SSC.D363).
- **365. Gate 2's drafted work is merged into the arc branch without a second review, as SSC.D363 bounds it.**
  fix/gate2-audit-fixes (1f31be0, then the revision f29df6c) merged --no-ff into feature/standalone-solver after
  68029b4, which holds session 9's journals.
  - The safety and style reports of cycle 1 were answered: style F1 is issue note
    ISSUE-agent-check-hand-parsed-header.md; F14 cites SSC.D310. Foundation decisions 96 and 97 now describe agent-check
    and validate-changes once.
  - It is unbuilt and unlinted. Its first lint, tooling run and build is gate 3's verifier on the arc head; any failure
    there is filed as an issue or the tooling quarantined, not re-reviewed.
- **366. Gate 1's upstream half is accepted at 6ae0121 without a second review, and the C++ port pins the oracle
  there.** The new commits are tests and a note on an unchanged 531ca56 source, and SSC.F129 shows each new case fails
  under the old rule.
  - The port is delivered by one cpp-implementer on fix/weighted-reflex-port, cut from feature/standalone-solver: the
    cross-product rule in C++, node 8's known reds and fuzz 199's specimen, events decision 12, the oracle pin, and the
    issue's closure. It returns unbuilt. A C++ review follows, then one verifier.
- **367. Reflex port cycle 1 rulings.** Both reports are accepted whole and the port goes to one fresh implementer for
  revision.
  - Signature: **`is_reflex(solver_state const&, edge_id)` stays.** The style reviewer showed it adds no include
    fan-out, while `(graph, sine_bar)` would add geometry_roles.h to a header 30 files include, and the header's role as
    the context's readers matches upstream. Events decision 12 fixes it. Single-loop-decisions.md:135 is corrected to
    match (style F7).
  - Safety F1 (hand-written cross and dot in the test can fail under the FMA presets, CSAFE.R15): fixed by reading
    detail::cross and detail::dot from vector_math.h, which the fp guard covers.
  - Style F1: `get_wall_basis` moves down into edge_queries so `is_reflex` and the test stop recomputing a wall's basis.
    Compile cost is no reason to decline (the team skill's rule).
  - Style F2 to F6, F8 and the smaller findings are fixed, including the shared outlines in solve_stages_checks. Style
    F18 (corner rows overlapping `l_vertex_3`, `square_vertex_0` and `weighted_convex_vertex_0`) is settled by keeping
    one row per case and removing the duplicate; no row may be lost from the coverage upstream's tests establish.
  - The port's holed-guard and scan 2072 questions are still open and go to the user and node 8, not to this revision.
- **368. The user, 2026-12-21: Scan 2072 is red as a sound row.** The user, 2026-12-21, agreeing with the lead: the
  correct answer is a complete solve, which the guard blocks and the solver does not produce, so it takes a failing test
  of the correct result like K2 and its sibling (SSC.D10, SSC.D328's Q2).
  - This settles the red-or-green question the port's implementer left open in node 8's proof spec (decision 17 and the
    Q2 row). Putting scan 2072 into the spec as a red row is made when node 8 is implemented, or when the port's
    amendments are next touched.
  - Still open: whether the one extra specimen (16 to 17, 26 to 27 cases) is approved, since SSC.D328 did not cover it.
- **369. The user, 2026-12-21: The extra specimen, scan 2072, is approved.** The user, 2026-12-21: node 8's holed
  specimens go from 16 to 17 and its size estimate from 26 to 27 cases. This extends SSC.D328's approval, which did not
  cover it, and goes with SSC.D368's ruling that it is red.
- **370. The user, 2026-12-21: The Opus audit starts on this stretch's final code, in parallel with gate 3, and its
  revisions wait until gate 3 closes.** The user, 2026-12-21, on the lead's proposal that the audit run beside gate 3
  instead of after it:
  - The audit begins as soon as the stretch's code is final: the arc head after fix/weighted-reflex-port merged. Its
    range is d5d81f9 to that head (SSC.D353).
  - **Whatever the audit finds is not revised until gate 3 is done.** Gate 3's repairs come first, then one small
    follow-up audit over those repair commits, then the audit's own fixes. The freeze (SSC.D318) lifts only after both.
  - This amends SSC.D353's "last item" ordering, not its range or its place before the freeze lifts.
  - The reflex port merged into feature/standalone-solver at the merge commit after 897d007, with no second review after
    its one revision (5c0fb0c).
- **371. Gate 3's repair is one fix to tests/interactive_demo_saving_tests.cpp, then one verifier on `check` and
  `test linux_arm64_gcc` alone, because SSC.F131 shows the other fourteen presets green.** The repair goes to a
  cpp-implementer unreviewed, the repair protocol's route for a build blip: fix, rebuild, move on.
  - A full `verify all` runs again on the final head after the audit fixes (SSC.D370), before any merge to main, so the
    per-preset picture byte-identity of linux_arm64_gcc is proved there, not by this narrow run.
  - Gate 3 is closed when this repair verifies. The follow-up audit over its repair commit, then the revision of
    SSC.F130's F1 to F4, follow.
- **372. The audit's four faults (SSC.F130) and the follow-up audit's F1 are fixed in one batch by one implementer on
  fix/audit-s9, then reviewed, then verified once with a full `verify all` on the final head.** Gate 3 is closed, so
  SSC.D370's hold on revisions lifts.
  - F1: amend geometry decision 14 to require edges.size() equal to num_exterior_nodes plus interior_edges.size(), and
    each interior_edges[k].edge_id equal to num_exterior_nodes + k, in check_graph_shape, with malformed rows for each.
  - F2: the copy_if predicate in split_validation becomes a plain loop, with a lint waiver entry for it as
    event_precedence and coincident_events have.
  - F3: direction_angle takes the sign bit from split_double, not std::signbit.
  - F4: hypotenuse.h's claim is corrected to what holds, and the test gets a row with non-power-of-two maxima that shows
    the fast and slow forms within one ulp and not bit-identical. A row that pins a measured true behaviour is not a pin
    of wrong output.
  - Follow-up F1: read_back's callers can tell an unopened file and a bad read from an empty file.
  - After the batch's review, the final `verify all` runs on the head; a merge to main still needs the user's agreement.
  - **AMENDED:** F2 needs no lint waiver: lint raises no finding on the plain loop, and a waiver that matches nothing is
    stale (lint.py:117). The implementer's no-waiver ruling is upheld by the safety review of 23908cd..632b3a6. Also:
    the first geometry entry point to call check_graph_shape must record the new refusal in solver's CHANGELOG.
- **373. Audit-fix batch cycle 1 rulings (SSC.D372).** Both reports on 23908cd..632b3a6 are accepted and go to one fresh
  implementer, and no second cycle runs unless the revision's diff is large.
  - Style F1: one sign-bit helper, shared through bit_classification.h (2 includers) instead of a second copy beside
    number_semantics' has_sign_bit; style F5's one-line reason for not using std::signbit stays at the helper. Compile
    cost is no reason to decline.
  - Style F2 and F9: read_back reuses the existing read_text rather than a third copy of the chunked read, keeping the
    property that an unopened file and a bad read are told apart from an empty file.
  - Style F3, F7 and safety F1: the old id-range check and the new slot check become one check, and the sum is compared
    to the edge count instead of subtracting. The old malformed rows stay, since they test refusal and still fail if the
    refusal goes; one of the two rows that end in the same state is dropped.
  - Style F4: a one-line comment on the split_validation loop says why it is not copy_if. No waiver is written
    (SSC.D372's amendment). Style F6, F8, F10 and the notes' form F11 to F14 (decision 14's lead sentence, the
    166-column line, the amendment marker) are fixed.
  - Safety finding 2 (no caller of check_graph_shape yet) needs no change.
- **374. The audit-fix batch is merged into the arc branch after its one revision (55f390c) and goes to the final
  `verify all` without a second review,** following SSC.D373. The merge is the arc head for that sweep.
  - The revision's riskiest part is geometry_checks.cpp's single merged interior-edge check and has_sign_bit's move into
    bit_classification.h; the sweep's shape-row and direction_angle tests cover both. The implementer chose to drop the
    row `edge_without_interior_record` and keep `interior_record_missing`, since SSC.D373 did not say which.
  - Expected figure per preset: 6,377 passed (6,373, plus the hypotenuse row and the shape rows net of the dropped
    duplicate), no named reds. The verifier reports its own count against that.
- **375. The user, 2026-12-21: No merge to main until nodes 1 to 9 have completed in full.** The user, 2026-12-21: there
  is still no working MVP of either solving (node 7) or the demo application (node 9), and node 8 must complete as well,
  so the first merge to main comes after nodes 1 to 9 are finished.
  - This replaces any earlier plan that treated the audit, the final sweep or the unfreeze as a merge point. The audit's
    merge gate (arc-lead's third trigger) and SSC.D359's full uncached two-target lint run are still required, but at
    that later merge and not before.
  - The arc continues on feature/standalone-solver. Pushes remain the user's.
- **376. The user, 2026-12-21: The new-code freeze is lifted.** The user, 2026-12-21, after the final sweep SSC.F133:
  the freeze (SSC.D318) ends, and every part of nodes 7 and 9 that can begin in parallel is dispatched at once, each in
  its own worktree: a wide fan-out again.
  - The ARM64 lint pass (SSC.D360) is first work and runs beside it. No merge to main (SSC.D375).
- **377. Wave 1 of the post-freeze fan-out is five implementers, each in its own worktree on its own branch cut from the
  arc head, returning unbuilt (SSC.D376, SSC.D358).** The table is Saved/Reviews/standalone-solver-s9/fanout-table.md;
  the unit lists it found are the untracked Saved/Reviews/feature-standalone-solver/node7-solver-units.md (23 units,
  SSC.D228) and node9-demo-units.md (22 units, SSC.D289).
  - A: node 7 unit 7 (pair pricing), which owns the solver-side registers (solver/CMakeLists.txt, unity_smoke.cpp,
    numeric_unity.cpp, fusion_probe.h, fp_environment.cpp, solve_stages_rows.h, solve_stages_tests.cpp) as the first
    unit to merge.
  - B: node 7 units 13 and 14 as one unit (layer_links, which 14 extends). C: node 7 unit 21's solve_index in
    tools/oracle_reader. D: node 7 unit 21's wavefront_invariants and solve_invariants, and the unwritten
    ISSUE-jittered-ring-clearance note. E: node 9 units 1 and 2 (interaction target, selection, edits), with the move of
    demo/drawing/src/index_lookup.h to the public headers and every picture byte unchanged (SSC.D289).
  - The tests/CMakeLists.txt, tests/test_manifest.txt and Scripts/lint_waivers.py appends collide by nature: each branch
    appends only, and the lead compares source lists, registrations and manifest rows against both parents after every
    integration (SSC.F123). Wave 2 (node 7 units 11+12, 15, 16, 17; node 9 units 3+4, 6, 9, 11) is dispatched after wave
    1's drafts exist, since it stacks on them.
  - **Gaps found by the table:** the demo's move to a solved source is in no numbered node 7 unit, called unit 24
    (demo/source/solve_source.cpp, a skeleton_svg switch, skeleton.single_loop.demo rows) and depends on unit 20; node
    9's open questions Q4, Q9, Q10 and Q11 stay open from SSC.D289, and S21 stays the user's, due with node 8.
- **378. Rulings on the solve_index draft (a5d69d6, node 7 unit 21), cycle 1: both reports are accepted and go to one
  fresh implementer on the same branch.**
  - Safety F1: the committed-data row expects a .trace only where the .case's outcome is not refused, since 132 traces
    exist for 136 cases and the four refused cases have none. F2: it asserts the one deviation is
    `sort regular_27 diff_67`. F3, F4: rows are added for three digits, leading zeros, an extra column and a bad name
    column.
  - Safety F5: the reader stays generic over families, and the committed-data check asserts the six roster families and
    their counts (4, 72, 53, 3, 2, 2). Safety F6: the reader accepts `diff_` and exactly two digits, as the spec writes;
    a wider register is a spec amendment when it is needed.
  - Style F1 and F2: a `planted_file::solve_index` value joins the shared planted-fault rows, and the sample moves into
    a samples header like its siblings'. F3 to F5, F7, F9, F10 and F11 are fixed (expect_read, one row per entry, the
    unreadable-file message, consume_digits reused). F6: the helper joins `make_oracle_path`'s job rather than carrying
    a `solve_` copy.
  - Style F8 (a second strong type for the family name) is declined: proof §1 fixes the split and moving `family_name`
    would touch 27 includers for nothing this unit needs. The missing pun-check rows for the new public types are added
    to public_types_pun_checks.cpp (foundation 23), append-only.
- **379. The wavefront_invariants pair of node 7 unit 21 stays dormant (compiled by nothing, registered by nothing)
  until unit 19 lands solver/src/step_driver.h with `step_input` declared exactly as single-loop-decisions.md §1 does,
  and unit 19 enables it** (17cf516 on feature/n7-unit-21-invariants).
  - Reason: `find_wavefront_breaches` takes `std::span<step_input const>`, and `step_input` is unit 19's type. A header
    made earlier by another unit would invent a second home for the type. Unit 19's brief names the three edits that
    enable it (two sources in tests/CMakeLists.txt, `add_wavefront_invariants_tests()` in test_main.cpp, 12 manifest
    rows) and carries the working note's list of row names.
  - The roadmap's node 7 row, which still lists the jittered-ring-clearance note as to do, is corrected at integration,
    not on the branch.
- **380. Rulings on node 9 units 1 and 2 (caca14a), cycle 1: both reports are accepted and go to one fresh implementer
  on the same branch and worktree.**
  - Safety F1 to F5: no camera with scale 0, NaN or infinity is ever produced or kept. A zero-size canvas, an
    overflowing extent and a tiny extent give no fit (nothing), not a degenerate camera; the wheel cannot strand a view
    at scale 0; the box centre is computed without overflowing for finite vertices (low/2 + high/2); pan and rescale
    report no outcome rather than a NaN centre; map_to_canvas and map_to_caller agree on refusing at scale 0.
  - Safety F6 to F10: rows are added for each missing case the review lists (zero-size canvas, overflowing extent, no
    loops or vertices, NaN, infinite and huge wheel turns, scale 0, pan at scale 0 or a non-finite centre, insert on a
    one- and zero-vertex loop, add_hole with non-finite, zero and negative half sides, weighted reverse of odd,
    one-vertex and empty loops).
  - Safety F11 (a*b + c contraction in canvas_view.cpp on the fma presets): the implementer finds how the demo's
    existing drawing code is protected on those presets and follows it; if the code is exposed it is fixed, otherwise
    the rebuttal cites the protection. Safety F12: the two `box_size` names are made not to clash.
  - Style: all 22 findings are accepted except two. `get_value` stays public beside `find_index` because they share the
    header and report_lines needs it (SSC.D289's Q14 named `find_index` and the move carries both); the oracle reader's
    duplicate `get_value` is declined, since the drawing cannot link the reader. The camera test file is split as the
    edit rows are; the range checks in edit.cpp are one helper; pick_lesser and pick_greater give way to `(std::min)`
    and `(std::max)` as panel_view.cpp and page.cpp use them, if lint permits.
  - The spec lines that disagree with the rulings (worker §1, demo 52, the inspection and pointer rosters, viewer 18, 22
    and 37, demo §4, and the moved header) are fixed in one documentation commit by the revision's implementer, except
    demo 52, which is unit 6's.
- **381. Rulings on the invariants draft (17cf516, node 7 unit 21), cycle 1: both reports are accepted and go to one
  fresh implementer, with these decisions.**
  - **The dormant wavefront pair leaves the branch.** Lint scans every .cpp under tests/ and the pair includes the
    absent step_driver.h, so `check` would fail on the branch; and its `add_wavefront_invariants_tests` declaration in
    suites.h (32 includers) is defined by nothing until unit 19 (style F25). It is kept on a separate unmerged branch
    feature/n7-unit-21-wavefront-dormant cut from 17cf516, and removed from feature/n7-unit-21-invariants together with
    its suites.h line. Unit 19's implementer takes the branch's files and the enabling edits (SSC.D379).
  - Safety F1: the test's causality copy is protected against contraction the way the other test code that does float
    arithmetic is (the implementer finds how, as for node 9's F11), or it uses the library's helpers. Safety F2: the
    implementer reads node 7 decision 17 and follows it literally; if duplicates are allowed the non-decreasing check
    stands and the rebuttal cites the decision. Safety F3 to F7: fixed (start from the wall edge's own source; the
    cycle-rank row renamed and given a plant above the hole count; rows for the N-connected-graphs finding, an allowed
    diagnostic with no finding, and the missing range and parent branches).
  - Style F1 to F23 and F26: accepted (the shared `changed_row<Outcome>` shape, one `join` and one prefix loop, get_edge
    and get_node, one floor constant, distinct overload names, one precondition comment, `spell` for diagnostic kinds).
    Style F24 is declined: the copy's own helper names are part of keeping it independent of causality_readers.h, which
    the proof spec wants.
  - The roadmap row's stale jittered-ring-clearance sentence is corrected at integration.
  - **AMENDED:** The style report's numbering differs from this ruling's: the finding about the causality copy's helper
    names (declined) is F25 and the suites.h declaration is F26; F24 is the pass-through wrapper
    add_membership_breaches, which the implementer inlined. The content of the ruling stands and the implementer
    followed it (revision 1942b3a).
- **382. Rulings on the ARM64 lint scope (127bdba, SSC.D360), cycle 1: both reports are accepted and go to one fresh
  implementer on the same branch and worktree.**
  - Safety F1: verify, verify all and validate-changes keep the narrowed `check`, as SSC.D359's amendment sets (standard
    CI narrow, the merge to main full). Decision 99 says plainly that `check-full` is the merge gate, run by hand until
    node 1's gate unit wires it. Safety F5: the equivalence on the real tree is shown by the verifier, which runs
    `check` and `check-full` on the clean commit; both ending PASS with the same waivers is the proof, not a scratch
    script on the samples.
  - Safety F2: the `clang -dM` run sets `kill_on_close` like every other clang run under the lock, and the lock test
    covers it. Safety F3: `__is_target_arch`, `__is_target_os` and `__is_target_vendor` join the rule. Safety F4: a
    standard `check` reports how many files the ARM64 target read. Safety F6 to F9 are fixed: decisions 49 and 50
    amended and the 2-of-472 wording reconciled with the 476 and 474 counts; the `-dM` failure goes into the report and
    a test drives it; the x86-64 slice is named and pinned; the rule tests cover the documented limits.
  - Style: all 22 findings are accepted: one representation of the target choice instead of three, "every file" spelt
    once, the shared DIRECTIVE and CONTINUED_LINE reused, the unreached-branch message true when only x86-64 ran, the
    lazy read's reason stated at the place it matters, dated counts removed from contract text, lines wrapped at 120 and
    lint-decisions.md kept under its 500-line budget (488 now).
- **383. Rulings on node 7 unit 7 (baf6623), cycle 1: both reports are accepted and go to one fresh implementer on the
  same branch and worktree.** The safety review found no deviation from upstream in collision.cpp, and accepted all
  seven interpretations except the 1e-12 tolerance.
  - Safety F1: the zero-distance row asserts exact bits (its stated reason for a tolerance is false: strict IEEE gives L
    2.8284271247461903, d 0.7071067811865475, units 4.0, position (0, 2)). F2: the failure-not-memoised gap gets its
    issue note, as the other CT.R15 comments cite one. F3 to F6: rows are added or strengthened (tied events given in a
    non-ascending id order so a no-op sort fails; NaN and non-finite rows for the phantom path and the best sort; a
    refused-strike reflex instigator in price_against_wall; weighted cancellation and a combined rate at the `<=`
    bound).
  - Style F1 to F31: all accepted: the duplicated acceptance check and adjacency ternary in collision.cpp become one
    each, the arrival wrappers take the `<role>_arrival` names and are not renamed back, the test helpers that copy
    existing ones (expected_split, make_strip_state and its siblings, make_colliding_edges) reuse them, and the repeated
    crossing states and wall-weight shapes become one each.
  - SSC.F126 is closed for unit 7: collision.cpp and its tests never call do_arrivals_share_moment, and upstream's
    arrivalsAreEqual is `compareArrivals === 0` at the held window, which the port uses. It stays open for unit 8's
    event order and node 7's other callers.
- **384. Rulings on node 7 units 13 and 14 (4df0da2), cycle 1: both reports are accepted and go to one fresh implementer
  on the same branch and worktree.** The safety review found no logic divergence from upstream's layer-links.ts, and
  accepted all seven interpretations.
  - **`layer_links.cpp` (694 lines) is split now, mechanically, before node 8 adds link_merge_gap_on_wall.** The
    writers, births and settling, and the struck-piece walk stay together in layer_links.cpp, since both change when the
    cut rules change and node 8's addition lands there (SSC.D280, S19). The partition queries and their helpers move to
    a new source, and the slot reads and writes to an internal pair included by both. **The declarations stay in
    layer_links.h as events §1's roster has them: a header may be defined across several sources, so there is no roster
    change.** `count_exterior_steps` moves into exterior_graph (13 includers; compile cost is no reason to decline).
    Each new source takes its registrations in solver/CMakeLists.txt, unity_smoke.cpp, numeric_unity.cpp with its
    pragma, and the fp_guard include pair.
  - Safety F1 to F8 (the settle row that passes under reverse order, the closed-ring row whose ring order equals index
    order, the untested branches, the weak merge-gap row) and F9 (bounds checks on write_neighbour and link_birth's
    store_links writes, with rows reaching edge_id -1 and out-of-range ids) are fixed. Safety F10 is declined: the eager
    ring matches SSC.D275's "the caller gives the ring", and its cost is one orbit per split.
  - **No solver/CHANGELOG.md line is owed:** layer_links.h and stored_links.h are private headers under solver/src, the
    changelog covers the public headers and the version covers the public API and the output (single-loop §1; units 1 to
    6 did the same).
  - Style F1 to F39 are accepted (the duplicated read_stored_widdershins, the shared self-substitution step, the six
    variant checks, the near-duplicate and nine-times-repeated test helpers).
  - At integration, unit 7's branch and this one both append at the same places in solve_stages_rows.h,
    solve_stages_tests.cpp, both CMakeLists, numeric_unity.cpp, the manifest and lint_waivers.py: keeping both sides
    resolves each conflict, and after the merge both rows-function lists, both manifest sets (54 and 50, plus any
    revision's change) and both source lists are checked (SSC.F123).
- **385. Rebuttal upheld: node 7 unit 7's style F4 (reuse expected_split and expect_split for the pricing rows) is
  declined.** The split pair fixes the event type to `interior_against_exterior` and requires a struck segment, so it
  cannot express a pricing row's converging or phantom event, which has none; reuse would need a wider split_checks.h (6
  includers) for no gain. This departs from SSC.D383's "all accepted"; the other 30 style findings and safety F1 to F6
  are fixed (revision f84efa7, unbuilt).
  - The issue note ISSUE-failure-not-memoised-untestable.md is filed and cited from the memo row. The NaN and infinite
    best-sort rows and the refused-strike memo row are hand-derived; a red there is more likely an arithmetic slip than
    a defect.
  - Integration risk, to check at the merge with units 13 and 14: the new names `wall_weights`, `set_wall_weights`,
    `make_crossing_state` and `make_diverging_state` in `skeleton_solver_tests::detail`, the `_index-core.md` line and
    the manifest tail.
- **386. The user, 2026-12-21: The Bevy spike writes adoptable code, not throwaway code.** The user, 2026-12-21: it
  explores in a way whose results can be adopted (a real crate, build.rs, interface slice and repeatable comparisons,
  built to the standard they would keep), assuming the concept holds; it stops only if a discovery rules the wrapper out
  entirely, such as a full Rust port being the only viable path.
  - This refines SSC.D350's spike. Its findings say which code is adoptable as it stands and what it needs first.
    Nothing ships before the vision and CLAUDE.md allow a second engine package, and nothing in solver/ moves.
  - Sent to the running spike delegate (feature/bevy-spike) on 2026-12-21.
- **387. Rebuttal upheld: units 13 and 14's style F25 (use copy_if in find_holding_piece) is declined.** The predicate
  computes `dot(...) < 0` on a double, which node 7 decision 47 and foundation 9 forbid inside a standard algorithm: it
  is the same class as the Opus audit's F2 (SSC.F130). Revision 80d70df is otherwise complete (safety F1 to F9 and style
  F1 to F24 and F26 to F39 fixed, F10 declined by SSC.D384), unbuilt.
  - Out of the mandate and unchanged: `count_exterior_steps` and `get_adjacent_exterior_edge` index `loops` one past its
    end when a wall id is past every loop, in both the old and the new code. It is a candidate issue note, to be settled
    when their callers are written (units 15 to 18).
  - Wave 1 integration: the six revised branches merge into integration/wave-1, cut from the arc head, in the order
    solve_index, invariants, node 9, ARM64 scope, unit 7, units 13 and 14. Unit 7 and units 13 and 14 will conflict
    textually where both append, and keeping both sides resolves it. The register lists, manifest sets and source lists
    are compared with every parent after each merge (SSC.F123).
- **388. Wave 1 is integrated on integration/wave-1 (5b0016e) from the arc head 917f377, and one verifier runs the whole
  tree.** Merged in order: solve_index, invariants, node 9's units 1 and 2, the ARM64 scope, unit 7, units 13 and 14.
  Textual conflicts, all pure insertions kept on both sides: tests/CMakeLists.txt (invariants), tests/test_manifest.txt
  (invariants, node 9, unit 7, units 13 and 14), and for units 13 and 14 also solver/CMakeLists.txt, numeric_unity.cpp,
  solve_stages_rows.h and solve_stages_tests.cpp.
  - Registrations compared with every parent (SSC.F123): the manifest holds 6,803 lines, the arc head's 6,378 plus 151 +
    29 + 123 + 59 + 63; solver/CMakeLists.txt lists collision and the three layer_link sources; unity_smoke.cpp and
    numeric_unity.cpp include all four; solve_stages_rows.h and solve_stages_tests.cpp each declare and call the six
    pricing and four layer-link row functions. The dormant wavefront branch is not merged.
  - The verifier runs `check`, `check-full` (the ARM64 scope's proof that the narrowed rule hides nothing the old run
    reported, SSC.D382), `verify all` (fp_environment.cpp and fusion_probe.h changed, so the sweep is on all fifteen
    presets, SSC.D208; it also proves node 9's drawing change moved no picture byte) and `tooling` (Scripts changed).
    Expected figure per preset: 6,802 passed, no named reds.
- **389. The user, 2026-12-22: The Bevy spike's findings are accepted (commit 597a16d on feature/bevy-spike, copied to
  Saved/Reviews/bevy-spike/findings-597a16d.txt), and the user rules on its three questions.** The spike found that a
  wrapper over solver/ works and a Rust port is not needed: 20,261 numeric rows and 190 boundary cases match the oracle
  bit for bit on MSVC, the pinned clang, and gcc and clang under WSL including aarch64 under qemu; the C interface beats
  cxx for the surface; wasm32-unknown-unknown fails as it stands and builds with a borrowed wasi-sdk libc++.
  - **The vision and CLAUDE.md are amended to allow a Bevy engine package** (the user: "Yes"). CLAUDE.md's "Godot is the
    only engine package here" line is edited by a delegate in a scheduled change; the vision is the user's own document,
    so the lead drafts the wording and the user applies it.
  - **For the web, the TypeScript solver with three.js is enough for now** (the user): the borrowed-libc++ wasm route is
    not taken further.
  - **The package keeps the hand-written C interface only, if it proves simple and workable** (the user's inclination,
    with the lead's recommendation): cxx buys fewer lines and fewer places to touch per new field on flat structs, but
    costs 29 crates against 3, cannot carry std::span, optional, variant, strong_value or std::function, builds a
    `-std=c++11` runtime that clang with the MSVC headers refuses, and is harder for wasm. Untried: generating the Rust
    declarations from the C header (bindgen or cbindgen) to cut the keep-in-step cost.
  - Adoption of the crate waits on node 7 (to widen the interface and run the solve goldens), a lint scope (71 findings
    on the shims, mostly raw pointers inherent to a C ABI, to waive), a dev.py operation, a pinned Rust version and
    vendorable paths in build.rs.
- **390. The user, 2026-12-22: The user's answers on node 9's open questions, 2026-12-22.**
  - **Q4 (SSC.D289): the known-defect label (demo 13) is shown only for a case opened from the list,** so the session
    holds no roster. Units 3 and 4, 9 and 14 follow it.
  - **Q10: a replayed record counts as a current result for the labels before node 7,** so node and edge ids show on
    records.
  - **Q11: if SDL 3.4.22's public API cannot write a PNG, BMP is acceptable for exit 7.** The measurement still comes
    first, by unit 11's implementer.
  - **S21: left until node 8's implementing change,** and unit 12's spec states that holed records replay as recorded,
    as the lead recommended.
  - **Q9 (which is "node 4's test table" that `canvas.<id>` counts against) the user does not know:** the lead settles
    it before unit 7 is dispatched, by finding the intended source in node 4's spec and tests, and records it.
  - Sent to the wave 2 implementers it affects (node 9 units 3+4, 9 and 11) the same day.
- **391. Node 7 unit 17's placement rulings (f849341 on feature/n7-unit-17).**
  - **`step_input` lives in its own header, solver/src/step_input.h, and unit 19's step_driver.h includes it rather than
    redeclaring it.** Unit 17's two child functions return it, and a second home for the type is the duplicate SSC.D379
    avoided. SSC.D379 is amended in effect: the dormant wavefront pair (feature/n7-unit-21-wavefront-dormant) now needs
    only step_input.h, so unit 19's enabling edits are the same three plus the include change.
  - Unit 17's working note was committed with `git add -f` under Saved/; it is dropped from the merge, since Saved/ is
    not tracked.
  - Wave 2 so far: node 7 units 15 (dc9a05e), 16 (36f0fe1) and 17 (f849341) and node 9 units 6 (09f8038), 9 (621dcd8),
    11 (a7a5cff) and 3+4 (4b283fc) are written and in review; node 7 units 11+12 are not yet reported.
- **392. Rulings on node 9 unit 6 (09f8038), cycle 1: both reports are accepted and go to one fresh implementer on the
  same branch and worktree.**
  - Safety F1 (a tall canvas allocates one crossing per row per edge: 1e9 rows is about 32 GB): `fill_even_odd` is
    bounded. A canvas or shape that would need more output than a stated bound fills nothing and the bound is named in
    canvas_drawing.h and demo 51, so a refusal is a documented outcome and not a bad_alloc. F2 (an overflowing y
    difference makes `share` 0 and x wrong for a diagonal from (-1.5e308,-1.5e308) to (1.5e308,1.5e308) at y=15): the
    interpolation is computed so that the result is finite and right whenever the ends are finite, with the row that
    exposes it. F3 to F5: rows fixed or added (the too-far-apart row needs a non-vertical edge; fractional heights; NaN,
    infinite and beyond-int heights; infinite width; scale NaN, infinity and negative; dash rows at exactly 1e6 and just
    over).
  - Safety F6 and F7: the canvas §1 roster gains `mark_ring_width`, and demo 51 states the sampling at row centres (r +
    0.5), the clipping to [0, width] and the dropping of zero-width spans, as the implementer built and the review
    accepted. F8: a line over the cap returns nothing, documented as the refusal, with a named cap and a row for it.
  - Style F1 to F20 are accepted except **F14, declined**: the all-or-none rule exists once in the fill and once in node
    4's draw_region, and merging them crosses targets and outputs for a rule of one line (LE.R7). Style F4:
    `compose_canvas`, declared and defined nowhere, is removed from canvas_drawing.h; unit 7 declares and defines it.
    Style F5: opaque enum declarations in canvas_look.h as element_colour.h does, so the header stops pulling in
    canvas_drawing.h. Style F1, `is_positive_finite` is shared with canvas_view.cpp instead of rewritten.
- **393. Rulings on node 7 unit 15 (dc9a05e), cycle 1: both reports are accepted and go to one fresh implementer on the
  same branch and worktree.**
  - **The retire moves out of `bear_merge`.** `bear_whole_merge` retires `at.arrivals` once, after its dispatch, for
    every placement alternative, and `bear_merge` stays a faithful `bisectionsForMerge` that links every gap and retires
    nothing, as upstream's does (upstream's `resolveWholeMerge` retires once, whichever placement was used). This
    departs from unit 13's wording ("where `bear_merge` writes") and the implementer's reading of events 59; events 59
    stays true (every gap is linked before the retire). Node 8's cross-ring and on-wall alternatives then need no retire
    of their own. The link-before-retire row moves to `bear_whole_merge`, and the events and unit-list wording is
    amended in the same change (safety F1).
  - Safety F2: `bear_whole_merge` handles every alternative of `merge_placement`; the cross-ring alternative, which only
    node 8 can build, returns an existing failure kind whose meaning fits (stated in the note), never a throw or an
    abort. Safety F3: the precondition that unit 18 applies the `arrivals.size() < 2` guard and guarantees a single ring
    before `bear_whole_merge` is written in the header. Safety F4: a row for `bear_merge` when no arrival lies in the
    ring. Safety F5: an empty ring is guarded before `make_merge_gaps` calls `back()`, with a row.
  - Style F1 and F2: the types the two types-only headers need move to a types-only header (as `wavefront_link_types.h`
    does) and `layer_links` is forward-declared where it is only taken by reference. The rest is accepted: the
    edge-membership test shared across the six sites in solver/src, the shared test helpers, the CPS.R70 puns in the row
    structs, and the smaller findings. Style F3 (`merge_placement` serves only `whole_merge`) and F4 (the plural header
    name) are declined: the specs fix both placement and name as node 8's.
- **394. Rulings on node 9 unit 11 (a7a5cff), cycle 1: both reports are accepted and go to one fresh implementer on the
  same branch and worktree.** The Q11 measurement stands (PNG is available, SSC.D390).
  - **Safety F1: `viewer_state` omits `worker`, `drag` and `labels` in this unit, and the unit entry is amended to say
    so.** The spec §1 includes all three, but their types belong to units 5, 8 and 16, which unit 11 does not depend on;
    each of those units adds its own member and its own pun-check row, so exit 2's "every §1 struct" is met when the
    last arrives, not by this unit alone. The seven members present are covered now.
  - Safety F2: the show-after-first-frame logic leaves `main.cpp`'s `run_frames` and moves into the host, so `main` and
    the frame check call the same function and viewer 28's "hidden until the first frame" is tested. F3: "two runs give
    the same bytes" is as the spec says: the `viewer check` script runs the program twice and compares the two PNGs byte
    for byte, as the spike hashed; the in-process two-host-lifetimes check stays as an addition. F4: tests for
    `split_columns` and the window-size clamp. F5 is the expected missing `session.h`, closed by merging units 3 and 4
    beneath this unit. F6 to F8: the SDL_ReadSurfacePixel result and vsync result are handled, the float-to-int
    conversion in the clamp is checked, and the surfaces are destroyed before `SDL_Quit`.
  - Style F1 to F35 are accepted: one oracle-directory macro for the viewer and the tests, with `lint_tidy` defining it
    where the viewer is tidied; `frame_allowance` split by direction and the guessed constants named and commented as
    guesses; the raw `SDL_ShowWindow` in main.cpp moved into the host; the layout helpers take role types as
    `canvas_view.h` does; `SDL_Quit` ownership stated once. **`make_viewer_state` takes the case list under an amended
    spec §1 signature** so the caller sets nothing after building it (style F15). The `viewer run` case lookup runs in
    dev.py before the build goal as `render` does, the unreachable "at most one case id" check goes, `check_frames` uses
    `require_success`, and the README's version pins stay only where viewer 8 lists them.
- **395. Rulings on node 9 unit 9 (621dcd8), cycle 1: both reports are accepted and go to one fresh implementer on the
  same branch and worktree.** The `report_line` signature change, the invented line texts, refusal detail left unshown
  and the exterior-edge rule are accepted as built.
  - **Safety F1 and style F1: `make_diagnostics()` collides with units 3 and 4's
    `interactive_demo_session_records.cpp:139` at link time.** Unit 9 gives its fixture helper a name local to its own
    file; when both branches are merged the lead lifts one shared helper. Safety F2, F3 and F5: the known-defect label's
    condition is the session's own "shows its opened record", derived from the session and not restated as `opened` and
    `origin == recorded`; if session.h exports no such accessor the implementer names the one-line addition for units 3
    and 4's branch, and rows are added in which the label code actually runs and fails on an edited case. A `listed`
    roster that does not belong to the opened case is documented as the window's duty.
  - Safety F4 and F7: a loop whose weights are given but the wrong length shows its own line (the spec gives no text;
    the note states it), not `weight not given`, with rows for fewer and more weights than vertices. Safety F6 and style
    F2 and F3: `find_input_place` and `is_weighted_loop` are `edit.cpp`'s `find_site` and `is_weighted`; they move to
    one internal header under demo/interaction/src, included by edit.cpp, inspection.cpp and inspection_lines.h, keeping
    unit 1's names (about 30 lines leave edit.cpp; unit 1 is merged, so this is an edit to merged code and is traced).
  - Style F1 to F21 are accepted, including `find_shown_result` joining units 3 and 4's `find_shown<Alternative>` at the
    merge, `case_roster` opaque-declared in inspection.h, the fixtures using `corner_a` to `corner_d`, the numbering
    table moving to its own row file, and `step` typed `snapshot_index`. **F13 (the drawing's old `compose_report`) is
    left alone:** its retirement waits until the window calls the interaction's version, so no drawing source changes
    and no picture byte can move here.
- **396. Rulings on node 9 units 3 and 4 (4b283fc), cycle 1: both reports are accepted and go to one fresh implementer
  on the same branch and worktree, with Q6 decided provisionally.**
  - **Q6 (does choosing a diagnostic also move the position to the result): the lead decides (b), `select_diagnostic`
    sets the step to the result, subject to the user's veto.** Diagnostic ids belong to the result graph and demo 38
    says "at the result"; under (a) a click at step k selects an id the shown graph may lack and reports "not in this
    step". Flipping it is one line and one row. The user was asked on 2026-12-22 and has not yet answered.
  - **Safety F2 to F4 (demo 41): a selection follows what it names through an edit.** A vertex delete renumbers the
    vertices above it, `reverse_loop` maps each index to its new place, a hole delete shifts the holes above it, and
    undo or cancel of an insert is handled; a selection whose element no longer exists is cleared. The row that asserts
    the wrong-element behaviour (`kept_vertex_beyond_the_shorter_loop_cleared`) is replaced. Safety F5 and F6: one rule,
    stated once in session.h: an accepted operation (even a no-op, and undo or redo at the ends) drops a preview, a
    refused one keeps it. F1: the stray manifest name is removed (59 real rows, plus the new ones). F7 and F8: the
    implementer reads demos 32, 33 and 35 and follows them literally, including stepping before snapshot 0 staying there
    and the jump beyond the count; what the spec leaves unsaid is declared in the note. F9: the history invariants
    (never empty, current in range) are enforced by the accessors, and `is_unedited_case` and `get_committed` read the
    same range-checked slot. F10: a shown-origin accessor joins session.h. F11 and F12 are accepted as costs and noted,
    not changed.
  - Style F1 to F21 accepted, with these rulings: `get_shown_outcome` moves to session_view.cpp so unedited_case folds
    into it; `is_held_element` and the insertion slot reuse edit's `find_site` and edit.h's rule through one internal
    header (shared with unit 9's `find_input_place`, SSC.D395: whoever merges second takes the first's header); the
    `shown_outcome` alias joins session.h and the batch edits session.h and edit.h once; **the `make_edit` rename is
    declined (the spec's roster name stands)**; the test helper with the production name gets another name; the demo
    CMake source list is alphabetical.
  - **AMENDED by the user, 2026-12-22:** Q6 is confirmed by the user, 2026-12-22: (b), select_diagnostic sets the step
    to the result. It is no longer provisional, and the user's veto is closed.
- **397. Rulings on node 7 units 16 and 17, cycle 1: all four reports are accepted and each unit goes to one fresh
  implementer on its own branch and worktree.**
  - **Unit 16 (36f0fe1). The invented guard goes: a split-typed event with no `struck_segment` has no failure kind, no
    row and no branch** (safety F2): `broken_wavefront_link` means a wall's segment ends on a bisector that is not live
    (spec decision 22), no node 8 kind fits, no state can reach it (the only producer of an `interior_against_exterior`
    event, `make_split_event`, always sets the segment), and decision 23 gives an unreachable throw no branch. The
    header states the precondition that a split-typed event carries its segment. Safety F1: the two "at no finite
    position" rows use a position that is actually non-finite (as written they fail on a success). F3: a row reaches
    `non_adjacent_collapse` through `handle_collision_event`. F4: the gather row
    `a_secondary_reflex_instigator_meets_no_wall` is made non-vacuous. F5 and F6: the preconditions (ids are interior
    bisectors; members non-empty, with the guard that prevents UB kept and documented) are stated in the headers. F7:
    vertex-meeting rows of phantom and out-of-bounds types. Style F1 to F28 are accepted, above all reusing
    collision.cpp's `is_priced_event`, `precedes_by_arrival`, the primary-reflex test and `is_either_accepted` through
    collision.h (10 includers; edge_queries.h has 43 and is touched only if it must be), dropping the parent-id round
    trip, and sharing the test helpers. The `select_layer_window` best-replacement check stays: decision 44 requires
    "replaced only by an exactly earlier one"; the note says when it can fire.
  - **Unit 17 (f849341). The hazard guard is this unit's, and a shared checked form is added** (safety F1 and F2):
    `bear_births` validates each birth's two parents as exterior walls inside some loop before
    `select_partition_births`, failing with `broken_wavefront_link`; `count_exterior_steps` and `find_wall_loop`
    (exterior_graph.cpp, 13 includers on exterior_graph.h) gain a checked form that restores upstream's refusal for a
    non-exterior id as a returned failure, never a throw, and out-of-range ids no longer read `loops[loops.size()]`.
    Safety F3: every `layer.births[token]` is bounds-checked. F4 to F7: rows strengthened (the links and unsettled layer
    left by `accepted_parent_partway`, a partition-bearing failure, the claim from the first or last member, the
    absent-from-outgoing order, an id listed twice). Style F1 to F21 accepted: the three token-membership helpers and
    the seven `layer.births[...].born` reads move into `layer_link_slots.h`; the dead early return and redundant erase
    half of `select_partition_births` go; the same-type parameters get role types. The row count is 20, not 17.
  - Units 9, 3 and 4 revise on SSC.D395 and SSC.D396; unit 6, 11 and 15 are already revising (SSC.D392, SSC.D394,
    SSC.D393).
- **398. The user, 2026-12-22: Embargo on launching further agents for tonight, and the session wraps with wave 2
  awaiting integration.** The user, 2026-12-22: no more dispatches; journal the follow-up work so the next session picks
  it up; a fan-out awaiting integration is fine.
  - Agents already running at the embargo finish on their own branches and worktrees; their final reports reach no
    context, so the next session reads each branch's tip and its working note under Saved/Reviews/ and treats the
    revisions as unreviewed-by-the-lead until read.
  - The state, next work and open items below are written for that bootstrap.
- **399. The user, 2026-12-22: Agents in flight finish naturally.** The user, 2026-12-22: allow the agents running at
  the embargo to finish on their own unless the user says otherwise; none is stopped and none is launched (SSC.D398).
- **400. CLAUDE.md's engine-package line is amended to allow Bevy, as the user approved ("Yes", SSC.D389).** It now
  reads "Godot and Bevy are the engine packages here (SSC.D389); Bevy's wraps `solver/` through a hand-written C
  interface." The lead made the edit directly, since it is the approved wording of a one-line rule and the embargo
  covers agents, not the lead. The vision's engine line (standalone-solver-vision.md:31, "It is packaged for engines
  (SSC.D29). Godot is probably the higher priority, being open source too.") is the user's own document: the lead's
  draft wording is given to the user to apply, and the item stays open until they have.
- **401. Rebuttal upheld: node 9 unit 6's style F13 (move `dimmed_opacity` out of canvas_drawing.h) is declined.**
  Canvas §1's approved roster places `paint_opacity` and `dimmed_opacity` under canvas_drawing.h, so the header is the
  specified one; SSC.D392's blanket acceptance of the style findings was wrong on this item, and moving it would mean
  amending the roster for a one-constant tidy. Revision 29c94f5 on feature/n9-unit-06 (unbuilt; format and lint PASS on
  all 16 C++ files of both rounds, 0 findings) otherwise answers every finding of SSC.D392.
  - **The fill is bounded:** `max_fill_crossings` is 2^22 (4,194,304 crossings, 64 MiB): a 4K window has 2,160 rows, so
    a shape would need about 1,941 edges each crossing every row to reach it, which no real shape has; above it the fill
    returns nothing, a refusal stated in canvas_drawing.h and demo 51, with comb rows at 2,047, 2,048 and 2,049 rows and
    a 1e9-row canvas (a tall shape fills nothing, a small one fills). The crossed rows come from a closed form,
    ceil(lesser - 0.5) to ceil(greater - 0.5) - 1 clamped to the canvas (argued exact in the note, not run).
  - **Safety F2's literal diagonal cannot expose the fault** (the correct x at y = 15 on (-1.5e308,-1.5e308) to
    (1.5e308,1.5e308) is 0, which clips to the same value as the faulty -1.5e308): the row uses (0,-1.5e308),
    (40,1.5e308), (0,1.5e308), where the correct x is 20 at every row centre and the old code's overflowing y difference
    empties the row. `get_crossing_x` halves the ends before subtracting.
  - The suite figure rises by 26 (manifest 42 to 68 lines on its branch); the verifier watches the comb row (about 2.1M
    spans) for time under the sanitiser. The canvas §1 roster gains `mark_ring_width`, `longest_dashed_line`,
    `max_fill_crossings` and `canvas_segment`; `canvas_segment` is in canvas_view.h because neither canvas_drawing.h nor
    canvas_look.h may include the other.
- **402. The user, 2026-12-22: The vision's engine line is reworded by the lead on the user's instruction, 2026-12-22,
  and the Bevy follow-up is closed.** standalone-solver-vision.md now reads: "It is packaged for engines (SSC.D29,
  SSC.D389). The project releases with Godot and Bevy bindings. Both engines are open source, and between them they
  prove the library's compatibility with C++ and Rust environments." The words "Godot is probably the higher priority"
  are gone: the release carries both bindings.
  - This supersedes the earlier plan that the user applies the vision edit themselves (SSC.D400); the user asked the
    lead to reword it, so the lead made the edit.
  - Drop the vision item from the next session's list of items waiting on the user.
- **403. Node 7 unit 16's revision is done as 60442a5 on feature/n7-unit-16 (unbuilt; format PASS; lint PASS on the
  changed files, the second targeted run after fixing 7 findings), and the lead rules on the one item it stopped on:
  safety F3 is accepted as a gap, no row.** Through `handle_collision_event` the failure `non_adjacent_collapse` cannot
  occur: `find_collapse_sides` (wavefront_links.cpp:64-79) picks the sides from `read_stored_link` of the instigator's
  or target's clockwise slot, `link_pair_collapse` (layer_links.cpp:92-97) reads the same slot through `read_neighbour`,
  nothing between the two writes links, and the layer's successor maps are never read. It is reachable only by calling
  `link_pair_collapse` directly, which units 13 and 14's own rows already do; a CT.R15 comment at the handler's rows
  states the unreachable route instead of a vacuous row.
  - Done as ruled (SSC.D397): the invented split guard, its branch and row are gone and the header states the
    precondition (an unguarded `*event.struck_segment` is undefined if it is broken); the failure rows use a NaN
    position (a NaN position fails at the instigator's first end, `find_or_add_node`, before any edit); vertex-meeting
    rows of the phantom and out-of-bounds types; a non-vacuous gather row (unconfirmed until built); one target list per
    instigator; the helpers reused through collision.h (10 includers; it gains `is_either_accepted`, `is_priced_event`,
    `precedes_by_arrival` and the new `is_primary_reflex`, and an include of element_ids.h).
  - **Contract for unit 17 is unchanged:** `handle_collision_event` returns one token for a collapse, two for a vertex
    meeting or a split, and an empty vector when a participant is accepted; `find_collapse_sides` now runs after the
    target's end, which writes no links. **Merge risks:** collision.h's four new declarations against unit 15's
    membership.h and merge_types.h edits, and the test headers' helpers added mid-file (solve_stages_checks.h,
    solve_stages_layer_link_states.h) against units 15 and 17's. The same one-line swaps (`memo_rows.cpp:119`,
    `split_event_rows.cpp:220`, `pricing_checks.cpp:75` and about 20 `expect_links(-1, -1)` lines) remain in other
    units' files: a tidy for after the merge.
- **404. Rulings on node 7 units 11 and 12 (5127b92), cycle 1: both reports are accepted, and the revision is the next
  session's first dispatch for this unit (the embargo, SSC.D398).** The safety review
  (Saved/Reviews/standalone-solver-s9/n7-units-11-12-safety.md, 8 findings, 3 unconfirmed) found no deviation from
  upstream at 6ae0121 in handle_pair, handle_triangle, the snap pre-pass and retry, the cross-wire, the termination, the
  three-line solve, the six pairings or the ladder; its eight interpretations are accepted, and determinant3's
  one-matrix signature is the same expression as upstream's.
  - **Safety F1 (a row will fail):** `triangle.solve.negative_offset_beyond_the_bound_is_refused` uses parents 0, 2 and
    1 (rows (1,0,-1), (-1,0,-1), (0,1,-1), determinant 2, t = +1), so the solve returns a solution and the row expects
    nullopt: it is rebuilt on parents that reach t = -1 (the handler's row uses 0, 1 and 3).
  - **Safety F2, the five rows that pin phantom in-edges** (`head_on_pair_keeps_the_snap_made_before_it`,
    `snaps_to_a_node_on_the_ray`, `nearest_node_wins`, `first_of_equal_distances_wins`,
    `dated_node_at_the_same_moment_is_snapped`; `no_pair_event_keeps_the_snap` does not pin one: edge 5 still targets
    node 6, which still holds in-edge 5): **the rows stay, with an issue note.** Spec 73 says a snap made before any
    later branch stays, upstream keeps the phantom in-edge (its own comment calls such phantoms a flaw), and unit 21's
    invariants check only requires an edge to appear in its target's in-edges; a faithful port of documented upstream
    behaviour is not pinning wrong output under SSC.D10, as the output is bit-identical to the TypeScript, which is the
    arc's rule until the parity milestone (SSC.D29). The revision writes the issue note (notes-protocol), names the five
    rows in it and cites it from their comments; the phantom is revisited at node 12, when this repository leads.
  - Safety F3: a NaN wall-basis triangle row reaches `non_finite_node` by hand-trace and is added. F4: a row for the
    triangle pricing-failure return. F5: determinant3 and the solve rows get non-integer entries that expose operand
    order and contraction. F6: an exact-tie row that fails if the six pairings are permuted. F7: the three 1e-12 rows
    are exact or their tolerance is justified from the arithmetic. F8: the snap retry, dead by design (upstream's second
    attempt cannot differ), gets a CT.R15 comment naming it.
  - Style F1 to F31 (SSC.F138) are accepted: the `pair_snap.{h,cpp}` split (three registrations), `terminal_offset`
    becoming `offset_time`, `determinant3` and `solve_terminal_point` file-local, the shared helpers, the one
    rays-intersection helper for terminal cases, parallel_closure and collision, and the events §1 file list amended to
    name terminal_solve. Headers touched must be traced (terminal_ladder.h 8 includers, arrivals.h 12, graph_edits.h 10,
    tolerances.h 14).
  - The unit list (node7 units file, unit 12) lists `cofactorColumnSum` as ported, which node 7 decision 3 contradicts:
    the next unit-list amendment corrects it.
  - **AMENDED by decision SSC.D612:** F2's five rows do not stay green on the phantom in-edge: they assert the correct
    result and are known reds once the freeze lifts.
- **405. Node 7 unit 17's revision is done as 0c39b8b on feature/n7-unit-17 (after cbdb513, which drops the force-added
  working note from the branch; unbuilt; format and lint PASS, 0 findings), and the lead accepts its one departure from
  SSC.D397's wording: `find_wall_loop` keeps its unchecked form.** Its only callers are `get_adjacent_exterior_edge`'s,
  each over a wall id of the graph's own (`initialise_wavefront`, `link_initial_rings`, `add_exterior_edge`); the
  checked forms are the new `find_checked_loop` and `count_checked_exterior_steps` in exterior_graph.{h,cpp} (nullopt is
  upstream's refusal: no loops, a negative id, an id in no loop), and `find_loop` and `count_exterior_steps` delegate to
  them. `measure_partition_arc` keeps its int signature (spec and unit 14's rows use it): its walls are a birth's,
  already validated, or a live bisector's, always a wall.
  - `bear_births` checks each unborn partition and collapse token before `select_partition_births`: the token is known
    to the layer and both parents lie in a loop, else `broken_wavefront_link` before any birth is borne; a ring that is
    never born (all at one node) is not validated (upstream throws only on a birth it measures or bears); a collapse
    with a bad parent now fails before partitions are borne, where upstream fails midway (the layer is not read after a
    failure). `layer_link_slots` gains `is_known_token`, `read_born` and `is_listed` and all seven
    `layer.births[...].born` reads go through `read_born`.
  - Rebuttals upheld: style F4 for the partition tests' lines 258, 267 and 313 and F13 (those births are
    `make_ring_birth`'s with both parents wall 0, which a corner birth is not, so unit 14's expected arcs would move).
    The manifest holds 42 unit-17 rows (the 20 old, one replaced, 23 added); the old note's 17 was a miscount. **Merge
    risks:** exterior_graph.h now has 18 includers; `solve_stages_checks.h` (about 49) gained `expect_some` and
    `list_id_groups`, `solve_stages_link_states.{h,cpp}` gained `make_square_previous_walls`, and unit 16 adds its own
    helpers to checks.h and link_states: expect textual conflicts at the wave 2 merge, kept both sides.
- **406. Node 9 units 3 and 4's revision is done as 96911b4 on feature/n9-units-03-04 (unbuilt; format PASS; lint PASS
  on every file changed in either round, after fixing 8 findings), and the lead rules on its three items.**
  - **Two additive fields on roster types are accepted: `edit_history::edits` and `session::previewed`.** Following a
    selection's identity through undo, redo and cancel needs the edit that made each state (two whole inputs do not give
    an insert's slot, a delete's slot, a reversal or a hole's number); the alternative, clearing an input selection on
    every undo, redo and cancel, breaks demo 41's "stays while what it names exists" even for a move. Units 9 and 11
    build sessions only through `make_*` (grepped on their branches), so they are unaffected; the roster in
    interactive-demo-decisions.md §1 is amended at the merge to name both fields.
  - **Safety F7 (stepping before snapshot 0 stays there; the jump beyond the count; demo 32 and 35) is the window's
    duty,** because `show_step` takes an absolute unsigned `snapshot_index` and those cases never reach the session;
    session.h states the duty and keeps the clamp. A relative-step function would be a roster addition nobody has ruled:
    the units that write the step bar (node 9 unit 12) carry the duty in their brief and rows. **Empty history stays a
    precondition,** with the stray-`current` half enforced: a safe `get_input` return would need a static `solve_input`,
    which lint rejects (`skeleton-mutable-static`).
  - **Q6 is the single line `changed.step = std::nullopt;` in `select_diagnostic` plus one row**
    (`selecting_a_diagnostic_moves_the_step_to_the_result`), as SSC.D396 and the user's confirmation rule; it moves the
    step for any accepted place, including a diagnostic with no element.
  - **Merge collision to resolve at wave 2:** units 3 and 4 and unit 9 both create
    `demo/interaction/src/loop_site.{h,cpp}` (add/add): units 3 and 4's has an extra `get_insertion_slot`, so it wins
    and unit 9's copy is dropped. The reconciliation of unit 9's `is_record_shown` with this branch's `get_shown_origin`
    stands open (SSC.F137). The link collisions this branch had with `headless_demo_refusal_tests.cpp` are fixed
    (`refusal_choice_row`, `make_refusal_choice_rows`, `check_refusal_choice`, `make_session_diagnostics`). The manifest
    holds 77 `session.` names (72 registered literals plus 5 generated refusal rows). Public changes to session.h: the
    `shown_outcome` alias, `get_shown_origin`, the two fields, and the preview-rule comments (accepted `make_edit`,
    `undo_edit` and `redo_edit` drop a preview even as a no-op; a refused `make_edit` keeps it). edit.h is unchanged.
- **407. Node 9 unit 11's revision is done as 909d11b on feature/n9-unit-11 (unbuilt; format PASS; lint PASS on the C++
  it could analyse; `dev.py tooling` passed once before the last change and test_lint_tidy, test_builds and test_dev
  (17, 86, 33 tests) passed after it), and the lead rules on its one open question: `viewer check` never shows a window,
  and viewer 28 is tested through a pure decision.** Exit 6 says the window is "never shown" during the frame check; the
  revision's frame check shows it once, to test SSC.D394's "hidden until the first frame" logic through `run_frame`,
  which conflicts with exit 6 and would put a visible window on a user's screen in an automated check. The
  show-after-first-frame rule moves into a pure function (for example
  `should_show_window(frames_rendered, already_shown)`) that `run_frame` calls before `SDL_ShowWindow`, and the frame
  check tests that function with rows and never calls `SDL_ShowWindow`; `viewer check` leaves every window hidden, as
  exit 6 says. This is a small second revision of unit 11, queued for the next session beside its merge.
  - Done as ruled (SSC.D394): the show logic is in the host's `run_frame`; `viewer check` runs the program twice and
    compares the PNGs byte for byte, with the in-process check kept;
    `make_viewer_state(session const&, opening_kind, case_list)` takes the case list; one
    `SKELETON_SOLVER_ORACLE_DIRECTORY` macro (lint_tidy defines it for the window files); `split_columns`,
    `get_window_extent` and `get_usable_scale` are production code with 5, 8 and 6 rows; exit codes 1 and 2 are checked
    (`check_refusals`). **Interpretations to carry:** if the preferred renderer refuses vsync the host falls back to
    software and a software renderer that refuses vsync is accepted (spec 28 is silent); `run_frame` does not check
    `SDL_ShowWindow`'s result; whether the check needs one `poll_events` after the show is unmeasured on Windows.
  - The unit-entry wording for the three omitted `viewer_state` members was amended already (the roadmap delegate).
    Build and run still need session.h from units 3 and 4 and unit 3's session.cpp in the interaction target:
    `viewer check` is first run once units 3 and 4 are beneath this branch, which is the first compile of the window
    files, the first frame-check run and the first exit 1 and 2 runs.
- **408. The user, 2026-12-22: Node 9 units 3 and 4: an empty edit history is made unrepresentable, replacing the
  precondition.** The user, 2026-12-22: a comment that the list must never be empty is not a strong enough design, a
  function-local static is a weak solution, and a test can build a bare `session{}` or `edit_history{}` as easily as
  anything else, so "hand-built" is not rare. This amends SSC.D406's "empty history stays a precondition".
  - **`edit_history` holds `first` (a `solve_input`) and `later` (a vector of the following states), with `current`
    counting from 0 where 0 is `first` and the clamp kept; `get_input` returns `first` at 0 and `later[current - 1]`
    otherwise.** It is total: no empty case, no static, no copy, no optional and no refusal path, and a
    default-constructed `session{}` reads as the default input. The `edits` field (SSC.D406) parallels `later`, one
    entry per entry, so the two lists have the same size by construction.
  - This is a roster change to `edit_history`'s fields (interactive-demo-decisions.md §1) amended at the merge with
    SSC.D406's two fields, a revision of session.cpp's readers, the pun checks and the rows, and the lead's reading is
    that units 9 and 11 are unaffected (they build sessions only through `make_*`, grepped on their branches). **First
    check by the implementer: that `solve_input` has a sensible default state for `first`**; if it has none, `first` is
    `make_starting_input`'s result and a bare `session{}` is safe only if that default exists, which then needs a
    ruling.
  - Queued for the next session as a third, small revision of units 3 and 4 beside the integration; the user was told
    the design and the roster cost on 2026-12-22 and may veto it.
  - **AMENDED by the user, 2026-12-22:** The user, 2026-12-22, asked why edit_history needs first and later: bare
    structs reach their limit where members must agree, and an object should begin life in a state that breaches no
    invariant. The lead agrees and replaces the first-plus-later representation: edit_history becomes a class with
    private states_, current_ and edits_, a constructor taking the first state and a default constructor that makes a
    valid default first state, mutations (commit, undo, redo) as member operations that keep the three in step, and
    reads as accessors that justify themselves (CPS.R69, CPS.R68: a private member protects a named invariant such as
    the agreement of two members). first-plus-later guarded only never-empty and left current in range and edits
    matching states to convention. Costs: aggregate initialisation of edit_history goes (CPS.R35: tests and rows use the
    constructor), the pun checks cover the constructor's parameters, the roster section states a class interface, and
    the same default-state check on solve_input applies. session stays a struct; a bare session{} is safe because
    history default-constructs valid.
- **409. The user, 2026-12-22: The one-time sweep of the rosters for types whose members must agree is ordered, and its
  principle is stated so it is not applied as dogma.** The user, 2026-12-22: agreed; a best practice turns into a cargo
  cult if the principle is forgotten and replaced by dogma.
  - **The principle (@CPS.R67, CPS.R68):** a type becomes a class with a constructor only to protect a named invariant
    that outside code could otherwise break, such as the agreement of two members; every other type stays an open struct
    with free functions. Each candidate is judged against its named invariant, in both directions: a struct whose
    members must agree is a candidate for a class, and a class or accessor pair that guards nothing is a candidate for
    becoming a struct (CPS.R68, CPS.R69).
  - The sweep lists candidates with the invariant each would protect, or the absence of one; it changes nothing by
    itself, and each change is ruled before it is dispatched. It starts with the node 7 and node 9 rosters, whose public
    types are still unmerged or newest.

## Findings

- **F128. Upstream reflex fix 531ca56 implements SSC.D354's rule literally in isReflexEdge (solver-context.ts:137-145),
  and equal-weight paths are bit-identical by reading,** (typescript-safety reviewer of 531ca56, 2026-12-21) but its
  tests leave gaps.
  - F1: holed-guard lost its only weighted specimen for holed-time-order-violation when the fuzz 199 test moved to the
    sound block. F2 (unconfirmed): the unequal-weight cases may pass under the old dot test. F3: no test of the
    parallel-within-resolution branch at unequal weights. F4: no test of equal weights taking the dot path where dot and
    cross disagree, nor of event-born bisectors. F5: the issue note's rates and the commit's "7 failures" core figure
    are unmeasured.
  - Both edits to existing tests were judged justified: fuzz 199 moved to the sound solve block, and a header comment.
    The four reproducers 2a to 3b stay red. Untracked upstream Saved/ is 123 MB of earlier review output, unrelated.
  - Report: Saved/Reviews/standalone-solver-s9/reflex-531ca56-safety.md.
- **F129. Upstream fix/weighted-reflex-test now stands at 6ae0121 with its test gaps closed; solver-context.ts is
  byte-identical to 531ca56.** (a general-purpose Sonnet delegate in the upstream repo, 2026-12-21) Commits a57a937
  (tests only) and 6ae0121 (issue note) answer SSC.F128's F1 to F5. No existing expectation was edited.
  - F2 was right: the square and L unequal-weight cases pass under the old dot rule too. New cases that fail under the
    old rule: a shallow outline at four weightings, the quadrilateral at [5,1,1,1], the notched outline at [5,1,1,1,1],
    a vertex 1e-4 off straight on either side, and two secondary-bisector cases.
  - The angular-resolution gate and a pure-cross rule are each shown by mutation to fail named cases. Dropping only the
    weight-inequality gate fails nothing: at equal weights dot and cross disagree only inside the resolution, so that
    gate is redundant there. A test comment says so.
  - The guard's holed-time-order specimen is replaced by scan 2072. Full core suite: 6865 tests, 6848 passed, 7 failed,
    10 skipped. The seven reds are three straight-bisector tests and weighted-time-order 3a, 2a, 2b, 3b. The pre-fix
    count was not measured.
  - Rates over 800 seeded inputs, old rule then fix: single loops complete with an edge backwards 46 then 18; holes
    incomplete 152 then 110. The generator is a reconstruction, which the issue note states.
- **F130. The Opus audit of d5d81f9..2715295 found four faults, three blocking and one a spec claim; none is revised
  until gate 3 closes (SSC.D370).** (the Opus audit of d5d81f9..2715295 (report
  Saved/Reviews/standalone-solver-s9/opus-audit-d5d81f9-safety.md), 2026-12-21) Ports of the reflex rule, splits,
  bisector births, terminal ladder, event order, coincident events and atan2 match the TypeScript at 6ae0121;
  registrations, lifetimes and the fusion probes are clean.
  - F1 (blocking, CSAFE.R22): check_graph_shape never checks that edges.size() equals the exterior nodes plus the
    interior records, nor that interior_edges[k].edge_id is num_exterior_nodes + k, so get_interior_edge can read past
    interior_edges. Geometry decision 14 omits the count and needs amending.
  - F2 (blocking, CSAFE.R15): split_validation.cpp:79-81 hands std::ranges::copy_if a predicate doing double arithmetic,
    which node 7 decision 47 and foundation 9 forbid; sibling sources use loops with waivers.
  - F3 (blocking, CSAFE.R15): direction_angle.cpp uses std::signbit eight times, the library's first, with no
    measurement recorded as foundation 9 requires; split_double already gives the sign bit.
  - F4 (spec claim, not blocking): hypotenuse.h:10-12 reads as bit-identity of the fast and slow forms within the fast
    form's bounds. Measured by the auditor on Python doubles, they differ by an ulp on about 38% of random pairs there;
    the agrees_with_slow_form row uses only power-of-two maxima, so it cannot show it. No site uses the fast form yet.
- **F131. Gate 3's first `verify all` on 2715295 ended `verify: FAIL` on one preset of fifteen; the other fourteen built
  and passed 6,373 each with no red tests, and the pictures stage passed.** (the gate 3 verifier on 2715295 (record
  Saved/Reviews/standalone-solver-s9/gate3-record.txt), 2026-12-21) The 6,373 is the earlier 6,352 (passed plus the one
  red) plus 24 corner rows minus 3 removed. `tooling` passed.
  - The failure: linux_arm64_gcc does not compile tests/interactive_demo_saving_tests.cpp:137 (inlined into read_back)
    under the aarch64 GCC 15 cross compiler with -Werror:
    `streambuf:334:30: potential null pointer dereference [-Werror=null-dereference]`. Nothing ran on that preset. The
    file is a test, not solver code.
  - The tooling log's "Ran 554 tests in 533567s" is implausible as seconds; the figure to trust is OK with no failures.
    The verify log was silent for about 38 minutes, as @F-note 20 said it would be.
  - The picture check prints one `pictures: PASS` for the whole sweep; the verifier did not inspect byte-identity per
    preset itself.
- **F132. Gate 3 is closed: `check` passed and `test linux_arm64_gcc` passed 6,373 with no named reds on a300579,** (the
  gate 3b verifier on a300579 (record Saved/Reviews/standalone-solver-s9/gate3b-record.txt) and the follow-up audit
  (gate3-repair-2e0e9f4-safety.md), 2026-12-21) so tests/interactive_demo_saving_tests.cpp now compiles under GCC 15
  aarch64 with -Werror. The other fourteen presets passed on 2715295 and that file is the only code change since
  (SSC.F131).
  - The verifier summed the 12 suite XML files under build/linux_arm64_gcc/test_reports to 6,373 tests with no failure,
    error, skip or disabled. It could not see the picture check's own exit lines or any compiler warning, because
    dev.py's captured log held only three lines, so neither is verified here. The 93 picture files exist. The final
    `verify all` covers byte-identity.
  - The follow-up Opus audit of 2715295..a300579 found no blocking fault. Its F1, not blocking: `read_back` returns the
    same empty string for a file that fails to open as for an empty one and for a read that goes bad, so
    check_empty_file_kept would pass if the save refused but deleted the file (SF.R13). The old iterator form did the
    same.
- **F133. The final `verify all` on 66fc7ad is green: `check: PASS`, then all fifteen presets built and passed 6,377
  with no named reds, and `verify: PASS`.** (the final-sweep verifier on 66fc7ad (record
  Saved/Reviews/standalone-solver-s9/final-sweep-record.txt), 2026-12-21) That is 6,373 plus the four net rows expected
  in SSC.D374; the sweep log lists no test names, so the four were not reconciled by name.
  - Pictures: dev.py prints only `pictures: PASS`, so the verifier hashed all 1,395 SVGs and compared each preset with
    windows_msvc by file name: 93 of 93 identical on every preset, none missing or extra.
  - No compiler warning is visible, but the compile output was not saved, so that is not proved. The only warning text
    under build/ is four configure-time `lld-link: ignoring unknown argument` lines on the windows_clang presets.
  - The log stayed empty for about 30 minutes before output (buffering). The tree was clean at the start; the journal
    was edited during the run (SSC.D375), which touched no build input.
- **F134. Wave 1's first full run on 3ca500a is red on three presets of fifteen and green on the other twelve: `check`
  PASS, `check-full` PASS, `tooling` PASS (573 tests), `verify all` FAIL.** (the wave 1 verifier on integration/wave-1
  at 3ca500a (record Saved/Reviews/standalone-solver-s9/wave1-record.txt), 2026-12-22) The twelve non-MSVC presets built
  and passed 6,802 each with no red tests (6,377 plus the 425 rows added); windows_msvc, windows_msvc_fma and
  windows_msvc_exceptions_rtti did not compile.
  - **The failure:** C4365 promoted to an error by /W4 /WX with /w14365, in tests/solve_stages_memo_rows.cpp (unit 7's
    memo rows) at line 90 inside `check_keys_follow_the_call_order`, and line 178: a signed int initialising
    `std::optional<size_t>`,
    `optional(82): warning C4365: conversion from '_Ty' to 'unsigned __int64', signed/unsigned mismatch`. No link or
    test stage ran on any MSVC preset. It is the first-build MSVC failure @manual item 18 warned of.
  - **The narrowed ARM64 scope is proved on the real tree** (SSC.D382): `check` read 2 of 531 files on ARM64 and
    `check-full` read 531 of 531, both with findings 0 and the same 21 waivers; the two logs differ only in the scope
    line and the verdict word.
  - **dev.py's picture stage is unsound:** it printed `pictures: PASS` although build/windows_msvc, windows_msvc_fma and
    windows_msvc_exceptions_rtti hold no pictures folder, so the identity check against windows_msvc could not have been
    made. The verifier's own hashes show the twelve other presets 93 of 93 identical to windows_clang. To be fixed as a
    tooling defect.
  - The verifier ran its own hash scripts (hash_pictures.py, compare_against_clang.py) because the last sweep's
    compare_pictures.py only reads an earlier hash file.
- **F135. Wave 1 is green on all fifteen presets: 6,802 passed on each with no red tests, and every preset's 93 pictures
  are byte-identical to windows_msvc's.** (the MSVC verifier on integration/wave-1 at 38979e0 (record
  Saved/Reviews/standalone-solver-s9/msvc-record.txt), 2026-12-22) The twelve non-MSVC presets passed on 3ca500a
  (SSC.F134) and the three MSVC presets on 38979e0 after the C4365 repair; the only change between the two commits is
  that repair and journal text (`git diff --stat` shows the journal alone beyond it). The MSVC presets built with no
  error and no compile warning text. `check` PASS (2 of 531 files on ARM64), `check-full` PASS and `tooling` PASS stand
  from SSC.F134.
  - The picture comparison is the verifier's own: SHA-256 of each preset's 93 SVGs by file name; the twelve recorded
    presets were not re-run, and are compared by their recorded hashes.
  - **The picture stage's defect is diagnosed:** `compare_pictures` (Scripts/builds.py lines 320-332, called from
    dev.py:158) compares a pair of folders only when both exist (`reference.is_dir() and directory.is_dir()`, line 326),
    so a preset with no pictures folder is skipped and `pictures: PASS` means only "no differences among the folders
    that exist"; the overall FAIL came from the test verdicts. To be fixed: a preset whose test passed but whose
    pictures folder is missing makes the stage fail or end INCOMPLETE. The fix is held until node 9's unit 11 merges,
    since its revision edits Scripts/builds.py.
- **F136. Node 7 unit 15's revision is done as 81c02ac on feature/n7-unit-15 (unbuilt; format and lint PASS), following
  SSC.D393.** (the node 7 unit 15 revision implementer, 2026-12-22) `bear_merge` links every gap and retires nothing;
  `bear_whole_merge` retires `at.arrivals` once after `bear_placement` and now returns
  `step_result<std::vector<birth_token>>`; a cross-ring placement returns `step_failure_kind::several_rings` before any
  change (its diagnostic reads "The step spans several rings, which the solver does not yet take"; nothing throws).
  - It touches other units' files, so expect textual conflicts at the wave 2 merge: `merge_gap` leaves layer_links.h for
    the new merge_types.h (layer_links.h and layer_links.cpp, units 13 and 14, already merged), and a new membership.h
    (`contains_value`) replaces four one-line edits in layer_link_partitions.cpp, split_validation.cpp and
    terminal_ladder.cpp, whose `<algorithm>` include goes. Units 16 and 17, revising in parallel, also edit
    layer_link_slots.h and exterior_graph.
  - Events row 59 and the roster are amended in single-loop-events-decisions.md (it was 501 lines before). The manifest
    rows were renamed (6,833 to 6,838 lines on its own branch). **Risk for the first build:** the typed rows use
    `ring_numbers{{4, 5, 6, 7}}` over a `strong_value`; if it does not compile, drop one brace level in the rows.
  - The unit list wording is already amended (the roadmap delegate did it).
- **F137. Node 9 unit 9's revision is done as cd2099b on feature/n9-unit-09 (unbuilt; format PASS, lint PASS on the 9
  files that do not include session.h, 0 findings), following SSC.D395; it depends on one declaration that does not
  exist yet on units 3 and 4's branch.** (the node 9 unit 9 revision implementer, 2026-12-22)
  - **The missing accessor:** `[[nodiscard]] bool is_record_shown(session const&)`, defined in session.cpp as
    `shown.opened.has_value() && shown.origin == shown_origin::recorded && detail::is_unedited_case(shown)`, with
    `get_shown_outcome` calling it. compose_report.cpp:40-41 uses it, so unit 9 does not compile without it. SSC.D396
    already puts a shown-origin accessor on units 3 and 4's revision (feature/n9-units-03-04, revising at the close):
    the next session reconciles the two so exactly one such function exists, under one name.
  - **Shared helper:** `find_site`, `is_weighted`, `loop_slot`, `element_slot` and `loop_site` move from edit.cpp
    (unit 1) into the new internal loop_site.{h,cpp} under unit 1's names; edit.cpp loses 31 lines. Units 3 and 4 are
    told to reuse one internal header for the same rule: at the merge the second takes the first's.
  - **Needs an issue note (the lead's):** a live solve on an edited case is unreachable before node 7
    (`get_shown_outcome` is nullopt there), so no row can fail on the label's edited-case condition; a CT.R15 comment
    marks the row and the gap needs a Notes/core/ISSUE note per the notes-protocol.
  - Safety F7 partly rebutted: node-element causality and non-finite magnitude text come from the drawing's
    `make_diagnostic_line`, not this unit. The wrong-length weight text (`weight not usable, N weights for M vertices`)
    and `is_record_shown` are the implementer's names. 10 rows added (unit 9 lists 68). Files that include session.h
    (inspection.cpp, graph_inspection.cpp, compose_report.cpp, removed_vertices.cpp, shown_result.cpp and the inspection
    tests) could not lint here.
- **F138. Node 7 units 11 and 12's style review (5127b92) found 31 findings, none unconfirmed, and its safety review was
  still running at the close; the lead's rulings and the revision are the next session's (the embargo, SSC.D398).** (the
  style reviewer of node 7 units 11 and 12, 2026-12-22) Report:
  Saved/Reviews/standalone-solver-s9/n7-units-11-12-cycle1-style.md.
  - **Split `terminal_cases.cpp` (312 lines) along the snap pre-pass, recommended (F1):** `is_snap_admissible`,
    `find_snap_target`, `try_snap_edge` and `snap_pair` (about 72 lines) move to a new `pair_snap.{h,cpp}` exporting
    `snap_pair` alone; the tests are already split on that line. It costs three registrations (solver/CMakeLists.txt,
    unity_smoke.cpp, numeric_unity.cpp) and needs no fusion probe. F2 to F5's consolidations would take about 25 lines
    out on their own.
  - **Duplication against neighbours:** `close_edges` is the end of `apply_closure` (terminal_ladder.cpp:122-123); the
    snap's birth check repeats `find_arrival_at_anchor` (terminal_ladder.cpp:156-161); `make_colliding_edges` repeats
    `price_coaxial_pair`; casting two edges' rays and intersecting them is now written three times (here,
    parallel_closure.cpp:119-122, collision.cpp:82-84); `try_snap_edge`'s attach step repeats `cross_wire`
    (graph_edits.cpp:67-70). Headers a consolidation would edit: terminal_ladder.h (8 includers), arrivals.h (12),
    graph_edits.h (10).
  - **Types:** `terminal_offset` is the wavefront clock that `offset_time` in graph.h already types (F11);
    `compute_offset_rounding_bound` takes two swappable plain doubles (F12) and returns a plain double (F20);
    `determinant3` and `solve_terminal_point` have no caller outside terminal_solve.cpp but the tests and pun check, so
    they go file-local and take `matrix3_rows` and the tolerances.h include (14 includers) out of the header (F10); a
    3x3 matrix is `matrix3_rows` here but three `matrix3_row` in tolerances.h (F18).
  - **Shape:** the snap's retry is hidden as the right-hand side of `&&` in a `return` though it edits the graph (F13);
    no spec roster names terminal_solve.{h,cpp} (F17: amend the events §1 file list). Tests: three helpers that are one,
    plain ints where the house types by role, a tolerance of 0 as a sentinel for "exact".
