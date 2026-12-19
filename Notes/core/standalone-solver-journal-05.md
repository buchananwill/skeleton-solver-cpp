---
title: "Standalone Solver: Session 5 Journal"
type: workflow
area: core
status: active
date: 2026-12-19
record_of: [standalone-solver-vision.md, standalone-solver-roadmap.md, standalone-solver-scope-decisions.md]
---

# Standalone Solver: Session 5 Journal

**This is the head of the thread**, continuing [session 4](standalone-solver-journal-04.md). Decisions continue at 209
and findings at F102, cited project-wide as SSC.D209 and SSC.F102.

## Reading order for a fresh context

1. §2, §4 and §5 below, then §3 for the operational manual.
2. Earlier decisions and findings only where this journal cites them, each with `journal.py show <id>`. **Do not read
   any journal end to end**, this one included.

## 1. The arc's charter

Convert the UE C++ straight-skeleton package into a standalone, MIT-licensed C++20 library with a host-free demo (SSC.D1
to SSC.D4). The vision is standalone-solver-vision.md, the scope is standalone-solver-scope-decisions.md and the route
is standalone-solver-roadmap.md, all beside this journal.

## 2. State as at bootstrap

**Not yet measured.** Session 4's §2 is the last measured state; re-measure, then replace this with
`journal.py set state`.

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

## Decisions

- **209. The user, 2026-12-19: Session 5 opens with the user's rulings on session 4's open items, 2026-12-19.**
  - The LLVM PATH entry is removed and Piste Perfect rebuilds without issue (closes SSC.F43's and SSC.D65's waiting
    item).
  - The rendered page from `dev.py render` is viewed and approved (node 4's completion ask).
  - No history rewrite before the first push: agreed with the lead's advice.
  - The repository is pushed as of session 4's close, to origin (github.com/buchananwill/skeleton-solver-cpp). The user
    pushed it; the lead did not. Any later push still needs the user's word.
  - CPS.R70, R71 and R73 amendments are not yet in the skill (only unit 1's patch was approved, SSC.D118): the lead
    drafts them as a patch under Saved/Reviews/feature-standalone-solver/ for the user to approve before applying.
  - Nodes 7 and 9 begin: node 9 goes straight to code; node 7 takes its spec revisions first.
- **210. The lead dispatches two jobs, 2026-12-19: an Opus spec edit and a Sonnet patch draft; node 9's code and node
  7's data wait on the first.**
  - The spec edit makes the four rows of node 9's decision 54 that amend node 4 §1 and proof §1, 12, 28, 29 and 30
    (SSC.D204, question 4). It is notes only, on the arc branch.
  - The patch draft puts CPS.R70, R71 and R73's amendments (SSC.D167, SSC.D178) in
    Saved/Reviews/feature-standalone-solver/cpp-style-r70-r71-r73.patch, unapplied, for the user's approval.
  - Node 9 goes straight to code, per the user, but its drawing's move changes node 4's headers, so the spec edit lands
    before that unit is dispatched.
- **211. The node 4 and node 7 proof amendments of SSC.D204 are made (commit 4e3d6d9), and the lead rules their two
  gaps.**
  - Node 4 decision 1 now says the source also links `demo/document`, because `source_failure` moved there.
  - **Node 9 builds `demo/document` first, in its first part, and node 7's demo move waits on it:** proof 34's wait
    table says so. Node 9's first part waits on nothing, so the wait costs nothing.
  - Node 7's solver, its stage tests and its data do not wait on `demo/document`.
- **212. Two implementers are dispatched, 2026-12-19, at b1da201: node 9's `demo/document` and `demo/replay`, and node
  7's test data.**
  - Node 9's unit is on feature/demo-document (worktree Saved/worktrees/node9-doc) and delivers the parser,
    `source_failure` and `demo/replay` that SSC.D211 puts first. The drawing's move, interaction and the solver wait for
    it or for the spec's own order.
  - Node 7's data unit is on feature/single-loop-vectors (Saved/worktrees/node7-data) and may export up to 3 MB
    (SSC.D186).
  - Both return unbuilt drafts, which the lead sends to both reviewers before any verifier runs.
- **213. The user, 2026-12-19: The LLVM 22 job is dispatched ahead of the node 7 and 9 reviews, 2026-12-19, at the
  user's word, and the roadmap's state table is brought up to the journals.**
  - The implementer works on feature/llvm-22 (worktree Saved/worktrees/llvm22) from b1da201, to
    llvm-22-toolchain-decisions.md, installing and downloading nothing.
  - The `verify all` row of CLAUDE.md (SSC.D208's narrowing) stays out of the job: the lead puts it to the user with the
    job's approved edits (SSC.D199).
  - The roadmap table now records node 1's remaining unit 3 debts, node 4's viewing as done, nodes 7 and 9 as started,
    the narrowed verification, the overdue audit and the push.

## Findings
