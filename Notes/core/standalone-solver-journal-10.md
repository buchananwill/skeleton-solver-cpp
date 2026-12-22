---
title: "Standalone Solver: Session 10 Journal"
type: workflow
area: core
status: active
date: 2026-12-22
record_of: [standalone-solver-vision.md, standalone-solver-roadmap.md, standalone-solver-scope-decisions.md]
---

# Standalone Solver: Session 10 Journal

**This is the head of the thread**, continuing [session 9](standalone-solver-journal-09.md). Decisions continue at 410
and findings at F139, cited project-wide as SSC.D410 and SSC.F139.

## Reading order for a fresh context

1. §2, §4 and §5 below, then §3 for the operational manual.
2. Earlier decisions and findings only where this journal cites them, each with `journal.py show <id>`. **Do not read
   any journal end to end**, this one included.

## 1. The arc's charter

Convert the UE C++ straight-skeleton package into a standalone, MIT-licensed C++20 library with a host-free demo (SSC.D1
to SSC.D4). The vision is standalone-solver-vision.md, the scope is standalone-solver-scope-decisions.md and the route
is standalone-solver-roadmap.md, all beside this journal.

## 2. State as at bootstrap

Measured on 2026-12-22 at session 10's bootstrap. Nothing was built or tested this session.
- **Arc branch:** feature/standalone-solver at 207854c when measured, clean, 77 commits ahead of
  origin/feature/standalone-solver (716c139); session 9 recorded 30. main is d736cb1. 70 commits follow the last Opus
  audit's end (2715295).
- **Wave 2 tips match session 9's record and every one of its eight worktrees is clean:** node 7 unit 15 81c02ac, unit
  16 60442a5, unit 17 0c39b8b, units 11+12 5127b92; node 9 units 3+4 96911b4, unit 6 29c94f5, unit 9 cd2099b, unit 11
  909d11b. integration/wave-2 does not exist. No delegate is running.
- **Verified figure, inherited from session 9 and not re-run (SSC.F133, SSC.F135):** 6,802 passed on each of the fifteen
  presets with no named red, on wave 1.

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
13. **Corrections found at session 10's bootstrap.** Item 11's "`first` plus `later`" is superseded: units 3 and 4's
    third revision follows SSC.D408 as amended, `edit_history` as a class with a constructor. Item 6's CLAUDE.md edit is
    already done (its Layers section names Godot and Bevy). Q6 is settled (item 9), so §5 item 26 no longer waits on it.
14. **The frame-check line (S21) is not a waiting question:** the user ruled it deferred to node 8's implementing change
    (SSC.D390). The only questions waiting are the benchmark spec's six, put to the user one at a time.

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
29. **Waiting on the user, not urgent until a first ISPC kernel is proposed:** a behaviour-only description, in the
    user's own words with no engine source, generated files or game code, of their host build tool's ISPC handling:
    default floating-point settings and whether a module can turn off fused multiply-add and fast maths; generated
    header names, include form and namespace; how .ispc files in a vendored folder are discovered; macros seen by both
    C++ and ISPC; ISPC version and target instruction sets (SSC.D435).

## Decisions

- **410. The user, 2026-12-22: Session 9's embargo (SSC.D398) is over: the three outstanding revisions are dispatched.**
  Node 7 units 11+12 (SSC.D404), node 9 unit 11 (SSC.D407) and node 9 units 3+4 (SSC.D408 as amended), each to a fresh
  cpp-implementer in its own worktree, unbuilt. The waiting questions are put to the user one at a time afterwards.
  - The Bevy wording is not waiting: the vision carries it (32de8c0), and §4 item 6 and §5 item 26 of this journal were
    stale on it.
- **411. Node 9 unit 11's second revision is d1478b7 on feature/n9-unit-11 (unbuilt; format and lint PASS on the changed
  C++), and its two interpretations are accepted.** SSC.D407's rule is
  `should_show_window(frame_count, window_visibility)`, with strong types in place of the ruling's example signature
  (CPS.R70, CPS.R28), and `sdl_host` gains `presented_frames`, added to the viewer spec's roster. No test drives
  `run_frame` now, which follows from SSC.D407.
- **412. Node 9 units 3 and 4's third revision is caca01d on feature/n9-units-03-04 (unbuilt; format and lint PASS), and
  `edit_history`'s default state is `solve_input{}`, the empty input.** SSC.D408's first check is answered: every member
  has an initialiser and no invariant of the type is broken. The empty input has no loops, which the case parser refuses
  on reload, but no production path builds a default session and editing a real input cannot reach it, so it is accepted
  over `make_starting_input()`.
  - Accepted: `tests/pun_check.h` gains a member-function-pointer overload (a shared test header, to watch at the
    merge); three rows that pinned states no longer constructible are removed and one added (75 `session.` names).
  - For SSC.D409's sweep: `session::preview` and `session::previewed` can still disagree.
- **413. The user, 2026-12-22: Performance gets its own new roadmap node (the benchmark spec's question 1), and its
  scope is far broader than the drafted harness.** It looks across the codebase with four aims, and it starts from two
  pieces of groundwork.
  - Groundwork 1: a baseline performance audit that times the main high-level sections of the code.
  - Groundwork 2: an operational analysis of the algorithm giving an expected lower bound for each of those timings
    (roughly how many instructions a part of a solve needs, and how long that should take on the testing platform),
    compared with the measurements.
  - Aim 1: the price paid for the determinism claims, and whether more performance can be offered for less determinism,
    for example a narrower input domain that keeps the solver further from liminal values.
  - Aim 2: architectural refactors for performance, for example values that are frequently needed computed up front to
    move branching out of hot loops.
  - Aim 3: whether the layers of the solve are well arranged for calculations and predicates, or repeat-calculate values
    for predicates that run in several places.
  - Aim 4: where local code can be reorganised to maximise vectorised operations, including what auto-vectorisation will
    conservatively miss that an ISPC kernel could hold.
  - The user: "this Node is incumbent on leaving behind Typescript parity, as C++ has a completely different performance
    floor for algorithm design." The lead reads this as: the node is ordered after the parity milestone, node 12, which
    replaces the drafted spec's "after node 7, before node 12".
- **414. Node 7 units 11+12's revision is 1ba5392 on feature/n7-units-11-12-terminal-cases (unbuilt; format and lint
  PASS on the changed C++), with all 8 safety and 31 style findings of SSC.D404 fixed and none rebutted. Every wave 2
  revision is now committed and the merge can start.**
  - Accepted: the eight `triangle.determinant.*` rows are removed, because `determinant3` is file-local and a direct
    call would be a test seam (CT.R13); skewed-wall solve rows and a NaN triangle row carry the coverage that remains.
  - The spec rosters do not yet list `close_edges`, `make_colliding_edges`, `find_arrival_since_birth` or `attach_edge`:
    they are amended at the merge, splitting single-loop-events-decisions.md (501 lines) if the amendment lands there.
  - Watch at the merge: `Scripts/lint_waivers.py` changed, so `tooling` covers it; the implementer started
    `dev.py tooling` against its role and stopped it, and no result of that run counts.
- **415. The user, 2026-12-22: The performance node's measuring may start before the parity milestone, in parallel with
  other work, on any section of code that is production-ready and that no downstream node will change.** This corrects
  the lead's reading in SSC.D413: it is the node's changes that depend on leaving TypeScript parity, not its
  measurements.
- **416. The user, 2026-12-22: Performance comparisons are built with preprocessor directives on experimental branches,
  and the harness makes no swapped copies of solver sources (the benchmark spec's question 2).** The loser is deleted in
  place and the directives never reach main. Branch naming, the merge-down routine and how the rule is enforced are
  under discussion.
- **417. The user, 2026-12-22: The experiment scheme of SSC.D416 is fixed.**
  - Branches are `experiment/<slug>`; the standing one is `experiment/profile-directives`.
  - `feature/standalone-solver` merges down into it, never the reverse. A winner is rewritten as a clean change on an
    ordinary feature branch, never merged or cherry-picked.
  - Every experiment has its own macro, off by default, named with the prefix `SKELETON_EXPERIMENT_`.
  - Each measured commit gets an annotated tag `perf/<name>`. Losers are deleted once their figures are recorded and
    tagged.
  - `check-full` fails when the prefix appears in the code; `check` allows it.
  - The CLAUDE.md Branches section gains one line for it. The line and the `check-full` rule land with the performance
    node's first change.
- **418. The user, 2026-12-22: The performance node uses proven tools in place of a harness's own timer: Google
  Benchmark for outside-in timing and comparisons, and Tracy for zones inside a solve, including while the GUI is driven
  (the benchmark spec's question 3), subject to a check of their features and licences.** Tracy zones that sit in
  `solver/` live behind `SKELETON_EXPERIMENT_` directives on experimental branches (SSC.D417). Downloading either still
  needs the user's approval. This replaces the lead's recommendation of a timer of its own.
- **419. The user, 2026-12-22: Recorded benchmark results are committed on the experimental branch, just before their
  `perf/` tag (the benchmark spec's question 4).** Each is Google Benchmark's JSON and names the machine, compiler and
  preset. Tracy traces stay out of git.
- **420. Journals, findings, issues and specs about performance are written on the feature line, never on an
  experimental branch, so they reach main.** The experimental branch holds only directives, harness work and raw
  results. A finding cites its `perf/` tag, which resolves from any branch once the tag is pushed with it. This answers
  the user's question of 2026-12-22 about journals stranded on experimental branches.
- **421. The user, 2026-12-22: Each experimental branch is run in its own worktree, so whoever drives it writes notes on
  the feature line from the main checkout without switching branches (SSC.D420).** Builds and result files stay in the
  experimental worktree. Journals and notes are written only in the checkout that is on the feature line.
- **422. The user, 2026-12-22: A performance decision cites figures from both `windows_clang` and `windows_msvc`, with
  the fusing variant when the floating-point guard is the subject (the benchmark spec's question 5).** A difference in
  vectorisation between them is a prime candidate for an ISPC kernel, so that every platform vectorises alike. An ISPC
  kernel is also held to the determinism claim: its bits are compared across targets (the lead's addition).
- **423. The user, 2026-12-22: `CLAUDE.md`'s Commands table gains a `bench` row when the operation is built, with its
  wording shown to the user then (the benchmark spec's question 6), and the harness with its `bench` operation lives on
  the feature line.** Only the `SKELETON_EXPERIMENT_` directives, the Tracy zones and the recorded result files live on
  experimental branches. All six of the spec's questions are now answered (SSC.D413, SSC.D416, SSC.D418, SSC.D419,
  SSC.D422 and this).
- **424. The wave 2 merge and the performance node's spec are dispatched side by side, each in its own worktree.** A
  cpp-implementer merges the eight branches into integration/wave-2 (worktree ../skeleton-solver-cpp-wave2) with the
  known reconciliations, unbuilt; a verifier follows. An Opus spec writer writes node 18's spec and roadmap entry on
  docs/performance-node (worktree ../skeleton-solver-cpp-perf-spec), for the lead's approval.
- **425. The user, 2026-12-22: The Opus audit waits until the rest of nodes 7 and 9 is written; the trigger at three
  completed work units is set aside until then.** The user: the audit is premature now, so press on with the two nodes
  and audit at that milestone. Its range starts at 2715295, the last audited commit. The audit before any merge to main
  still applies, and no merge to main comes before nodes 1 to 9 are complete (SSC.D375).
- **426. Wave 2 is merged on integration/wave-2 at 9176679 (unbuilt; lint PASS on the resolved and changed C++; 7,168
  manifest rows, nothing missing or extra against any parent), and goes to one cpp-verifier.** The integrator's
  reconciliations are accepted: `is_record_shown` is gone in favour of `get_shown_origin`, `is_listed` gives way to
  `contains_value`, four test helpers that collided in the one binary are renamed, and the events spec is split, its
  layer half into single-loop-layer-decisions.md under the same `approved` status. interactive-demo-decisions.md is 510
  lines and splits at its next amendment.
- **427. The user, 2026-12-22: All fifteen presets run only when nodes 7 and 9 are ready to be marked complete. Until
  then, verification uses `verify`'s three closing presets, including for changes to the environment check, a flag or a
  preset.** This sets aside SSC.D208's and CLAUDE.md's `verify all` trigger until that milestone. `check-full` is the
  gate before a merge to main and is not run on wave 2 either (the lead's reading).
- **428. Node 18's specs are delivered as 4b7118d on docs/performance-node (performance-decisions.md and
  performance-measurement-decisions.md, both `proposed`), and the lead has read both and finds them sound.** They stay
  unmerged until the user answers the spec's nine questions, put one at a time. docs/benchmark-spec is superseded and is
  not to be merged.
  - Not established: that WSL's hardware counters count (the writer's probe was refused by a hook and was not worked
    around), and that Google Benchmark or Tracy builds with the pinned toolchains.
- **429. The user, 2026-12-22: Production-ready code is merged with its closing verification passed, and code "will
  change" when planned work names it (node 18, question 1). Single-loop whole solves are also timed once node 7 is
  complete, provisionally, and retimed after node 8.** The user: the figure should not shift dramatically, and if it
  does the node asks why.
- **430. The user, 2026-12-22: Google Benchmark v1.10.0 and Tracy v0.15.1, with Tracy's matching viewer binary, may be
  downloaded, pinned by SHA-256 and for development only (node 18, question 2).** ISPC waits until the vectorisation
  study names a first kernel.
- **431. The user, 2026-12-22: numpy 2.5.4 and scipy 1.18.1 may be installed for Google Benchmark's `compare.py`, in a
  Python environment of their own under `build/` (node 18, question 3).** The system Python holds numpy 1.26.4 and scipy
  1.12.0, which the pinned environment leaves alone.
- **432. The user, 2026-12-22: The harness also times a unity build of the unmodified sources, beside the directive
  experiments, and its output digests must equal the baseline's (node 18, question 4).**
- **433. The user, 2026-12-22: libpfm is installed in WSL for hardware counters, and counters are recorded on Windows
  only for a gap nothing else explains, run by the user (node 18, question 5).** Decisions still cite the Windows
  presets' times. That WSL's counters count is still unproved.
- **434. The user, 2026-12-22: ISPC kernels may ship inside `solver/`, switched on by one flag and off by default (node
  18, question 6).**
  - Plain C++ for every kernel always stays. Kernels sit in a folder of their own that can be deleted.
  - By default `solver/` compiles out of the box as standard C++: nobody has to find an off switch or download ISPC.
  - Switching them on must be easy for a vendoring host, because the user expects such hosts to use ISPC where it gains.
  - Both forms give identical bits, tested with the flag on and off.
  - Scope 12, 18 and 45 are reworded when the first kernel is adopted.
- **435. The user, 2026-12-22: A host whose build system generates its own ISPC headers must be able to drop the
  library's hand-written kernel declarations, with no conflict (node 18, amending SSC.D434).** The user expects their
  downstream host's build tool to generate those headers itself. The lead's design for it: one macro swaps our
  declarations for the generated headers, kernel interfaces take only pointers and sizes of built-in types, and our
  tests also build against headers that ISPC itself generates. How the host's build tool behaves is the user's to check
  downstream (clean room).
- **436. The user, 2026-12-22: The CLAUDE.md Branches line is approved, and lands with the check that enforces it (node
  18, question 7).** It reads: "Performance experiments run on `experiment/<slug>` branches in their own worktrees,
  behind `SKELETON_EXPERIMENT_` macros: the feature line merges into them, they never merge back, and `check-full`
  refuses the prefix. A winner is copied, without its directives, onto an ordinary feature branch."
- **437. The user, 2026-12-22: Any offer of less determinism is an explicit opt-in, with today's claim as the default
  (node 18, question 8).** The user's expectation, to test: the algorithm is cubic overall and is made of serialised
  ordering decisions, so relaxing determinism is unlikely to win much that a unity build does not.
- **438. The user, 2026-12-22: The first release does not wait for the performance node: release first, optimise after
  (node 18, question 9).** All nine of the spec's questions are answered (SSC.D429 to SSC.D437), and the specs are
  revised to them before they are approved and merged.
- **439. Wave 2's first build at 9176679 fails on two warnings-as-errors, and one repair goes to a fresh
  cpp-implementer, with the picture-check defect (SSC.F135) beside it.** `check`, `tooling` and a fresh-clone viewer
  build passed, and windows_clang_sanitised passed all 7,168 with none red. windows_msvc and windows_viewer stop on
  C4365 in interactive_demo_session_opening_tests.cpp, and linux_gcc_fma stops on maybe-uninitialized at
  session_shown.cpp:146, so `viewer check`'s frame check has not run. `verify` printed `pictures: PASS` with two of
  three presets holding no pictures. Record: Saved/Reviews/wave-2-integration/record.md.
- **440. Wave 2's repair is 032d7a3 on integration/wave-2 (unbuilt), and goes to the verifier.** The two int literals
  are unsigned, `select_refusal`'s helper now writes into the selection in place for GCC, and `compare_pictures` ends
  `pictures: INCOMPLETE` naming any preset with no pictures, with a failing comparison outranking it (SSC.F135 closed
  once `tooling` passes). MSVC had not compiled about 38 of 364 targets when it stopped, so further failures are
  possible.
- **441. Node 18's specs are revised to the user's answers as d22fc36 on docs/performance-node, still `proposed`, with
  one reading to confirm before approval: whether "optimise after" (SSC.D438) means no performance change lands before
  the first release.** The writer read it so, moving changes from after node 12 to after node 17 and letting node 14
  publish without waiting for this node's harness.
  - The lead accepts the writer's two additions, each following from SSC.D434 and SSC.D435: a probe in every kernel that
    refuses the solve when a host compiled it with fusion or fast maths, and one exception to the include-form rule for
    the macro that swaps the declarations. A winner is "copied" (SSC.D436), still as a clean change.
  - Left to the first kernel's proposal: the scope amendments (11, 28, 62 beside 12, 18, 45), ISPC's download and
    release, where experiments keep .ispc files, and its multi-target dispatcher against scope 15.
- **442. The user, 2026-12-22: No performance change lands before the first release (node 17); measuring and studying
  may run ahead of it.** The user leant yes on the lead's question, as it makes a simple milestone to plan around. This
  confirms SSC.D441's reading of SSC.D438.
- **443. Node 18's two specs are approved by the lead and merged into the arc branch from docs/performance-node.**
  performance-decisions.md and performance-measurement-decisions.md traverse node 18, which the user added (SSC.D413),
  and hold the user's answers (SSC.D429 to SSC.D438, SSC.D442). The lead checked the ISPC vendoring rules, decisions 55
  to 77 of the performance spec, against SSC.D434 and SSC.D435. The harness is node 18's first change and is not yet
  dispatched.
- **444. Wave 2 at 032d7a3 is one Linux GCC error and the viewer's clang-tidy findings short of green, and a second
  repair goes to a fresh cpp-implementer.** `check` and `tooling` pass (589 tests, so SSC.F135 is closed); windows_msvc
  and windows_clang_sanitised each pass 7,168 with none red and identical pictures. linux_gcc_fma does not build:
  `expect_retired` is ambiguous between two test headers at solve_stages_merges_whole_tests.cpp:324. `viewer check`
  stops in clang-tidy on the window files, their first run, so the frame check has not run. Record:
  Saved/Reviews/wave-2-integration/record-2.md.
  - Both verifiers of this wave started a `check` in the main checkout by mistake: a verifier brief for a worktree says
    to `cd` there first.
- **445. The user, 2026-12-22: Wave 3 is all seven dispatches, once wave 2 passes verification.** A: node 7 unit 18. B:
  unit 19, with the dormant wavefront pair. C: unit 20 and the rest of unit 21. D: node 9 unit 5. E: units 7 and 8. F:
  units 12 and 13. G: units 14 and 15. Each is reviewed by both reviewers; they are written against the specs' rosters
  and merge in dependency order. Unit 20 is written before 18 and 19 are built, a repair risk the user accepts.
- **446. The two points to settle before wave 3 are settled.**
  - **Q9 (SSC.D390): "node 4's test table", which `canvas.<id>` counts against, is the class table of headless-demo
    decision 21**, as node 4's `skeleton.headless_demo.render.<id>` rows assert it. The canvas test reuses that
    test-side expectation if there is one to reuse, else states it from the table. It never derives an expected class by
    calling the production classifier.
  - **SSC.F126 changes nothing in wave 3:** the port keeps upstream's `arrivalsShareMoment` bit for bit until parity
    (SSC.D29). The implementers of units 18 to 20 report whether an infinite arrival can reach it from their callers.
- **447. Wave 2's second repair is 588dda7 on integration/wave-2 (unbuilt), and goes to the verifier.** The redundant
  `expect_retired` overload is deleted (CPS.R72), and the window files' tidy findings are fixed with narrower SDL
  includes and one extracted helper, with no new waiver. Only `viewer check` can prove the window fixes. `tooling` is
  not rerun, as no Python changed.
- **448. Wave 2 is verified at 588dda7 and merged into the arc branch.** `check`, `verify` and `viewer check` pass:
  7,168 passed with none red on windows_clang_sanitised, windows_msvc and linux_gcc_fma, pictures identical across the
  three, and the frame check ran and held for the first time. `tooling` passed at 032d7a3, and no Python changed after
  it. The fresh-clone proof ran at 9176679. Record: Saved/Reviews/wave-2-integration/record-3.md. This closes node 7
  units 11, 12 and 15 to 17 and node 9 units 3, 4, 6, 9 and 11.
- **449. Wave 3 is dispatched, from the arc head after SSC.D448, each in a worktree ../skeleton-solver-cpp-w3-<a..g>.**
  A feature/n7-unit-18, B feature/n7-unit-19, C feature/n7-units-20-21, D feature/n9-unit-05, E feature/n9-units-07-08,
  F feature/n9-units-12-13, G feature/n9-units-14-15. Each returns unbuilt, then takes both reviewers.
- **450. The "first failed step" button is unit 14's, and the guard against a jump beyond the snapshot count is units 12
  and 13's `find_failed_step` in demo/viewer/step_positions.h, which unit 14 calls (SSC.D406's window duty split between
  two wave 3 siblings).**
- **451. The user, 2026-12-22: Wave 4 is launched in the next session, not this one, even if this session does not
  otherwise need to wrap.** This session aims to see wave 3 reviewed, revised, verified, integrated and merged.
- **452. Units 14+15, safety review (6 findings): the unconfirmed one, F2, is upheld. The open and save fields give
  UTF-8, and a non-ASCII path must reach the filesystem as that path on every platform. Opening or starting a session
  also resets a pending drag and an armed hole placement, which is done when units 14+15 and 12+13 are merged.** Report:
  Saved/Reviews/n9-units-14-15/n9-units-14-15-cycle1-safety.md. The revision waits for the style report.
- **453. Node 9 units 12 and 13 are 93e08f1 on feature/n9-units-12-13 (unbuilt), and two roster additions are accepted,
  to be written into the specs at the merge: `edit_history::is_at_last_state()` (demo §1), which lets redo be disabled
  without copying the history, and `enum class hole_placement` in `viewer_state` (viewer §1).**
- **454. Node 7 unit 19 is 5d6b081 on feature/n7-unit-19 (unbuilt, step_driver.cpp not yet clang-tidied), and its added
  `find_refusal_diagnostic` is accepted, as SSC.D328 has node 8 rely on it.** The missing row for `one_bisector_child`
  (decision 28) is owed at the wave 3 integration, once unit 18 is in the tree; the two weaker gaps (no row sees
  `step_members` during a handler, none separates the two limits) go to the reviewers.
- **455. Units 12+13, safety review (9 findings): the three unconfirmed are upheld.** F4: pan, wheel zoom and fit do
  nothing while a vertex drag is in progress. F6: Delete and Shift+Delete treat a selected exterior node or edge as the
  vertex or edge the canvas halos (canvas 10). F7: nothing off the canvas reaches Dear ImGui or SDL, dots and labels
  included (demo 44). Report: Saved/Reviews/n9-units-12-13/cycle1-safety.md. The revision waits for the style report.
- **456. Unit 19, safety review (9 findings): the unconfirmed F8 is upheld, so a row must reach the step limit by the
  step count alone.** Report: Saved/Reviews/n7-unit-19/unit19-cycle1-safety.md. The revision waits for the style report.
- **457. Units 20+21, safety review (4 findings): F1 is upheld, and its fix is in the revision of these units.**
  `find_outcome_differences` lacks the two readings proof decision 12 requires (a recorded -0 component as +0, a
  recorded `max_offset` of inf as absent, DIFF-70), so `skeleton.solve_comparison.matches_record.pentagon_house` would
  be red. The code is in tools/oracle_reader, outside the unit's first range. Report:
  Saved/Reviews/n7-units-20-21/unit20-21-cycle1-safety.md. The revision waits for the style report.
- **458. The canvas's stub for an edge without a target is node 4's rule at 24 points: the offset is 24 points times the
  basis, not normalised, and a basis with a component that is non-finite or beyond 2 gives a dot (demo 50; the drawing's
  `farthest_basis`).** Units 7+8 implemented this. Unit 5 adopts it from one shared helper, so its revision waits for
  units 7+8's and starts by merging that branch. Demo 50's wording is amended at the merge.
- **459. Units 14+15's revision is 31a2407 (unbuilt), and its rebuttals of style F6, F18 and F29 are upheld; the spec
  amendments they leave to the lead are made at the merge.**
  - Accepted: non-ASCII paths are handled by a UTF-8 process code page, set by a manifest on every program that links
    the window. It needs Windows 10 1903 or later, a floor for the demo only.
  - Accepted additions: `panel_queries.h`, `opened_input.h`, `replace_session`, `make_replay_case_path`,
    `spell(case_roster)` and the manifest.
  - Owed at the merge: `replace_session` resets a pending drag and armed placement (SSC.D452), and units 12+13's
    `find_selected_loop` gives way to the one in `panel_queries.h`.
- **460. A solved edge that vertex removal made from several input edges is labelled `e<id>` once, at the middle of its
  first drawn input piece (units 7+8, safety F6 rebutted).** The middle of the solved edge would sit on the removed
  vertex's `x`. Canvas 13 and 15 are silent, so the spec says it at the merge.
- **461. Unit 19's revision is 82daa1c (unbuilt), with `drive_steps`, `make_step_limit` and `step_observer` unchanged,
  and three test rows are owed at the wave 3 integration, once units 18 and 19 share a tree:** safety F1 (a row that
  sees `step_members` during a handler), F3 (a failure before the last boundary) and F6 (`one_bisector_child`,
  SSC.D454). Safety F9's rebuttal is upheld and the roster is amended at the merge.
- **462. Unit 18's revision is a43bfbb (unbuilt), with `handle_layer` unchanged and the rebutted part of safety F3
  upheld: a closure or merge-termination failure needs a non-finite position that cannot reach `handle_layer`.** Its new
  `layer_resolution.h` and `unaccepted_edges.h` are written into the layer spec's roster at the merge, and
  `tests/solve_stages_builders.{h,cpp}`, shared with unit 19's revision, is listed once.
- **463. Units 12+13's revision is 1a426ba (unbuilt), and style F10 is upheld over the rebuttal: the roster changes so
  that `draw_columns` passes the reserved height to `draw_canvas_panel`, since the rows it reserves are its own.** The
  merge reverts 1a426ba and amends viewer §1. The six edit and view buttons stay unclicked by any test, which the user's
  run of the window covers.
- **464. Units 20+21's revision is 3380994 (unbuilt), with all 4 safety findings fixed and 36 of 37 style findings;
  style F20, a `spell_link` duplicated with unit 19's branch, is owed at the integration.** The DIFF-70 readings
  (SSC.D457) cover only the doubles single-loop decision 40 lists. `value_comparison.h` moved to the oracle reader's
  public include directory.
- **465. Units 7+8's revision is a3d0638 (unbuilt), with SSC.D460's rebuttal and style F8 and F32 answered differently
  from their asking, both accepted; unit 5's revision is dispatched on top of it (SSC.D458).**
- **466. Node 7's half of wave 3 is merged on integration/wave-3 at a95a10f (unbuilt; 7,251 manifest rows, nothing lost
  against any parent), with the three SSC.D461 rows written, and is verified now, ahead of node 9's half.** Node 9's
  branches are integrated apart once unit 5's revision lands, and the two meet afterwards. The F1 row takes one bisector
  out of its step's ring, and the F3 row does not derive its second step's result: both are accepted as planted states.
- **467. Unit 5's revision is 5dec4c1 (unbuilt), with its style F2 rebuttal upheld (SSC.D458) and two behaviour changes
  accepted: an edge wholly off the canvas is not picked or inserted on, and a double click refuses a position more than
  1 point from the closest point.** Canvas 18 gains both at the merge. Node 9's half of wave 3 is integrated on
  integration/wave-3-node9, apart from node 7's, which is under verification.
- **468. Node 9's half of wave 3 is merged on integration/wave-3-node9 at 67c5e13 (unbuilt; 7,381 manifest rows, nothing
  lost against any parent), and waits for the verifier that is on node 7.** The lead records that
  interactive-demo-session-decisions.md, split from the demo spec, keeps its `approved` status, the text being already
  approved. `get_input_selection` has no headless row: only `viewer check` covers it.
- **469. Node 7's half of wave 3 passes 7,251 with none red on windows_clang_sanitised and linux_gcc_fma, the first
  whole solve in C++ included, and `check` and `tooling` pass (a95a10f); windows_msvc does not build, on C4365 at
  solve_stages_pipeline_tests.cpp:198 and 220.** No separate rerun: one implementer repairs it and joins
  integration/wave-3-node9 into integration/wave-3, and one verification covers both halves. Record:
  Saved/Reviews/wave-3-integration/record-node7-1.md.
  - C4365 on an int literal initialising an `optional<size_t>` has now broken a first MSVC build in three waves
    (SSC.F134): a lint text rule for it is owed.
- **470. Wave 3 is joined on integration/wave-3 at 1320499 (unbuilt; 7,463 manifest rows, nothing lost or repeated
  against either half), with six C4365 literals fixed, and goes to one verifier: `check`, `verify`, `tooling` and
  `viewer check`.** Node 9's half has never been built, so further failures are expected.
- **471. Joined wave 3 at 1320499 is red in node 9 alone, and one repair goes to a fresh cpp-implementer.** Every test
  outside `skeleton.interactive_demo` passes on all three presets (5,705 on windows_msvc and windows_clang_sanitised),
  with `check` and `tooling`. The failures: an AddressSanitizer stack-buffer-overflow read in demo/document
  `find_case_body` during `input_accepted.plain`; an access violation in the same suite on windows_msvc; one red on
  linux_gcc_fma, `picking.exterior_node_is_not_picked`; and C4459 at canvas_panel.cpp:54, which stops `viewer check`
  before the frame check. Record: Saved/Reviews/wave-3-integration/record-joined-1.md.
- **472. Wave 3's repair is 26278d9 on integration/wave-3 (unbuilt), and goes to the verifier.** Both crashes came from
  one ODR violation: `detail::input_line` defined in demo/document (24 bytes) and in demo/interaction (56 bytes); the
  document's is now `numbered_line`. The red picking row was wrong against demo 49 and 50 and is corrected. The C4459 is
  a renamed parameter. That the msvc access violation shares the cause is inferred, not shown.
  - Nothing in the gates catches one name defined twice in a namespace across libraries: a lint or link check is a
    candidate.
- **473. The user, 2026-12-22: A lint rule that rejects a type name defined twice in one namespace is approved, and is
  built next session (SSC.D472's gap).** For the recurring C4365 (SSC.D469), the first thing tried is a clang-tidy query
  check that matches the construction of a `std::optional` of an unsigned type from a signed argument, proved against
  the past failures; the user asked whether a query can catch it (SSC.D173).
- **474. Wave 3 at 26278d9 is green on all three closing presets (7,463 each, none red, pictures identical, `check`
  passing), and only `viewer check` fails: an accidental-type-pun static_assert at viewer_pun_checks.cpp:20.** It goes
  to a small repair. Nothing merges until the frame check has run. Record:
  Saved/Reviews/wave-3-integration/record-joined-2.md.
- **475. Wave 3's viewer repair is 649c768 (unbuilt), and is verified by `check` and `viewer check` alone, since it
  touches only demo/viewer and tests/viewer_check, which no preset compiles.** `window_position`'s (x, y) takes the
  point exemption from the pun check (CPS.R70), which is accepted. The `replace_session` pun check is partly empty,
  `opened_input` being only forward-declared there: an open item.
- **476. Wave 3's viewer check is running on 649c768.** The window's frame check is the last gate before wave 3 merges
  into the arc branch.
- **477. Wave 3's window now builds, and `viewer check` stops on one clang-tidy finding (649c768):
  clang-analyzer-cplusplus.InnerPointer, reported at MSVC's `<exception>`:108 with no translation unit named, so the
  frame check has still not run.** One implementer finds the cause by reading and makes `viewer check`'s report name the
  translation unit of each finding, so that the next run identifies it if the reading is wrong. Record:
  Saved/Reviews/wave-3-integration/record-joined-3.md.
- **478. Wave 3's window fix is 50ce402 (unbuilt), and goes to the verifier: `check`, `tooling` and `viewer check`.**
  The throwing `std::filesystem::exists` call takes an `error_code` (SSC.F139), and `viewer check` now names the file it
  was analysing on a finding reported elsewhere.
- **479. Wave 3 at 50ce402 builds, tidies and reaches the frame check, which fails at its first assertion: "a non-ASCII
  save path made no file of that name", with `saved-é.case` on disk in the check folder.** `check` and `tooling` (590
  tests) pass, so SSC.F139's fix holds. One implementer takes it. Record:
  Saved/Reviews/wave-3-integration/record-joined-4.md.
- **480. Wave 3's frame check fix is 239ead3 (unbuilt), and goes to the verifier: the check was wrong and the program
  right.** No MSVC build passes `/utf-8`, so cl read the check's `é` literal in code page 1252; the literal is now an
  escape. Adding `/utf-8` to the MSVC builds is an open item for the all-presets milestone (SSC.D427).
- **481. The frame check's `unresolved` assertion is wrong until the window solves live, and the run at 239ead3 shows
  the window drawing a holed record complete.** Exit 6's "`unresolved` stubs and no `skeleton`" is for the solved
  outcome from node 9 unit 20; until then the recorded frame must hold the `skeleton` class's colour. The lead's reading
  of the written PNG also finds two faults no row catches: one interior edge, from the outline's top-right corner, drawn
  thin and dark where its like are blue, and a lighter horizontal band in the region fill spanning the hole's height.
  All three go to one implementer.
- **482. Wave 3's frame fixes are a32ff35 (unbuilt), and go to the verifier by `check` and `viewer check`.** The window
  now paints strokes, dashes and halos as filled quadrilaterals and fill spans on whole pixels, because Dear ImGui's
  textured anti-aliasing is sampled at the nearest texel by SDL's software renderer; two rows (`find_faded_fill`,
  `find_thin_edge`) cover it. Left open: mark rings still use `AddCircle`; decision 25 of the holed proof spec still
  expects `unresolved` stubs; the double-click row depends on real time.
- **483. The frame check's thin-edge row asks for 0.7 of the expected ink, not 0.85.** At a32ff35 the top-left 45-degree
  edge holds 1.75 of 2.12 pixels (0.83); the fault the row exists for held 1.0 to 1.3 (at most 0.61), so 0.7 still fails
  it. The 0.85 was never measured against a correct frame. The remaining unevenness in line weight is taken to be SDL's
  software rasteriser, unconfirmed: the user's `viewer run` on the GPU renderer is where it is checked.
- **484. The frame check's thin-edge row (`find_thin_edge`) is deleted, and no ink threshold replaces it (superseding
  SSC.D483).** Measured on the a32ff35 frame, a correctly drawn axis-aligned 1.5-point line holds 0.67 of the expected
  ink, two pixels of red 135, against at most 0.61 for the fault: the row measures SDL's software rasteriser rather than
  the window's code. The quadrilateral painting and `find_faded_fill` stay. Line weight on the GPU renderer is checked
  by the user's `viewer run`.
- **485. The user, 2026-12-22: No test judges how the window's drawing looks until the user has used the demo:
  `find_faded_fill` is deleted with `find_thin_edge` (SSC.D484).** The user: such tests are opinions for the sake of
  testing something, until the demo's renderer has been physically tried. The frame check asserts that the expected
  colours appear and that input works; what is drawn is covered by the composition rows on every preset. The 1.5-point
  width and the other stated sizes are the user's to judge at the window. The painting fixes stay until then, and the
  quadrilateral line painting is reverted if it makes no visible difference on the GPU renderer.
- **486. The user, 2026-12-22: Wave 3 does not wait on the demo window.** The user: we should not get stuck in the weeds
  on a demo UI no human has seen yet. If the next `viewer check` passes, wave 3 merges. If it fails on more than a
  one-line fix, the failure is recorded in an issue note, wave 3 merges with it, and the fix is first on the next
  session's list (the lead's reading of the user's agreement, stated to them).
- **487. Both look rows are removed (0fa6802, 6e3e5d8), and the deciding `viewer check` runs on 6e3e5d8 under
  SSC.D486.**
- **488. Wave 3 is verified at 6e3e5d8 and merged into the arc branch.** `check` and `viewer check` pass on 6e3e5d8, the
  frame check for the first time with every row; `verify` passed 7,463 on each of the three closing presets with none
  red and identical pictures at 26278d9, after which only window code, the frame check, their tooling and notes changed;
  `tooling` passed 590 at 50ce402, after which no Python changed. Records: Saved/Reviews/wave-3-integration/. This
  closes node 7 units 18 to 21 and node 9 units 5, 7, 8 and 12 to 15.

## Findings

- **F139. In a build with exceptions off, MSVC's throwing `std::filesystem` overloads read freed memory when they fail:
  `_System_error` passes `runtime_error` a temporary string whose `c_str()` alone is stored.** (the wave 3 window repair
  implementer, 2026-12-22, by reading MSVC 14.44.35207 headers; not confirmed by a run) clang-analyzer's InnerPointer
  reports it at `<exception>`:108. The demo's one such call, in tests/viewer_check/file_checks.cpp, now takes an
  `error_code`. Use the `error_code` forms in any no-exceptions code; `solver/` uses neither `std::filesystem` nor those
  exception types.
