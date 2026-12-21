---
title: "Standalone Solver: Session 7 Journal"
type: workflow
area: core
status: active
date: 2026-12-20
record_of: [standalone-solver-vision.md, standalone-solver-roadmap.md, standalone-solver-scope-decisions.md]
---

# Standalone Solver: Session 7 Journal

**Superseded as head by [session 8](standalone-solver-journal-08.md),** closed at a change of harness from Codex back to
Claude Code on 2026-12-21 with decision 315 and finding F122. Continues [session 6](standalone-solver-journal-06.md).
Decisions continue at 311 and findings at F119, cited project-wide as SSC.D311 and SSC.F119.

## Reading order for a fresh context

1. §2, §4 and §5 below, then §3 for the operational manual.
2. Earlier decisions and findings only where this journal cites them, each with `journal.py show <id>`. **Do not read
   any journal end to end**, this one included.

## 1. The arc's charter

Convert the UE C++ straight-skeleton package into a standalone, MIT-licensed C++20 library with a host-free demo (SSC.D1
to SSC.D4). The vision is standalone-solver-vision.md, the scope is standalone-solver-scope-decisions.md and the route
is standalone-solver-roadmap.md, all beside this journal.

## 2. State as at bootstrap

On 2026-12-20 feature/standalone-solver at 25772b3, base d736cb1 on main, three commits ahead of local origin tracking
without fetching. All 48 linked worktrees clean. Preserved existing Scripts/dev.py, Scripts/test_dev.py and untracked
AGENTS.md, Scripts/agent_context.py and Scripts/test_agent_context.py. Inherited 4,698 passed with no reds through node
7 unit 4 without rerunning. agent-check passed. The lint lock merged, ending the SSC.D301 pause. Named Claude models
unavailable in Codex. Independent role reviews here cannot satisfy the Opus audit.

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

- **311. The audit repair must withdraw the claim of isolated weighted reflex parity.** Neither tests/oracle nor
  tools/oracle references isReflex or is_reflex, and a whole graph cannot establish that predicate on the hand state.
  Amend SSC.D290 on evidence only. Keep the correct geometric assertion, issue and named red under SSC.D10 and CT.R11,
  state the gap under CT.R15 and distinguish the upstream code trace from vector evidence. Both reviews of 61b4cd9 go to
  revision.
- **312. The terminal ladder needs a row distinguishing degenerate from parallel closure (events 77 to 79).** A hand
  square has lane 1e-6 and resolution at least sqrt(2) times that. Use parents 0 and 2, id 4 from (0,0) pointing up and
  id 5 from (0,2) pointing (1e-6,-1). Both births and the vertical travel offset are zero. Only the upper anchor passes
  the one-sided lane check. The symmetric lateral exceeds the lane, so the parallel arm admits and chooses the lower id.
  Reversing the phases changes the point. This is a derivation for the revision of 079dce2, pending execution. Reuse the
  mutable get_interior_edge overload of unit 5 on integration instead of retaining two writers.
- **313. The viewer lint configuration must carry the same two ImGui definitions as the window build.** The PUBLIC
  definitions of skeleton_solver_imgui in demo/third_party/CMakeLists.txt at 8f0d78a are missing from the window flags
  in Scripts/lint_tidy.py. Keep the viewer C compiler spelling cl. The viewer spec gives it literally, and the inherited
  absolute path describes C++ in the parent preset. No change to that pin.
  - **AMENDED:** Its second half is reversed: viewer check at c171e07 refuses 'relative path in the cache:
    CMAKE_C_COMPILER is cl', so the windows_viewer preset gives the C compiler the same absolute path form as its parent
    gives C++, and the viewer spec is amended to match. The two ImGui definitions stand.
- **314. Hold the unit 8 and 9 fast switch until a targeted differential passes.** Under SSC.D292 and SSC.D293, SSC.F120
  precludes using the global run as proof of unchanged bits. Keep the scaled implementation on existing sites. Check
  events 48, 50 and 52 in isolation before combining 71932f8 and 865f055, since the name compute_hypotenuse changes
  meaning. Take any remaining difference to the user with affected cases. This qualifies SSC.D297.
- **315. Integrate the lint-lock arc base into fix/audit-3 before its next reviews and give the stage tests one shared
  not_a_number.** 92aa699 puts the constant in solve_stages_checks.h. The arrival comparison at 25772b3 includes that
  header and defines the same namespace name at line 24. Git merges cleanly but C++ sees two definitions. Remove the
  duplicate in the integration revision and use the same shared constant when integrating the bisector, ladder, event
  order and coincidence rows. They have the same collision at c02ad14, 079dce2 and 71932f8.

## Findings

- **F119. A vertex exit can leave no finite bound even though the ray reaches the boundary.** (Pinned TypeScript
  206b78d, algorithm-helpers.ts 215-240 and collision-helpers.ts 759-763, saved upstream trace and corpus
  classification) The two positive length tests reject endpoints. In pentagon_house rays 7 and 8 meet vertices 4 and 1.
  Parallel non-parent walls offer positive infinity. In the recorded sample all 144 infinite bounds in 44 cases had a
  vertex exit and a parallel wall, all 6,455 absent bounds a vertex exit without one. This is a corpus observation. A
  finite arrival is unclamped either way, but a non-finite event can be marked out of bounds only when the comparison
  runs. Keep the internal distinction and apply SSC.D300 at output only. This corrects the explanation disputed in
  SSC.D305.
- **F120. Replacing every two-argument hypot with a plain root changed diagnostics in 84 of 1,071 corpus solves.**
  (Saved/scratch-fusion/summary.md and hypot-paths.json, upstream 206b78d, Windows x64 Node 24.6.0) The 60 hole-free and
  24 holed differences were detail or magnitude, up to 1.11e-16 in magnitude, with unchanged graphs. The 2,000 grid
  cases matched. Bits differed in 81 of 15,172 regions and 633 of 1,080 trees, without observed shape change. The
  baseline matched, and the one-ulp control changed topology. This global experiment includes caller-space and
  downstream code and cannot isolate unit 8 or 9.
- **F121. Several topics conflict with each other even where both merge cleanly against 25772b3.** (Pairwise git
  merge-tree previews on the listed draft commits) c02ad14 and 079dce2 overlap in edge_queries and registration. 8655727
  and c02ad14 overlap in the waiver and registration lists. eee858b and 7a746ab conflict in four oracle modules
  (data_sets, main, proof, upstream_modules). dc5744f and 156a37a conflict in geometry_environment,
  geometry_fusion_probe and registration. 4bc9334 and 8f0d78a conflict in lint_tidy and its tests. The 71932f8 and
  865f055 preview is textually clean but has the semantic hazard in SSC.D314.
- **F122. The arc manifest at 25772b3 has 4,706 distinct rows and no known red.** (git show 25772b3 and diff from
  20926c6 of tests/test_manifest.txt) The inherited 4,698 passed with none red belongs to 20926c6 alone (SSC.D291). The
  integrated arc adds eight headless demo cases for edge class, colours, style sheet and page background. Treat 4,706 as
  expected coverage, never as measured passes. Reconcile each unit against the manifest of the actual tree.
