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
- **214. The user, 2026-12-19: The second Opus audit runs now, in parallel with nodes 7 and 9 and the LLVM 22 job, over
  1d1f2ee..c650acc, at the user's word, 2026-12-19.**
  - It is the Opus `cpp-safety-correctness-reviewer` with the three-part mandate (interplay across units, the specs' own
    claims, vacuous tests), and it reads nothing outside the range but the specs and the upstream pin.
  - Findings ruled in SSC.D165 and SSC.D167 are settled and not to be raised again.
  - Whatever merges after c650acc gets a short follow-up audit before the merge to main; the merge gate cites the audit
    covering the head being merged.
  - The track is: LLVM 22 merged, unit 2's close on all fifteen presets, unit 3's gate, which completes nodes 1, 4, 5
    and 6, with node 9's gate rows added as it lands them.
- **215. The user, 2026-12-19: Two further jobs are dispatched, 2026-12-19, at the user's word: node 10's spec, and the
  split of node 7's solver into units.**
  - Node 10's spec is an Opus spec-writer job on docs/offsets-faces-spec (worktree Saved/worktrees/node10-spec, from
    c650acc). It returns a proposed spec with its questions for the user to rule; nothing is written to code from it
    before approval.
  - Node 7's solver split is an Opus read-only design job, written to
    Saved/Reviews/feature-standalone-solver/node7-solver-units.md. The lead shows the user the split before any solver
    unit is dispatched. Node 8's spec is held until node 7's design has settled in code.
  - The `jittered-ring-clearance` issue note rides with the first node 7 solver unit that needs it.
- **216. Node 9's `demo/document` and `demo/replay` draft is in review at c91293d (b1da201..c91293d,
  feature/demo-document); the lead rules its one structural interpretation.**
  - The draft is unbuilt, with `check: PASS` on a clean commit. Both reviewers are dispatched on it in parallel; the
    Sonnet safety reviewer is asked to test interpretations 2, 4, 5, 7 and 8 against the specs and the reader.
  - **`demo/source/` is deleted whole and node 7's move recreates it, as the implementer did,** because a `source.h`
    declaring `read_scene` with no definition is the placeholder that exit 18 forbids.
  - The one out-of-mandate edit, `Scripts/lint_tidy.py`'s include list, is accepted for the draft, and it calls for
    `tooling` at this unit's close, since it changes a script.
- **217. The second Opus audit (range 1d1f2ee..c650acc, report
  Saved/Reviews/feature-standalone-solver/audit-2-safety.md) is ruled: F2 to F7 are upheld and go to one fix branch, and
  F1 goes to the user.**
  - The audit found no divergence from upstream in nodes 5's primitives, node 6's boundary stage or node 4's drawing;
    its seven findings are about spec claims, test coverage and cost at the size bound.
  - **Upheld, unconfirmed ones included:** F3 (the `std::bit_cast` comment and `number_semantics.cpp` contradict each
    other, so one is wrong), F5 (the render test never checks the result graph's nodes inside the panel) and F6 (the
    exporter's branch proof ignores a `Math.min` or `Math.max` whose every call tied). Each cites lines that make its
    claim checkable, and none repeats SSC.D165 or SSC.D167.
  - **F2** (numeric decision 38 and boundary decision 63 still demand `verify all`, against SSC.D208's narrowing),
    **F4** (a stale comment and issue note: `canonicalise_for_solve` now runs the environment check) and **F7**
    (boundary §1's roster omits about a dozen shared helpers) are accepted as reported.
  - **F1 is the user's ruling, not the lead's:** DIFF-05's 2^20-vertex bound lets an input that passes the size check
    run for hours in `canonicalise_polygon` and `find_loop_conflict`'s contact search, and upstream has the same cost.
    Lowering the bound moves a boundary the spec calls a difference from upstream.
  - The fixes go to a fresh implementer on fix/audit-2 (worktree Saved/worktrees/fix-audit2, from c650acc), through the
    normal review loop before any merge to main. The audit's range closes at c650acc, so work after it needs its own
    audit before the merge (SSC.D214).
- **218. The user, 2026-12-19: F1 of the second audit is ruled by the user, 2026-12-19: the 2^20-vertex bound stays as
  it is, with no lower bound and no failing test.**
  - The user's reason: 2^20 is already higher than nearly any practically useful input, so the quadratic cost at the
    bound is not a practical risk.
  - The cost is documented, not removed: node 17's API documentation and the host guide say that an input at the size
    bound can run for hours in `canonicalise_polygon` and in `find_loop_conflict`'s contact search, as upstream's does.
    SSC.D217 is amended by this ruling.
- **219. The LLVM 22 draft is in review at 0aa625b (feature/llvm-22, on b1da201), unbuilt, `check: PASS` on a clean
  commit; both reviewers are dispatched.**
  - The draft carries SSC.D199's three CLAUDE.md edits and leaves the `verify all` row's "numeric primitive" wording to
    the user (SSC.D208).
  - **The `tests/refused_change.cpp` rewrite stays for review** (two row helpers, rows unchanged) against the
    alternative of a waiver, to clear the 22-only StackAddressEscape false positive of decision 44; the style reviewer
    is asked to weigh the two.
  - Measurement delegates for decisions 28 and 47, the sample re-proof of decision 35 and the build of the rewrite wait
    for the verifier, which runs after review and one at a time (SSC.D196).
- **220. Node 9's document unit, safety review cycle 1, is in (5 findings, 1 unconfirmed): F5 is upheld, and the lead
  waits for the style report to send both to a fresh implementer together.**
  - **F5 upheld:** a row set runs the reader and the demo's parser on the same faulty texts and compares fault and line,
    since the spec has the demo refuse by line what the reader refuses (interactive-demo decision 28); the
    `outcome`-without-`end` difference the reviewer traced is by design and stays a named exception row.
  - F1 (saving truncates the existing file in place), F2 (the shared temp directory per row), F3 (outcome-comparison
    rows that change no compared field), F4 (no row pins fault precedence) are accepted as reported.
  - The implementer's interpretations 2, 4 and 7 and the 1,230 manifest lines are cleared by the reviewer;
    interpretations 5 and 8 became F1 and F2.
- **221. The user, 2026-12-19: A UI that accepts an input is to warn, before solving, when the quadratic search predicts
  a long solve, 2026-12-19 (the user's steer on SSC.D218).**
  - The bound stays at 2^20 (SSC.D218), and the warning is the host's duty: the library refuses nothing new and changes
    no bit.
  - **The threshold is not set yet, and no figure is invented:** a measurement delegate times `canonicalise_polygon` and
    `find_loop_conflict`'s contact search over a ladder of input sizes on the reference machines, and the table that
    results gives the demo's threshold and node 17's documentation its numbers.
  - The demo's warning is node 9's (the viewer and the edited input), states the estimate as a time on the machine it
    runs on, and never blocks the solve.
  - Whether the library also offers an estimate function is open: it would add public API to `solver/`, which needs its
    own spec and a changelog line, so it waits for the measurement.
- **222. Node 9's document unit, cycle 1, is ruled: both reports (safety 5 findings, shape 35) go to one fresh
  implementer on feature/demo-document; shape F26 is not consolidated.**
  - **F26 declined as a consolidation, upheld as a guard:** `demo/document` links `skeleton_solver::core` alone, so the
    shortest-text writer cannot live in the reader's library; the copy names its twin, and a test asserts the two give
    identical text over a ladder of values.
  - Shape F1 and F2 (two definitions each of `refused_row`, `make_refused_rows`, `check_refused` and
    `check_malformed_file`) would break the link of `skeleton_solver_tests`; they are accepted as reported.
  - **Shape F19** (`Scripts/lint_tidy.py`'s include list repeats CMake's) is fixed by one derivation that needs no edit
    per new demo target, and the implementer stops with a question if none is reachable without a spec change. The edit
    calls for `tooling` at this unit's close.
  - The revision goes to a fresh implementer, as the last one ended long ago (cache lapsed).
- **223. The audit-2 fix draft is in review at 78b9782 (fix/audit-2, c650acc..78b9782), unbuilt, `check: PASS` on a
  clean commit; both reviewers are dispatched.**
  - F3's fix is that the code follows the spec: numeric decisions 11 and 27 allow `std::bit_cast`, decision 22 measured
    template escape only for floating-point operations inside a template (SSC.F51), so `fp_environment.cpp`'s probe now
    uses `std::bit_cast` and the memcpy comment is gone. The safety reviewer is asked to test that claim, as the probe
    is the guard.
  - **Because the draft changes the environment check, the unit closes on `verify all` (fifteen presets), not on
    `verify`'s three** (SSC.D208 keeps the guard and the environment check in that list). `oracle check` is called for
    as well, as tools/oracle changed; `tooling` is not (no script changed).
  - F4 deleted its issue note, as the notes protocol gives an issue only `open` and a fix deletes it. If `oracle check`
    fails with "never gave its first/second operand", that is F6's new proof working and comes back to the lead for a
    ruling.
- **224. LLVM 22's safety review, cycle 1, is in (7 findings, 3 unconfirmed): F4, F5 and F6 are upheld, and the revision
  waits for the style report so both go to one fresh implementer.**
  - **F4 upheld:** a `clang-tidy-config` error is refused wherever that name stands in the bracketed check list, since
    decision 41 says "holds a clang-tidy-config error" with no position, and a test covers the comma form.
  - **F5 upheld:** a cache record with no compiler line, or an empty one, is a problem the check reports, never a record
    it skips, because a skipped record hides a stale cache whenever another record yields a value.
  - **F6 upheld:** the `refused_change.cpp` rewrite is shown to clear the finding by `dev.py lint` on it and on
    tests/fp_environment_tests.cpp (where the reviewer reads the report at line 43), the lint result recorded in the
    revision's report; if the finding persists the alternative is a waiver (SSC.D173).
  - F1, F2, F3 and F7 are accepted as reported.
- **225. LLVM 22, cycle 1, is ruled: the safety report (7) and the shape report (27, none unconfirmed) go to one fresh
  implementer on feature/llvm-22.**
  - All shape findings are accepted as reported. The Linux clang check repeating the Windows one step for step, the
    pinned `bin/clang++` path built in three places and "inside another LLVM" tested two ways make one mechanism the
    revision's aim.
  - **Shape F2 ruled:** the cache and pin checks may leave `builds.py`, and `Session` and `run_wsl` may move to a lower
    module with them, since the right shape matters more than a pure move.
  - **Shape F11 adjudicated (the spec's decision 26 disagrees with itself):** the property that matters is one copy of
    the sanitiser DLL per output directory, so the deploy function is idempotent per directory and each executable keeps
    its own call, which `SanitizerRuntimeTest` polices. Decision 26's text is amended in place to say so.
  - The revision goes to a fresh implementer (the first ended long ago).
- **226. The audit-2 fix draft's safety review is in (4 findings, 2 unconfirmed): F2 and F4 are upheld, and the revision
  waits for the style report.**
  - **The reviewer cleared the guard change:** `std::bit_cast<std::uint64_t>(double) != 0` is a pure bit copy with an
    integer compare, so it matches the memcpy it replaced on every preset and optimisation level, and holds no
    floating-point operation (numeric decisions 11, 22 and 27). F4 and F5 of the audit are closed as fixed.
  - **F2 upheld:** decision 32 of the node 7 proof spec still closes each unit on `verify all` for pinned bits, which
    SSC.D208 removed; it is amended in place to the narrowed form like numeric 38 and boundary 63.
  - **F4 upheld:** the boundary roster declares numeric's `loop_crossing` and `find_first_crossing` a second time and
    leaves their edge-index aliases undeclared; the roster names each shared helper once, under the header that declares
    it, with its aliases.
  - F1 (no test covers F6's `tied` recording) and F3 (boundary §1 omits the `divided_weights` alias) are accepted as
    reported.
- **227. The audit-2 fixes, cycle 1, are ruled: safety (4) and style (10, one unconfirmed) go to one fresh implementer
  on fix/audit-2; the boundary roster is ruled lean.**
  - **Boundary roster (amends SSC.D226's F4 remedy):** the audit's F7 found the roster's claim ("every private
    declaration more than one file calls") and content out of step; the style review found the fix, copying built
    headers declaration for declaration, repeats what the headers hold and goes stale as the amendments of numeric 38
    and boundary 63 did. **The claim is changed to "names every private header more than one file includes, and the
    header is the declaration":** built headers are named by path with no copy, and only a declaration in an unbuilt
    file stays written out. Both findings close.
  - **Style F7 declined:** the private refused-change rows test the probe at unit level and the public `diff_06.*` rows
    test the entry points, two levels the test policy needs; the private rows' comment says which they prove.
  - Amendments 38 and 63 point to verification decisions 2 to 5 and use the single marker "(amended by SSC.Dnnn)",
    dropping the crossed-out "Was:" text no other spec uses; a Node test covers F6's `tied` recording.
- **228. Node 7's solver is split into 20 units plus 3 proof units
  (Saved/Reviews/feature-standalone-solver/node7-solver-units.md), and the lead rules its questions that are his; no
  unit is dispatched until the user has seen the split.**
  - **Q1 (verify tier):** joining a fusion probe is not a change of the environment check, so a unit closes on
    `verify`'s three presets (SSC.D208); proof 32 is amended to say so, as for numeric 38.
  - **Q3, Q5, Q7, Q8, Q9, Q11, Q12 ruled:** one stage-test rows file per feature (not one `solve_stages_tests.cpp`); the
    three link structs move out of `wavefront_links.h` so it holds functions only; the unit that creates a stage row
    fixes its name, and the data's unreached-block list cites rows by those feature names, the gate checking each cited
    row exists; `solve_index` is unit 21's; corpus rows may land before the data, family rows wait for it; parity goes
    into `test` and `verify` before the gate exists; the caller's unit writes the full failure row.
  - **Q6:** units 22 and 23 wait on `demo/document` (it makes `find_outcome_differences`), and proof 34's wait table
    says so.
  - **Q2 and Q4 (probes for compare-only sources, and the pun checks of `find_orbit` and `step_observer`) and Q10 (two
    units sharing `terminal_cases` and `layer_links`):** the lead answers them from the specs before the first brief;
    none blocks units 1 and 2.
  - **The lead recommends the five merges (3+4, 8+9, 11+12, 13+14, 16+17), about 15 units,** since each unit costs a
    review cycle and one serial verify: the user decides.
  - **AMENDED by decision SSC.D233:** Q9's corpus rows wait on the solver, the notes naming their rows and node 9's
    demo/document parser (Q6), not on the solver alone; the spec edit e4329ff is right and the lead's brief was loose.
- **229. Node 10's spec is drafted and unmerged: a5f8919 on docs/offsets-faces-spec (Saved/worktrees/node10-spec),
  status proposed, two files (offsets-faces-decisions.md with 50 decisions and 6 questions,
  offsets-faces-proof-decisions.md with 14 decisions and 2 questions); it goes to the user for its eight questions
  before it merges or anything is built from it.**
  - The layer reads only `graph` and `complete` from a result, so it can be built and tested on the oracle's recorded
    graphs before node 7's solver exists.
  - **Its atan2 question touches SSC.F34 (node 10's atan2 source and licence were unexamined):** the writer believes V8
    uses fdlibm's `atan2` and did not verify it, so the lead puts the source and its notice to a read-only check before
    the user rules question 1.
  - The new public target `skeleton_solver_geometry` and the DIFF-06 and DIFF-69 changes amend scope and foundation
    text, which the spec's questions put to the user.
- **230. The audit-2 fix revision (4dc9dd2, fix/audit-2) is accepted for build, and a verifier runs the filtered loop on
  it; its close on `verify all` is taken together with unit 2's close after LLVM 22 merges.**
  - Every cycle-1 finding of both reviews is answered fixed or declined as ruled (SSC.D227). The two review cycles'
    "fixed" answers are accepted, and the next review cycle would check them; WRITE REVIEW REVISE BUILD is the allowed
    order.
  - **The unit closes on all fifteen presets (the guard's probe changed, SSC.D208),** and running that now would repeat
    on a toolchain LLVM 22 is about to replace, so the fifteen-preset run happens once, on the merged tree, with unit
    2's close (SSC.D86). Until then this unit's record is the sanitised loop and the Node test.
  - **Left to the lead by the implementer:** the unchanged `Private` roster block of boundary §1 still copies
    declarations of built headers; under SSC.D227's claim those go too, so a later notes edit removes them.
- **231. The user, 2026-12-19: The user approves the node 7 solver split, 2026-12-19; the lead takes it with its five
  merges, and unit 1 is dispatched now, unit 2 after unit 1's draft exists.**
  - The user's word was "approved" to the split as put (SSC.D228): the lead reads that as the split with the recommended
    merges (3+4, 8+9, 11+12, 13+14, 16+17), about 15 units, and as leave to dispatch units 1 and 2.
  - **Unit 2 waits for unit 1's committed draft:** its branch is cut from that draft so it writes against real headers,
    not the spec's declarations alone, since both are only built after review anyway. Its writing then runs beside unit
    1's review.
  - **The lead rules the questions left open in SSC.D228:** Q2, a source carries a fusion probe only if its own code
    performs floating-point arithmetic (node 7 decision 49 says "computes"); Q4, one `<feature>_pun_checks.cpp` per
    feature, a template or `std::function` alias checked through a concrete instantiation, and a stop-and-report where
    that is impossible, as decision 51 allows no further exemption; Q10, the units that share `terminal_cases` and
    `layer_links` stay sequential.
  - An Opus spec job amends node 7's specs to these rulings (events §1's link structs, proof 34's `demo/document` wait,
    proof 11's per-feature files, proof 5's cited rows, decision 49's probe rule).
- **232. The LLVM 22 revision (feb6dae, feature/llvm-22) goes to a second review cycle, since it restructures the
  tooling (two new modules, one clang-report mechanism for both hosts, a CMake function reshaped) and is unbuilt.**
  - **F6 is resolved by evidence:** `dev.py lint` on tests/refused_change.cpp is clean with the rewrite and shows
    `clang-analyzer-core.StackAddressEscape` at line 17 with the original, so no waiver is needed; the finding's
    location in the report (fp_environment_tests.cpp:43) was a call site.
  - **The foundation module-list line (`stages.py`, `pin_checks.py`) is accepted:** it is the one place that lists the
    modules, so the move cannot leave it stale.
  - **Interpretation ruled:** a blank cache record is refused outright ("names no tool"), while a wholly missing record
    stays `--fresh` per decision 22; the safety reviewer is asked to test it.
  - The job closes on `tooling` plus a configure of `windows_clang_sanitised`, since the CMake change is only
    text-checked; it changes the toolchain and presets, so it also calls for `verify all` (SSC.D208).
- **233. LLVM 22's safety review, cycle 2 (2 findings, 1 unconfirmed): all seven cycle-1 findings are closed, F1 is
  ruled toward the spec, and the revision waits for the style report.**
  - **F1 upheld, remedy `--fresh` (amends SSC.D224's F5 remedy and the implementer's refusal):** a cache record with no
    compiler line, or an empty one, is a missing recorded compiler, which decision 22 configures with `--fresh`; no spec
    amendment is needed, and the post-configure pin check still proves the result. A cache that names a tool outside the
    allowed roots is still refused.
  - **F2 accepted:** the deploy function's once-per-directory dedupe and the root's `FATAL_ERROR` on an absent DLL get a
    test, as a tooling test over a scratch CMake project, since `SanitizerRuntimeTest` checks only that each executable
    calls it.
  - The reviewer found nothing lost in the move to `stages.py` and `pin_checks.py`.
- **234. LLVM 22, cycle 2, is ruled: the safety (2) and shape (19, none unconfirmed) reports go to one fresh
  implementer, and the next stage after that revision is the build, not a third review.**
  - **Shape F18's global property is removed:** `file(COPY)` already optimises out a file that exists at the destination
    with the same timestamp, so the property `skeleton_solver_deployed_directories` repeats it; safety F2's test then
    proves two calls into one directory leave one correct copy and the root's `FATAL_ERROR` on an absent DLL.
  - **Shape F13:** the foundation module-list line gets its marker and the decision 51 table its row. The list was
    already stale (it omits `pictures.py`, `lint_raw_pointers.py`, `lint_scopes.py`, `lint_statics.py` and `review.py`
    and names a `gate.py` that does not exist), which is outside this job and goes to open items.
  - **Order of work:** WRITE, REVIEW, REVISE, REVIEW, REVISE, then BUILD satisfies the rule of two edit stages since the
    last build (there is none); the verifier then runs `tooling` and a configure of `windows_clang_sanitised` and judges
    the rest (SSC.D232).

## Findings

- **F102. The oracle's default upstream root, Saved/worktrees/procedural-geometry-ideas, does not exist in this clone,
  so any Node or `oracle` run that takes the default is INCOMPLETE; upstream's checkout is at
  D:/Coding/procedural-geometry-ideas, and the pin 206b78d9c5604c3f42eea67ad9ea30da7d26be00 is present there.** (the
  lead's check of a verifier's record, 2026-12-19)
  - The audit-2 fixes' verifier (4dc9dd2) ran four filtered C++ runs green (6, 7, 5 and 1,100 passed, none red: 1,118)
    and the Node file's three new tests passed; its 26 other tests were cancelled for want of the root, and one failed
    on the same missing root.
  - The node 7 data unit and every `oracle export` or `oracle check` need the root passed explicitly (`dev.py oracle`
    takes an upstream-root argument).
