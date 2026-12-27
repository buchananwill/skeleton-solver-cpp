---
title: "Standalone Solver: Session 4 Journal"
type: workflow
area: core
status: active
date: 2026-12-18
record_of: [standalone-solver-vision.md, standalone-solver-roadmap.md, standalone-solver-scope-decisions.md]
---

# Standalone Solver: Session 4 Journal

**Superseded as head by [session 5](standalone-solver-journal-05.md),** closed at session 5 begins on 2026-12-19 with
decision 208 and finding F101. Continues [session 3](standalone-solver-journal-03.md). Decisions continue at 166 and
findings at F77, cited project-wide as SSC.D166 and SSC.F77.

## Reading order for a fresh context

1. §2, §4 and §5 below, then §3 for the operational manual.
2. Earlier decisions and findings only where this journal cites them, each with `journal.py show <id>`. **Do not read
   any journal end to end**, this one included.

## 1. The arc's charter

Convert the UE C++ straight-skeleton package into a standalone, MIT-licensed C++20 library with a host-free demo (SSC.D1
to SSC.D4). The vision is standalone-solver-vision.md, the scope is standalone-solver-scope-decisions.md and the route
is standalone-solver-roadmap.md, all beside this journal.

## 2. State as at bootstrap

**Measured at the close of session 4, 2026-12-18, by verifiers' records the lead read (the lead re-ran nothing itself,
but for one `dev.py render` at the user's request).**
- **Branch:** feature/standalone-solver, nothing pushed or merged to main, no remote configured. The last verified code
  is f257ef5, node 6's branch with the whole arc branch in it (SSC.F101); the arc head adds that merge and notes.
- **Measured there:** `check` PASS; 4,541 passed, none red, on `windows_clang_sanitised`, `windows_msvc`,
  `windows_msvc_fma`, `linux_arm64_gcc` and `linux_gcc_fma`. `tooling` and `verify` PASS on node 4's head (SSC.F100).
  `linux_clang` last passed before node 6's C++ (SSC.F94). The other nine presets have never been built.
- **`dev.py render` on the arc head:** 93 cases drawn into build/render/index.html.
- **Merged this session:** all four fix areas of the first Opus audit, the reconfigure fix, nodes 4 (both slices), 5 and
  6 (all three units), and the specs of nodes 7, 9 and LLVM 22. Node 3 is complete.
- **Nothing is running.** Upstream is at the pin 206b78d9c5604c3f42eea67ad9ea30da7d26be00, unchanged.
- **Installed outside the repository:** LLVM 22.1.8 (SSC.F85), not yet used by any build.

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

- **166. Job (c2)'s revision at 862c8f6 is ruled: its rebuttals of shape F4, F8 and F10 and of safety F19 in part are
  upheld, shape F16 and F17 are ordered, and its four interpretations are confirmed.** (SSC.F73, SSC.D164)
  - F4: the spec roster names gate_checks.py "detectors". F8: source findings are unwaivable and need the file list,
    which a text rule is not given. F10: the copy also takes directories. Safety F19: its remainder is SSC.D164's
    follow-up commit.
  - F16 and F17 are one-line edits outside the reviser's roster, not faults of merit: the follow-up commit adds one
    shared `SMOKE` constant in lint_files.py and extracts the snake-case stem, with the required smoke check.
  - The follow-up closes ruled findings and gets no review of its own. One verifier run covers the revision, the merge
    and the follow-up, in the job's worktree with the arc branch merged in, and the next audit reads them.
- **167. All eleven unconfirmed findings of the first Opus audit are ruled; the confirmed findings of its four reports
  are accepted as reported.** (SSC.D165)
  - **Upheld:** operations F6 (bound the call after the kill, and kill the whole tree); operations F9 (hold every
    `FILEPATH` cache entry naming a `CMAKE_` tool to the roots, as well as the listed names); C++ F8 (`run_suite.cmake`
    gives its `execute_process` a timeout under CTest's); C++ F4 (an ARM64 flush case sets `FPCR.FIZ` where the bit
    reads back, so dropping `reads_subnormals` can fail a test); lint F22 (the raw-pointer boundary is `solver/include/`
    alone, and `solver/src` headers are not exempt); lint F25 (`skeleton-float-type` reads `float` and `long double`
    literals in `solver/`); lint F27 (a clang-tidy exit other than success or ordinary diagnostics is an unfinished
    analysis).
  - **C++ F3, upheld:** the library's public templates may not compare floating-point values under a host's flags.
    `strong_value`'s defaulted `operator==` is constrained to a `T` that is not floating-point, and library code
    compares such values through `.value`. The fix amends the spec that declares the type.
  - **C++ F1 and F2, not yet ruled:** they predict failures on `windows_msvc` and `windows_msvc_fma`, so a verifier
    builds those presets on the arc head first and the C++ fix works from the record.
  - **Declined:** lint F24. The verifier runs `tooling`, which holds the lint samples' proof, on every change to the
    lint family before it merges; running it inside `check` would add minutes to every implementer's loop.
  - **Operations F1, a spec rule:** the ARM64 presets name their emulator by absolute path, `/usr/bin/qemu-aarch64`.
    **F14:** verification decision 10 is amended to serial `verify` until the concurrency bound is measured (decision
    11).
- **168. The user, 2026-12-18: The regenerated numeric and boundary vectors may be committed under tests/oracle on
  fix/oracle-audit, at about these sizes: numeric 8,338,937 to 8,338,038 bytes, boundary 366,983 to 368,370 bytes.**
  (SSC.D113)
  - The figures are the oracle implementer's, unverified when the user agreed. A materially different result goes back
    to the user.
- **169. The oracle audit's F13 is ruled: the temporary swap in `noting` (boundary_probe.mjs) is a waived TSAFE.R20
  deviation, and the global `Math.min`/`Math.max` patch in numeric_observation.mjs is not waived.**
  - Boundary decision 56 needs upstream's `findLoopConflict` observed; the swap is synchronous, restored in `finally`
    and tested.
  - Each gather compiles its own numeric instance, so it can be given its own `Math`: the global need not change (the
    safety review of c9284b8, F1).
- **170. Until the concurrency bound is measured, the gate is serial as `verify` is (verification decision 10), which
  widens SSC.D167's F14 ruling.** The bound is one measurement and the gate is not built yet (unit 3), so nothing is
  slowed by it today.
- **171. Node 4's first-slice review is ruled: the one unconfirmed finding (safety F2) is upheld, so a corpus row holds
  each boundary's node and edge counts to its snapshot, not only the number of boundaries (headless-demo decision 29).**
  - The reviser also adds the demo's and the reader's names and targets to the source check on `solver/` (decision 4),
    now that job (c2) is in the branch.
- **172. The lint fix's review is ruled: both unconfirmed shape findings are upheld (F11, one angle-bracket walker in
  lint_scopes; F27, one named operator-symbol pattern), and lint decision 69's amendment stands (audit F20).**
  - A macro's `width* height` cannot be told from `Node* next` by text, and the parenthesised form passes.
- **173. The user, 2026-12-18: The project moves to LLVM 22, as a job at the tail of node 1's unit 2, whether or not a
  custom check needs it yet.** (amends foundation decision 43 when specced)
  - The user's reason: query-based checks should be addable the moment one is wanted, without a detour to upgrade the
    compiler then.
  - Placement: after the branches now in flight have merged, so no moving frontier is held back, and before unit 2
    closes with `verify all`, so the fifteen presets are certified once, on the new toolchain.
  - The lead's reading, told to the user: the whole pinned LLVM moves (compiler, clang-tidy, sanitiser runtimes), not
    lint alone. MSVC and GCC stay.
  - Still to settle in its spec: where 22 is installed (never C:/Program Files/LLVM, never the PATH clang), the WSL
    clang, whether clang-format moves with it, and whether any preset keeps Visual Studio's clang 19.
- **174. The user, 2026-12-18: The whole pinned LLVM moves to 22 (compiler, clang-tidy, sanitiser runtimes), MSVC and
  GCC unchanged, and the user permits downloading and installing it.** (confirms SSC.D173's reading)
  - Its spec is written now, by an Opus spec writer, so the job is ready when the branches in flight have merged.
- **175. The C++ fix's review is ruled, and the library change to `keeps_subnormals` is accepted: it reads the product's
  bits, accepting exactly what it did before.** (SSC.D167, F4)
  - **Safety F1 and F2, the latent hole of audit F6:** scope decision 29's promise of refusal stands and is not
    narrowed. Each library source that does floating-point arithmetic carries its own fusion probe. There is one such
    source today, so **node 5's first new library source brings the per-source probe**, and foundation decision 8 says
    so.
  - **Safety F3 (unconfirmed), upheld:** the MSVC set gains `/external:templates-`, so warnings raised by templates the
    library instantiates are still reported.
  - **Safety F4, the entry warnings decision 2 requires:** the MSVC set silences warnings from headers found through
    `INCLUDE` (`/external:env:INCLUDE`, `/external:W0`), because the Windows SDK's winioctl.h raises C4668 and the smoke
    must include windows.h. The library's own headers and sources keep the full set.
- **176. Node 4's merge starts three jobs in parallel: node 5's C++ (feature/numeric-foundation), node 6's second unit
  (feature/boundary-types) and the rest of node 4 (feature/demo-drawing).** (SSC.D158)
  - Node 7's spec writer is dispatched when node 5's first draft commits (SSC.D163).
- **177. Both rebuttals of the C++ revision are upheld: shape F3 (scope decision 30 withholds `==` for floating-point
  values, whatever CPS.R71 says) and shape F13 (CMake must read the manifest as judging.py does, audit C++ F7).**
  (SSC.D175)
  - Removing the framework's own `/external:W0` interface flag changes no target's effective warnings, so warnings
    decision 2 asks no entry for it.
- **178. A third pun-check exemption is allowed: `vector2` and `double` against `normalisation`, placed beside the
  public types' checks alone, so boundary decision 4's six conversion signatures stand as written.** (amends scope
  decision 68)
  - They fail the check only because `normalisation` is an aggregate whose first member is a `vector2`, so brace elision
    reaches it from a point or a number. The reverse directions do not compile, so a swapped call is still refused, and
    an unbraced argument of the wrong type does not convert.
  - The alternative, changing a public type node 4 declared to scope section 1, costs the settled surface to guard
    against a braced argument.
  - Told to the user, who may reverse it.
- **179. Node 7's spec writer is dispatched (docs/single-loop-spec), on node 5's first committed draft, 281d3f0.**
  (SSC.D163)
  - The draft was committed and not yet reported by its implementer; the spec writes against it and says where a change
    would move it.
- **180. The user, 2026-12-18: Install LLVM 22.1.8 and leave 23 aside for now.** (SSC.F82)
  - The lead's reading of the user's "Ok", told to the user: all three recommendations are agreed, so no preset keeps an
    older clang, the installs go to C:/Toolchains/llvm-22.1.8 and, as root, /usr/local/lib/llvm-22.1.8 in WSL, and
    22.1.8 is the pin.
  - The install runs now, as it stays off PATH and disturbs nothing in flight. The repository changes still wait for the
    branches in flight, and for the lead's approval of the spec.
- **181. `panel_view` declares `inset` before `top_left`, against the headless-demo roster's order, and the spec's text
  takes the same edit.** In the spec's order a `vector2` brace-initialises a `panel_view`, so `map_point`'s parameters
  fail the pun check decision 38 requires; every construction uses designated initialisers, so nothing else changes.
- **182. The user, 2026-12-18: The CLAUDE.md command-table change on feature/demo-drawing (3bfc45b) is approved:** the
  picture check on an unfiltered `test`, the picture comparison in `verify`, and the `render` operation (headless-demo
  decision 42).
- **183. Both unconfirmed findings on node 4's drawing are upheld:** the failed step's ground must not be hidden under
  the region fill (safety F7, headless-demo decision 21), and the even-odd region carries its SVG class like every other
  element (safety F9).
- **184. Node 6 unit two's answers are accepted: `skeleton_hole_count` is renamed `count_skeleton_holes` (CPS.R2), and
  shape F25 and F26 are upheld rebuttals.**
  - F25 is a skill edit, outside a delegate's reach. F26's `boundary_*` names are the spec roster's.
- **185. Node 5's review is ruled: shape F10 and F56 are upheld against the spec's own roster, the two projection
  functions are renamed for the roles upstream passes them, and the unlinted fusion_probe_definition.h stands.**
  - F10 (CPS.R74, by value) and F56 (CPS.R2, verb names) change declarations in numeric-foundation section 1, which
    takes the same edits. Changing them now costs less than after node 6's C++ or node 7 builds on them.
  - Upstream passes `project_to_perpendicular` and `project_from_perpendicular` a bisector or separation and a wall, not
    a clockwise and a widdershins operand, and names that say otherwise invite a swapped sign (SSC.F84).
  - **The test that a dropped fusion probe is caught (safety F3) goes to node 1's gate**, which holds the planted probes
    and the host-flag builds: one build per probed source with fusion allowed for that source alone, expecting the
    environment check to refuse.
- **186. The user, 2026-12-18: Between nodes 7 and 8 a holed solve refuses its first multi-ring step as
  `multi_ring_step_refused` (node 7 decision 4, option A); up to 3 MB of new oracle data may be committed for node 7
  (proof decision 6); and write access to the LLVM 22 Windows install is restricted to administrators and the user's
  account.** (SSC.F84, SSC.F85)
- **187. tests/probes/numeric_unity.cpp alone may use a pragma: lint's pragma refusal exempts that one file, and lint
  decision 52 takes the amendment.** Numeric decision 28's plant loosens with `#pragma GCC optimize("fp-contract=fast")`
  and was measured in that form; the flag form was not. The file is a planted probe that nothing in the library
  includes.
- **188. The user, 2026-12-18: The user has read node 7's core spec, single-loop-decisions.md (97bf4db), and finds it
  acceptable.** The events and proof components are not covered by this, and the lead's approval of the three, with the
  seven points waiting on it, is still to come.
- **189. The user, 2026-12-18: A decision spec's type roster has one code block per file, each headed by the file's
  path.** The user asked it of node 7's spec (applied at de9a099 on docs/single-loop-spec) and approved the line in the
  global planning-session skill, which the lead has edited.
- **190. The user, 2026-12-18: The user finds node 7's events spec, single-loop-events-decisions.md, acceptable.** The
  proof component is still with the user, and the lead's approval of the three follows it.
- **191. The user, 2026-12-18: Node 7's decision spec is approved: the user has read all three components and accepts
  them.** (SSC.D188, SSC.D190)
  - The lead's seven points are ruled as the writer recommended: parity counts the 357 holed cases apart as awaiting
    node 8 (reading SSC.D77); skeleton_svg drops the oracle reader for a small case-input parser; the loop helpers stay
    private; the clearance defect on sweep_ladder/ladder_10x_s4 gets an issue note, jittered-ring-clearance;
    prepared_boundary gains perceptual_floor in node 6's C++ stage; DIFF-21's four debug helpers wait for parity; the
    projection operands are renamed, as node 5's revision has done.
  - Node 5's revision renamed functions and operands after the spec was written (SSC.D185): the spec takes the new names
    before it merges.
- **192. The user, 2026-12-18: Node 6's C++ stage starts now on node 5's unmerged branch, and node 9's decision spec is
  written now.** (amends SSC.D102 for node 9, and boundary decision 65's wait for the start of unit three)
  - Node 6's C++ merges only after node 5 is merged and verified. A repair to node 5 may force rework in it.
  - Node 9 starts on oracle replay, over node 6's merged public types, and completes only once it runs on node 7.
- **193. The user, 2026-12-18: The LLVM 22 spec is reviewed by a delegate rather than waiting on the lead's own read.**
  A fresh Opus reviewer, not its writer, reports a verdict, and the lead approves or returns the spec on that report.
- **194. Node 5's safety F6 is an upheld rebuttal:** `find_first_crossing` needs no local bound, as boundary decision 14
  caps input at 2^20 vertices and a local bound could only answer "no crossing".
- **195. The user, 2026-12-18: All three open questions of the LLVM 22 spec (section 5) are approved as recommended:**
  no preset keeps an older clang; the install locations and privileges stand as section 1 has them; and 22 stands
  although 23.1.8 is current. (confirms SSC.D180)
  - Since the spec was written the Windows install's write access has been restricted to administrators and the user's
    account (SSC.D186), so section 5's account of who can write it is out of date.
- **196. Verifiers run one at a time from here.** Several at once have cut suites off at their time limit and doubled
  `tooling`'s duration, and the concurrency bound is unmeasured (verification decision 11).
- **197. Node 6's C++ review is ruled: `canonicalise_for_solve` refuses input above `max_input_vertices` as the other
  boundary paths do (safety F1 and F2), and the unconfirmed shape F59 is upheld.**
  - Boundary decision 45 announces three front checks and names two: the size refusal of decision 14 is the third, and
    the decision is amended to say so. Past INT_MAX vertices the pins index out of bounds.
  - F59: `edges` in loop_relations has no reader, so it goes, and the spec's roster with it.
- **198. The LLVM 22 spec is approved with the named edits of its delegate review (F1 to F19), and takes status approved
  once they are applied.** (SSC.D193)
  - The review measured on the installed toolchain that clang-format 22 changes none of 125 files and clang-tidy 22
    finds nothing on 120, and that as written the spec would fail all eight clang presets on one diagnostic's wording
    (F1).
  - The CLAUDE.md wording its decision 51 changes is the user's (SSC.D118) and is not yet approved.
- **199. The user, 2026-12-18: The LLVM 22 job may make its three CLAUDE.md changes, and node 9's viewer solves on a
  worker thread from the start, with the old skeleton dimmed while a new one is solving.**
  - CLAUDE.md: the pinned LLVM 22.1.8's clang-format and clang-tidy replace Visual Studio 2022's; `verify all`'s list
    gains "or a toolchain pin"; the WSL line says its clang is the pinned install.
  - The design put to the user: one std::jthread, a one-slot request box where the newest input wins, a one-slot result
    box polled each frame, a generation number on each, in the demo's library half. No mid-solve cancel, which would
    change solver/'s API; no coroutines.
  - Node 9's eleven questions are still with the user.
- **200. The LLVM 22 job's two one-off proofs (its decisions 28 and 47) may be run by a delegate's scratch script, as
  dev.py has no operation for them.** The record goes where the spec names it.
  - The job starts once fix/reconfigure-refusal and feature/demo-drawing have merged, as the spec's decision 48 has it;
    it does not wait for node 6.
- **201. The user, 2026-12-18: The viewer's starting input is the L scaled to screen-pixel units: (0,0), (0,800),
  (400,800), (400,400), (800,400), (800,0).** The user's reason: 8 units is far too small for a default starting screen.
  It amends node 9's proposed spec.
- **202. The user, 2026-12-18: The viewer has zoom, a "show unit size" control (one unit to one screen point) and a "fit
  shape" control, and the upstream demo and dashboard UI is mined for its day-one features.**
  - The lead's reading, told to the user: it opens at unit size, centred, with a window large enough for the 800-unit L.
  - The spec is amended once, with the upstream comparison
    (Saved/Reviews/docs-interactive-demo-spec/upstream-features.md).
  - **AMENDED by the user, 2026-12-18:** Upstream's UI is a check that nothing obvious and high-value is neglected on
    day one, not a feature list to match.
- **203. The user, 2026-12-18: Node 9's spec takes the four additions of the upstream comparison (a readable canvas, a
  visible step bar, one id numbering, insert on the edge), opens at unit size where the shape fits and fits the shape
  otherwise, and dims to 0.6.** (SSC.D202)
- **204. The user, 2026-12-18: All thirteen recommendations of node 9's spec (interactive-demo-decisions.md section 5)
  are accepted.** (SSC.F91, SSC.F96)
  - Among them: SDL 3.4.22 and Dear ImGui 1.93.1 as standing downloads by hash; node 4's spec and node 7's approved
    proof spec are amended to share the edge classification and input parser; scope section 1 is amended for the
    viewer's link to the oracle reader; the merge gate builds the viewer as a sixteenth preset and takes a
    ThreadSanitizer row for the worker's tests; the L opens as not solved until node 7.
  - The spec's approval is still to come.
- **205. The user, 2026-12-18: All five of node 9's interactive demo specs are approved: the main spec and its viewer,
  exit, worker and canvas components.** (SSC.D204)
  - The canvas component was still being written when the user said so; the lead told the user.
- **206. The user, 2026-12-18: A hole must land inside the shape, and adding one is by the pointer: the add-hole button
  arms a placement and the next click places it.**
  - The user's words: adding a hole will always be awkward without the pointer, and it does need to land inside the
    shape.
  - The lead's reading, told to the user: the same inside rule applies to H; outside, nothing is added and an armed
    placement stays armed. Interactive demo viewer decisions 36 and 37.
- **207. The user, 2026-12-18: Session 4 wraps once node 6 and node 4 have merged, and the next session picks up from
  there.** Only the verifications and any repairs those two merges need are dispatched; the node 7 data job, the
  question 4 spec edit, LLVM 22 and the rest wait for session 5.
- **208. The user, 2026-12-18: Verification is narrowed up to each node's gate.** (amends verification decision 4)
  - A repair loop builds the sanitised Windows preset alone; a unit closes on `verify`'s three presets and no more;
    `tooling` and `oracle check` run only when the scripts, the oracle tools or the test data change; the node's `gate`
    runs everything.
  - A change to a numeric primitive no longer calls for `verify all`. The guard, the environment check, a flag or a
    preset still do.
  - The user's reason: the builds should not diverge much, and fixes found later should be small.
  - CLAUDE.md's command table still lists a numeric primitive among the `verify all` triggers: that line is the user's
    to approve, and the LLVM 22 job edits the same row.
  - **AMENDED by decision SSC.D617:** A node closes on a Linux sweep, and the gate guards main alone.

## Findings

- **F77. Neither MSVC preset can configure: `dev.py` refuses CMake's own placeholder,
  `relative path in the cache: CMAKE_RANLIB is :`, so `windows_msvc` and `windows_msvc_fma` are INCOMPLETE before
  anything compiles.** (a cpp-verifier's record msvc-presets-verify-1.md on 2f76d74, 2026-12-18; the lead read its
  report)
  - The audit's C++ F1 and F2 are therefore still untested (SSC.D167). The defect is in the cache check of the
    operations, beside operations F1, and goes to that fix.
- **F78. Job (c2) with its required-smoke follow-up is green: `check` PASS with findings 0 and the two waivers,
  `tooling` PASS with 345 tests; feature/source-checks is merged into the arc branch.** (a cpp-verifier's record
  unit-2c2-verify-1.md on a9d94e2, 2026-12-18; the lead read its report) (SSC.D166)
  - Left for the next audit: the rule that the smoke includes every library source now exists twice, in
    tests/CMakeLists.txt's configure check and in `smoke_findings`, and they differ on two sources of one basename, a
    path-qualified include and an include in a comment (the follow-up's implementer).
- **F79. The operations fix is green, `linux_arm64_gcc` builds and passes for the first time (26 passed, none red), and
  the audit's C++ F1 is borne out on both MSVC presets.** (a cpp-verifier's record fix-operations-audit/verify-1.md on
  e45c011, 2026-12-18; the lead read its report)
  - `check` PASS, `tooling` PASS with 360 tests, `windows_clang_sanitised` 26 passed, none red.
  - `windows_msvc` and `windows_msvc_fma` now configure and fail to build the smoke: C2220 with C4668 in the Windows
    SDK's winioctl.h. C++ F1 is upheld. C++ F2 (the `fp_contract` pop) is still untested, as nothing ran.
- **F80. The oracle audit fix is green and merged: `oracle export` and `oracle check` pass 124 of 124, and the
  regenerated vectors are the sizes the user agreed (numeric 8,338,038 bytes, boundary 368,370), in 31 files.** (a
  verifier's record fix-oracle-audit/verify-3.md on d26c73a, 2026-12-18; the lead read its report) (SSC.D168)
  - `tooling` passed with 345 tests on this branch before the last two repairs (verify-1.md). The arc head after this
    session's merges is a tree no verifier has seen, and gets one run when the other branches are in.
- **F81. Node 4's first slice, the public headers and the oracle reader, is green on its first build and is merged:
  1,193 passed, none red, on `windows_clang_sanitised` and `linux_arm64_gcc`; `check` PASS; `tooling` PASS with 361
  tests.** (a cpp-verifier's record feature-demo-headers/verify-1.md on 82852a7, 2026-12-18; the lead read its report)
  - The reader's suite has 1,167 tests and takes 45 s of the 300 s limit on the sanitised preset.
  - Nodes 5 and 6 may start their C++ (SSC.D158), as may node 4's drawing slice.
- **F82. The LLVM 22 spec is committed as proposed at 658777e on docs/llvm-22-toolchain: release 22.1.8, installed off
  PATH at C:/Toolchains/llvm-22.1.8 and in WSL at /usr/local/lib/llvm-22.1.8, with clang-format moving too.** (the LLVM
  22 spec writer's report, 2026-12-18; the lead read the report, not the spec)
  - Custom checks are still experimental and need `--experimental-custom-checks`.
  - Nothing was installed or run, so whether the build, lint and tests pass on 22 is unmeasured.
  - Three questions wait on the user: whether any preset keeps an older clang, the locations and privileges, and whether
    22 stands now that 23.1.8 is current.
- **F83. The lint audit fix is green on a head that holds the whole arc branch, and is merged: `check` PASS, `tooling`
  PASS with 388 tests, `windows_clang_sanitised` 1,193 passed with none red, `oracle check` 124 of 124.** (a
  cpp-verifier's record fix-lint-audit/verify-2.md on 2b479ed, 2026-12-18; the lead read its report)
  - This is also the merged-head record for node 3's audit fixes (SSC.F80).
  - `tooling` took 803 s against 394 to 431 s earlier in the day, with other jobs running; it is unexplained and worth
    timing alone.
- **F84. Node 7's spec is committed as proposed at 97bf4db on docs/single-loop-spec, as one node spec and two
  components: single-loop-decisions.md, -events- and -proof-.** (the node 7 spec writer's report, 2026-12-18; the lead
  read the report, not the spec)
  - Two questions wait on the user: what a holed solve returns between nodes 7 and 8 (node 7 decision 4), and about 2 MB
    of new oracle data (proof decision 6).
  - Seven points wait on the lead, ruled when the spec is read for approval. One bears on node 5's open revision: its
    two projection functions name their operands clockwise and widdershins where upstream passes a bisector or
    separation and a wall.
- **F85. LLVM 22.1.8 is installed off PATH at C:/Toolchains/llvm-22.1.8 (4.1 GB) and in WSL Ubuntu at
  /usr/local/lib/llvm-22.1.8 (12.1 GB), checksums and signatures verified, every tool reporting 22.1.8.** (the LLVM
  install delegate's report, 2026-12-18; the lead read the report) (SSC.D180)
  - **Any authenticated account on this machine can modify the Windows install** (inherited from the drive root), which
    the spec understates. Tightening it is the user's decision.
  - The default WSL distribution here is docker-desktop, so hand-typed WSL commands must name Ubuntu.
- **F86. Node 6's second unit, the boundary public types and reader, is green on its first build and is merged: 1,576
  passed, none red, on `windows_clang_sanitised` and `linux_arm64_gcc`; `check` PASS.** (a cpp-verifier's record
  feature-boundary-types/verify-1.md on e001d25, 2026-12-18; the lead read its report)
  - Its `tooling` was not run on the branch: it changes no script.
  - Node 6's third unit, the C++ stage, waits on node 5's primitives.
- **F87. The C++ audit fix is green: 1,195 passed, none red, on `windows_clang_sanitised`, `windows_msvc`,
  `windows_msvc_fma`, `linux_arm64_gcc` and `linux_gcc_fma`; `check` PASS; `tooling` PASS with 388 tests.** (a
  cpp-verifier's record fix-cpp-audit/verify-1.md on a9f507a, 2026-12-18; the lead read its report)
  - **The audit's C++ F2 is disproved:** the smoke passes on `windows_msvc_fma`, the preset where its fusion proof has
    power, so the guard needs no change.
  - Both MSVC presets and `linux_gcc_fma` pass for the first time, so five of the fifteen presets have now passed.
  - The tree did not hold node 6's second unit, merged after it: the combined head is verified before the merge.
- **F88. Implementers have run `tooling` themselves three times this session, against their definition:** (the node 4
  drawing reviser's report, 2026-12-18) job (c2)'s follow-up, the C++ reviser (stopped before a result) and the drawing
  reviser. None counted as a record; each tree was or will be verified.
  - The definition is where the line belongs if it keeps happening, and editing it needs the user's approval (SSC.D118).
- **F89. A second configure of an existing build directory writes a preset's cache values verbatim over CMake's resolved
  ones, so a bare compiler name (`cl`, `g++`, `clang++`, the cross g++) is refused from then on; e0998d6 on
  fix/reconfigure-refusal makes the four names absolute, unverified.** (the reconfigure fix's implementer report,
  2026-12-18; unbuilt)
  - A directory already holding a bare name stays refused until deleted.
  - **A gap for unit 3 or an issue note:** `check_cache` reads only CMakeCache.txt, while the compiler CMake actually
    uses is recorded in CMakeFiles/<version>/CMakeCXXCompiler.cmake, which the reach check never reads.
- **F90. The C++ audit fix with node 6's units one and two is green from clean build directories and is merged: 1,578
  passed, none red, on `windows_clang_sanitised`, `windows_msvc`, `windows_msvc_fma`, `linux_arm64_gcc` and
  `linux_gcc_fma`, `check` PASS.** (a cpp-verifier's record fix-cpp-audit/verify-3.md on 617c92b, 2026-12-18; the lead
  read its report) (SSC.F87)
  - A second `windows_msvc` run on the same directory was refused, `CMAKE_CXX_COMPILER is cl`, which confirms SSC.F89's
    diagnosis.
  - With all four audit areas merged, the block of SSC.D165 on node 3's completion is cleared.
- **F91. Node 9's spec is committed as proposed at c97feca on docs/interactive-demo-spec, in three documents, with
  eleven questions for the user (interactive-demo-decisions.md section 5).** (the node 9 spec writer's report,
  2026-12-18; the lead read the report, not the spec)
  - It uses SDL 3.4.22 (zlib) and Dear ImGui 1.93.1 (MIT), fetched by pinned SHA-256; nothing was configured or built.
  - Its question 4 amends node 4's spec and node 7's approved proof spec, and is best ruled before node 7's demo or
    comparison code is written.
  - The core index on the arc branch still names journal 2 as the head.
- **F92. The drawing passes `check`, `tooling` and `windows_clang_sanitised` (2,676 passed, none red), and on
  `linux_arm64_gcc` the oracle_reader and headless_demo suites were cut off at the 270 s suite limit with no result.**
  (a cpp-verifier's record feature-demo-drawing/verify-1.md on 02b657f, 2026-12-18; the lead read its report)
  - The headless_demo suite takes 221 s on the sanitised Windows preset.
  - Other verifiers were building at the same time, which is the likely cause for oracle_reader; neither figure is a
    measurement until the preset is run alone.
- **F93. Node 5's numeric primitives are green on their first build and are merged: 1,795 passed, none red, on
  `windows_clang_sanitised`, `windows_msvc`, `windows_msvc_fma`, `linux_arm64_gcc` and `linux_gcc_fma`; `check` and
  `tooling` PASS.** (a cpp-verifier's record feature-numeric-foundation/verify-1.md on 38e3798, 2026-12-18; the lead
  read its report)
  - Each primitive matches upstream's vectors bit for bit on those five presets. Ten presets are still unbuilt (node 5's
    exit asks every supported platform).
- **F94. The reconfigure fix holds on four presets run twice each, all 1,578 passed, and `linux_clang` passes for the
  first time; `tooling` fails on the fix's own new test, which iterates a string `inherits` by character.** (a
  cpp-verifier's record fix-reconfigure/verify-1.md on 832c420, 2026-12-18; the lead read its report)
  - Six of the fifteen presets have now passed: the three Windows ones run so far, `linux_gcc_fma`, `linux_clang` and
    `linux_arm64_gcc`.
  - `tooling` took 1,336 s with another verifier running, against about 400 s earlier in the day.
- **F95. Alone on the machine, the drawing passes `linux_arm64_gcc`, 2,676 passed and none red: oracle_reader takes 44 s
  and headless_demo 66 s, so the earlier cut-offs at 270 s came from verifiers running at once.** (a cpp-verifier's
  record feature-demo-drawing/verify-2.md on 02b657f, 2026-12-18; the lead read its report) (SSC.F92, SSC.D196)
  - A reused build directory was refused first by the second-configure defect (SSC.F89).
- **F96. A new thread may not inherit its creator's floating-point rounding mode: it did in WSL x64 and did not on
  Windows, which started round-to-nearest.** (the node 9 spec editor's report, 2026-12-18; its probe is Python on
  C-runtime threads, rounding mode only)
  - Untested with std::jthread, flush-to-zero or ARM64. Any host that solves on its own thread is affected, so it bears
    on the library's documentation as well as the viewer's worker.
  - Node 9's spec is amended at 426b0b9 (worker thread, the scaled L), now with a fourth component and two new
    questions, 12 and 13.
- **F97. The reconfigure fix is green and merged: `check` and `tooling` PASS, and `windows_msvc` passes twice on one
  build directory, 1,795 passed with none red.** (a cpp-verifier's record fix-reconfigure/verify-2.md on 76d32a3,
  2026-12-18; the lead read its report) (SSC.F89)
  - `tooling` took 824 s alone, against about 400 s before the lint audit fix and the numeric work; part of its growth
    is the tests added, and it has not been profiled.
- **F98. Node 6's review added one oracle record, tests/oracle/boundary/extent/holed_without_a_conflict.boundary (402
  bytes), and its index line, committed on feature/boundary-stage and told to the user before merging.** (node 6's
  reviser report, 2026-12-18; the lead measured the file) (SSC.D113)
  - Its spec line budget is spent: boundary-decisions.md is at 500 lines.
  - `get_next_index` moved to ring.h and takes a `ring_size`, so numeric-foundation-decisions.md shows its old
    declaration until the merge, when it takes the edit.
- **F99. Node 6's first build fails at link on the sanitised Windows preset: `check_corpus_case` is defined in both
  tests/oracle_reader_tests.cpp and tests/boundary_corpus_tests.cpp.** (a cpp-verifier's record
  feature-boundary-stage/verify-1.md on 89db5e6, 2026-12-18; the lead read its report) `check`, `tooling` (389 tests)
  and `oracle check` pass; no C++ test ran and no other preset was tried.
- **F100. Node 4's drawing and command are green and merged: 2,895 passed, none red, on `windows_msvc`,
  `windows_msvc_fma`, `windows_clang_sanitised`, `linux_arm64_gcc` and `linux_gcc_fma`; `check`, `tooling` and `verify`
  PASS, with the pictures byte-identical across `verify`'s presets.** (a cpp-verifier's record
  feature-demo-drawing/verify-3.md on a26142b, 2026-12-18; the lead read its report)
  - The verifier overwrote two logs that verify-1.md cites (log-1-check.txt and log-2-tooling.txt).
- **F101. Node 6's C++ stage is green and merged: 4,541 passed, none red, on `windows_clang_sanitised`, `windows_msvc`,
  `windows_msvc_fma`, `linux_arm64_gcc` and `linux_gcc_fma`; `check` PASS.** (a cpp-verifier's record
  feature-boundary-stage/verify-2.md on f257ef5, 2026-12-18; the lead read its report)
  - Its `tooling` and `oracle check` passed on the branch before the last merge (verify-1.md), and nothing they cover
    changed since.
  - On the sanitised preset skeleton.boundary takes 35 s and skeleton.headless_demo 122 s of the 270 s suite limit.
