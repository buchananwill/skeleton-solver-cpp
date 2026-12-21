---
title: "Standalone Solver: Session 6 Journal"
type: workflow
area: core
status: active
date: 2026-12-20
record_of: [standalone-solver-vision.md, standalone-solver-roadmap.md, standalone-solver-scope-decisions.md]
---

# Standalone Solver: Session 6 Journal

**Superseded as head by [session 7](standalone-solver-journal-07.md),** closed at resuming the arc after the lint lock
merge on 2026-12-20 with decision 310 and finding F118. Continues [session 5](standalone-solver-journal-05.md).
Decisions continue at 306 and findings at F117, cited project-wide as SSC.D306 and SSC.F117.

## Reading order for a fresh context

1. §2, §4 and §5 below, then §3 for the operational manual.
2. Earlier decisions and findings only where this journal cites them, each with `journal.py show <id>`. **Do not read
   any journal end to end**, this one included.

## 1. The arc's charter

Convert the UE C++ straight-skeleton package into a standalone, MIT-licensed C++20 library with a host-free demo (SSC.D1
to SSC.D4). The vision is standalone-solver-vision.md, the scope is standalone-solver-scope-decisions.md and the route
is standalone-solver-roadmap.md, all beside this journal.

## 2. State as at bootstrap

Bootstrap on feature/standalone-solver at 927e615, matching local origin tracking ref without fetching. Existing edits
in Scripts/dev.py and Scripts/test_dev.py and untracked AGENTS.md, Scripts/agent_context.py and
Scripts/test_agent_context.py preserved. agent-check passed. Session 5 reported 4,698 passes and no reds through node 7
unit 4, inherited without rerunning. No build or dispatch. The dispatch pause in SSC.D301 remains. Codex lacks the named
Claude models for the team and the required Opus audit.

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
- **Clang:** Visual Studio's, at VC/Tools/Llvm/x64/bin, never the one on PATH (SSC.D18). It links ASan with UBSan
  together, and not UBSan alone.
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
  what each step needs. Give verifiers 15 to 30 minutes: `tooling` takes about 2.5 minutes and `check` about 1.
- **review.py resolves paths against its repo root:** reviewers of a worktree run it with `--root <worktree>` and write
  the report into the main tree's Saved/Reviews.
- **The Glob tool does not see Saved/worktrees:** read worktree files with Read and Grep by absolute path.
- **Each `test` run deletes old reports** (foundation decision 29): only the last run's report survives, so a verifier's
  record holds the rest. An unfiltered `test` needs the smoke target; filtered runs select suites by `ctest -R`.
- **Spec wording follows a user ruling in the same session:** when a ruling changes an edge, the lead aligns every spec
  that states it (SSC.D161).
- **Worktrees left at the end of session 3:** audit-1 (detached at 1d1f2ee, the audit's pinned tree), unit2-c2 (job c2
  in revision), and merged and removable: unit2-b1, unit2-b2, unit2-c, unit2-repair, node5, node6-spec, node6-exporter,
  node3. viewer-spike is evidence, never merged.

## 4. Next work

1. **Bootstrap:** load arc-lead and standing-cpp-team (never standing-ue-team), and standing-web-team for JavaScript.
   Run `journal.py brief`, `git status` and `git worktree list`. Session 4 ended on the user's choice, after nodes 6 and
   4 merged (SSC.D207). The roadmap's state table is the quickest picture of the nodes.
2. **Delegates:** give briefs for worktrees git -C and absolute paths. **Run one verifier at a time** (SSC.D196).
   Implementers sometimes hand back while their own background work runs, and have run `tooling` against their
   definition (SSC.F88): treat only a verifier's record as a record.
3. **Node 7's test data can be built at once** (SSC.D186: up to 3 MB agreed): the exporter's new families of node 7's
   proof spec. It was startable through the second half of session 4 and was missed.
4. **A small spec edit is due before any node 7 demo or comparison code** (node 9's question 4, SSC.D204): rule the
   shared edge classification, input parser and outcome comparison into node 4's spec and node 7's proof spec.
5. **LLVM 22** (llvm-22-toolchain-decisions.md, approved, SSC.D198): its wait on the reconfigure fix and node 4's
   drawing is over. LLVM 22.1.8 is installed (SSC.F85), and the user approved its three CLAUDE.md changes (SSC.D199).
   Its two one-off proofs may be scripted (SSC.D200).
6. **Then unit 2's close: `verify all` on all fifteen presets** (SSC.D86), then unit 3, the gate. Unit 3 also owes: the
   planted per-source fusion builds and the unity probe's source list (SSC.D185), the recorded-compiler reach gap for
   MSVC and GCC (SSC.F89), node 9's ThreadSanitizer row and sixteenth preset (SSC.D204), and the demo and reader in the
   gate's snapshot.
7. **Nodes 7 and 9 start their code** once node 6's C++ stage is merged: node 7 from its three specs, with
   perceptual_floor already in prepared_boundary and the issue note jittered-ring-clearance to write; node 9's first
   part (document, replay, drawing's move, interaction) waits on nothing else.
8. **The next Opus audit is due** (arc-lead's triggers): everything after 1d1f2ee, and before any merge to main. Many
   work units have merged since the first.
9. **Worktrees under Saved/worktrees/** are spent once their branches are merged; audit-1, msvc-probe and viewer-spike
   are detached or evidence. Removing them is safe for tracked work, but several hold working notes and reviews under
   their own Saved/: copy those out first. Never `git clean`.
10. **Narrowed verification** (SSC.D208): put CLAUDE.md's `verify all` line (drop "a numeric primitive") to the user
    with the LLVM 22 job's edit of the same row, and check the cpp-verifier brief and standing-cpp-team say nothing
    wider.
11. **HANDOVER, written 2026-12-19 when the lead's context filled (session 5, last entries SSC.D305, SSC.F116; numbering
    continues at SSC.D306 and SSC.F117).** Load arc-lead and standing-cpp-team; run `journal.py brief`. The arc branch
    is feature/standalone-solver. Merged this session: LLVM 22.1.8, audit-2 fixes, node 7 units 1 to 4 (4,698 passed,
    green), the drawing's move, node 10's spec (approved), the seam amendments for node 8, the output invariants
    (DIFF-70, no public NaN, infinity or -0).
12. **DISPATCH PAUSE (SSC.D301) is in force** because the machine is saturated (about 17 delegates, each `check` a
    clang-tidy pool per CPU): dispatch only the lint lock (feature/lint-lock, worktree Saved/worktrees/lint-lock, lint
    decisions 86 to 94) and verifiers that close a unit, until it lands; the user's standing instruction to dispatch
    unblocked work (SSC.D285) resumes after. The lint lock merges only after the user ratifies lint §5 (provisional
    answers: one run, 3,600 s wait, sample proof locked).
13. **Branches and states (all unbuilt drafts unless stated; worktrees under Saved/worktrees/):** node 7: unit 5
    revision in flight (solver-u5), unit 6 (solver-u6) and units 8 with 9 (solver-u89) written beside it and not yet
    reviewed, unit 10 in review (solver-u10, 079dce2), data revision in flight (node7-data), the fast and slow
    `compute_hypotenuse` unit (solver-hypot, SSC.D293); node 9: document unit green at a69bba2 but unmerged, a merge-fix
    of the arc head into it in flight (node9-doc), unit 10 in review (demo-viewer-build, 8f0d78a), units 1 and 2 not yet
    dispatched; node 10: G1 revision in flight (geometry-g1), G2 and G3 written (geometry-g2, geometry-g3), data in
    flight (node10-data); fixes: fix/audit-3 (fix-audit3, both reviews in, rulings owed), the `max_offset` spec
    amendment SSC.D300 in flight; docs branches: node 8 (docs/holed-solver-spec), benchmark harness
    (docs/benchmark-spec). Every draft needs review, then one verifier at a time (SSC.D196), then merge into the arc
    branch.
14. **Rulings owed by the lead:** audit-3 fixes (safety 7 findings with one unconfirmed: the oracle vectors do not
    isolate `is_reflex`, so parity of the weighted value is unproved; style 17); unit 10's reviews; node 9 unit 10's
    reviews; the `max_offset` trace (Saved/Reviews/feature-standalone-solver/max-offset-meaning.md) against SSC.D305,
    where the user disputed "rays meet no wall" (the lead's wording was loose and untraced).
15. **Waiting on the user:** lint §5; node 8 spec (4 + 3 questions, S9, S21); benchmark spec (6 questions); option (a)
    for the public +infinity `max_offset` (a lean, SSC.D300, pending the trace); page-colour type; a source for the
    Apache-2.0 text of SDL's bundled Khronos headers; CLAUDE.md's `viewer` row and the lint sentence; node 9 Q4, Q9 to
    Q11.
16. **Pending measurements:** the fusion-versus-outcome run (includes the plain-root `hypot` differential, the gate for
    flipping call sites to the fast form; conditions in SSC.D292); the `compute_hypotenuse` provenance is SSC.F116 (node
    7 internals in unit space may take the plain root; node 6's pre-normalisation checks and caller-space sites stay
    slow). Owed at the gate: `verify all`, `tooling` and the other presets for the merged tree (nine presets never
    built), the third audit's follow-up before any merge to main (SSC.D214: the merge gate cites the audit covering the
    head).
17. **Session 6 bootstrap supersedes stale scheduling above.** Start with session 5 items 11 to 16. Check the lint-lock
    draft f273aef against the spec and review evidence before tooling and user ratification for merge. The max_offset
    spec amendment is already at 927e615. Discuss the trace under SSC.D305 before treating the choice as final. Recheck
    worktree revisions and verifier records before scheduling.
18. **Apply SSC.D307 before resuming ordinary dispatch.** Retain the lint mutex and replace mandatory whole-tree checks
    before every review with lead-scheduled checks at least once per build. Preserve clean commits, independent reviews
    and review before build. Reconcile the specification, team and role instructions and verification commands.
19. **Lint progress after SSC.D309.** The cadence edits are in the arc checkout alongside pre-existing agent tooling
    edits. The lint-lock worktree held uncommitted revisions to f273aef after both reviews. Confirm clean revision,
    finding dispositions and tooling record before merging. Lint section 5 timeout and sample proof still await user
    ratification. Preserve the existing Scripts/dev.py edits when integrating the help line. Add the Commands wording of
    lint 94 on integration.
20. **Session 6 update.** SSC.D310 settles lint section 5. The two independent reviews converged, the clean revision
    b34d0af passed tooling (SSC.F118) and the guidance now follows SSC.D307. Once the lint-lock merge is committed the
    SSC.D301 pause ends. Bring the new arc head into any active worktree before starting more lint there, since older
    scripts lack the lock. Resume from the outstanding unit rulings in session 5, checking current revisions first.

## 5. Open items

Waiting on the user, none of it blocking:
- **The LLVM PATH entry:** removing it, then one watched Piste Perfect rebuild after signing in again, is the user's,
  and its result is unreported (SSC.F43, SSC.D65).
- **Skill text awaiting approval** (SSC.D118): CPS.R73 (the raw-pointer boundary is solver/include/ alone, SSC.D167),
  CPS.R71 (no defaulted equality over floating-point values, scope decision 30) and CPS.R70 (the third pun exemption,
  SSC.D178).
- **Show the user the rendered page** (`dev.py render`), which node 4's completion asks.
- **Before the first push: whether to rewrite history to drop superseded test data** (undecided). No remote is
  configured. A rewrite changes every later commit hash, which the journals cite, so it is done once, after every branch
  is merged and every worktree removed, keeping the commit map. The lead advised against it for the regenerated vectors
  alone.
- **Push and publication:** never without the user's word (SSC.D16, SSC.D113).
- **Further white papers to cite** (SSC.D28, SSC.F29), **further additions to the vision** (SSC.D13), and a second
  GoogleTest download for a full comparison of the vendored tree (SSC.D143).

For the lead:
1. **Standing texts of SSC.F34 still to reconcile:** the source-of-logic wording, which is node 12's.
2. **Node 10's atan2 and node 15's log, sin and cos:** sources and licences unexamined (SSC.F34).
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

- **306. The user, 2026-12-20: Lint belongs in cleanup, outside the edit loop.** The user objects that serialising
  redundant work would replace saturation with a queue. Hold the lint lock proposed under SSC.D296. Reassess repeated
  whole-tree checks before proceeding. The dispatch pause SSC.D301 remains pending a replacement approach.
  - **AMENDED by decision SSC.D307:** Retain the mutex. Lead schedules lint at least once per build.
- **307. The user, 2026-12-20: Keep the internal lint mutex and give the arc lead discretion over lint frequency, with
  at least one lint run per build.** The aggressive checks and experimental analysis for custom queries warrant regular
  feedback. Several drafts and revisions can pass through independent review between builds. Keep lint outside the edit
  loop and run earlier when useful. This lifts the hold on the mutex in SSC.D306. Align the pre-review check requirement
  with this cadence.
- **308. The mutex covers all worktrees and clones run by one Windows account on the machine.** Lint 87 locates it in
  user-local storage. Lint 86 must state that scope. Other accounts use separate folders.
- **309. Count one verification sweep on an unchanged clean commit as one build invocation for SSC.D307.** Standalone
  builds and rebuilds each require a passing check. The built-in check in verify covers the preset sweep. Preserve the
  existing test_dev.py contract that a returned lint failure fails the sweep but allows collection of preset results. A
  raised refusal still ends the operation.
- **310. The user, 2026-12-20: Approve the 60-minute wait and the same mutex for the tooling sample proof.** This
  resolves lint section 5 with one clang stage per Windows account across worktrees and clones under SSC.D307 and
  SSC.D308.

## Findings

- **F117. The repository edit hook formats a single file.** (Inspection of .claude/hooks/format-cpp.py,
  cpp-implementer.md and Scripts/dev.py, lint.py and programs.py) It invokes format_files alone. The implementer runs
  check on each clean draft and revision, which lints the whole tree with up to one worker per logical CPU. This permits
  overlapping pools as recorded in SSC.D296. This inspection does not identify every process that ran during the
  incident.
- **F118. All 479 tooling tests passed in 479.856 s.** (Clean tooling run on feature/lint-lock b34d0af, 2026-12-20) Two
  subprocess ResourceWarnings appeared. The mutex unit covers acquisition, stale holders, waiter reporting, timeout,
  release and exclusion of the sample proof from concurrent clang work.
