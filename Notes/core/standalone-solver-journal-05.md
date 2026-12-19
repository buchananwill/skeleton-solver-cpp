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
- **235. fix/audit-2 (4dc9dd2) is merged into feature/standalone-solver, no fast-forward, on the verifier's records: its
  unit closes on `verify all` later, with unit 2's close on the merged tree (SSC.D230).**
  - **The record the lead read:** the tree 4dc9dd2, clean before and after. Four filtered runs on
    `windows_clang_sanitised` passed, 1,118 in all with none red (6 `skeleton.fp_environment`, 7
    `skeleton.boundary.diff_05`, 5 `skeleton.boundary.diff_06`, 1,100 `skeleton.headless_demo`), and
    `oracle_numeric.test.mjs` passed 29 of 29 with upstream's root D:/Coding/procedural-geometry-ideas passed as its
    argument, the three `Math.min` and `Math.max` observation tests among them (SSC.F102).
  - **What the figures do not cover:** the full suite (4,541) was not run, and `verify`'s three presets and `verify all`
    have not run on the merged tree; the audit's merge to main needs the audit covering the head being merged
    (SSC.D214).
  - The merge was clean: proof 32's amendment on this branch and the spec amendments of 811d184 and e4329ff touched
    different decisions.
- **236. The boundary spec split is accepted (2faa079): boundary-decisions.md (329 lines, decisions 1 to 52) and
  boundary-proof-decisions.md (172 lines, decisions 53 to 65, cited "proof n").**
  - Decisions 53 to 65 keep their numbers, so every "node 6 n", code comment and journal citation still resolves, and
    the code comments and archived records are left unedited.
  - The private block of boundary §1 is gone: its 13 built headers are named by path and the header is the declaration
    (SSC.D227). The agent confirmed each header exists and declares what the block showed.
- **237. Node 9's document unit revision (c2c2594, feature/demo-document) is accepted for build, not for a third review;
  a verifier runs the unfiltered sanitised loop on it, the first build of this tree.**
  - Every finding of both reports is answered fixed, bar shape F16 (rebutted: the rename and the rebuild of
    `oracle_source.cpp` already share one commit and amending is forbidden) and F26 as ruled; the rebuttal is upheld,
    since a history rewrite is the only remedy and none is wanted.
  - **Safety F1 reverses the draft's interpretation 5:** saving stages `<path>.saving` and renames it over the path.
  - **Shape F11 and F25 change the text of difference lines** (kinds print by name, not number); two new rows pin the
    text, and the implementer found no other consumer.
  - The unit calls for `tooling` at its close, as `Scripts/lint_tidy.py` now derives its include list from the targets'
    CMake; the closing `verify`'s three presets follow the sanitised loop. The expected figure is 5,812 passed, none
    red, which is the implementer's count and unverified.
- **238. The user, 2026-12-19: The user's steer, 2026-12-19: a scalar result is typed by the quantity it is, and an
  angle is not a distance, a length or an area; node 10's spec is amended to type its results by role and to put the
  arithmetic-and-ordering policy to the user as question 9.**
  - The user's examples are node 10's `compute_ring_area` and `compute_direction_angle`; the spec already declares
    `interior_angle` but its `compute_interior_angle` returns a bare `double`, which the amendment corrects.
  - The amendment types `strip_area`, `ring_area`, `boundary_scale`, `direction_angle` and `interior_angle` as
    `strong_value<Tag, double>` roles (CPS.R70, SSC.D48), keeps arithmetic and comparison on `.value` inside the one
    probed source that owns them, and does not rule whether `strong_value` may gain opt-in arithmetic or ordering: that
    is the user's, and touches CPS.R71 and SSC.D48.
  - The amendment is a proposed-spec edit on docs/offsets-faces-spec: nothing merges or is built from it before the user
    approves the spec.
- **239. Node 10's typed-results amendment is accepted (5c71a99, docs/offsets-faces-spec), with one renumbering: the
  user's new question is question 7 of the main spec, not 9.**
  - The spec's results are typed by role (decisions 51 to 53 appended after 50, so 1 to 50 keep their numbers):
    `strip_area`, `ring_area` (signed, clockwise negative), `boundary_scale`, `direction_angle` (radians in [-pi, pi])
    and `interior_angle` (radians in (0, 2 pi]); arithmetic and comparison read `.value` inside the one probed source
    that owns the operation.
  - **The lead accepts two things the writer added or placed:** `compute_wall_length` returns the spec's
    already-declared `wall_length` (the same inconsistency as `compute_interior_angle`), and the mitre classifier sits
    in `corner_transfer`, which the spec does not state elsewhere, so the user checks it at approval.
  - The main spec's questions are now 1 to 7, the proof spec's 1 and 2: the policy question on arithmetic and ordering
    is main question 7, ruled by the user.
- **240. Node 7's data draft (808b1ce, feature/single-loop-vectors, on c650acc) is in review: 1.3 MB of data (137 cases,
  133 traces), under the 3 MB agreement, and no ruling by the user is needed on its size.**
  - The implementer ran `oracle export` and `oracle check` itself, against upstream's root
    D:/Coding/procedural-geometry-ideas, both PASS; that is the export proving itself (the brief allowed it) and is not
    a verifier's record, so a verifier still runs `oracle check` on this tree after review (SSC.F102).
  - The implementer's 137-entry reviewed list (53 `not_ported`, 84 `stage_test`) invents stage-row names: under SSC.D228
    the unit that creates a row fixes its name, so the safety reviewer is asked to hold the names to the feature names
    of the unit split, and any that cannot follow them come back for a ruling.
  - Both reviewers are dispatched; `solve_index` and `outcome_comparison` for `tools/oracle_reader` (C++) are not in
    this unit, as the implementer reported.
- **241. The LLVM 22 cycle-2 revision (1dec2bc, feature/llvm-22) is accepted for build and queued behind node 9's
  verifier, since one verifier runs at a time (SSC.D196).**
  - All cycle-2 findings are answered fixed: a record with no compiler line is a missing recorded compiler and
    configures with `--fresh` (decision 22 amended, SSC.D233); the global property is gone and `file(COPY)` skips an
    unchanged file (CMake 3.31's file.rst line 505); `stages.py` is `sessions.py`; the deploy functions live in
    cmake/sanitizer_runtime.cmake, which a scratch project can reach; three scratch-project tests cover the two-target
    copy, an absent DLL and no runtime found.
  - **The verifier's run, when its turn comes:** `python Scripts/dev.py tooling` (the changed Python, the new
    `SanitizerRuntimeTest` cases and the rewritten compilerless-record tests have never run), then
    `configure windows_clang_sanitised` and `test windows_clang_sanitised`, the real proof that the DLL copy and the
    `refused_change.cpp` rewrite work. `test linux_clang_sanitised` and `configure linux_arm64_clang` follow once.
  - The implementer's note that the scratch tests assume VS's bundled Ninja is untested: a failure there is read as a
    harness fault first.
- **242. Node 7's data unit, cycle 1, is ruled: the safety (10, three unconfirmed) and style (26) reports go to one
  fresh implementer on feature/single-loop-vectors; the unsound castle case is removed.**
  - **Safety F2 ruled:** a family case that records a `causality_violation` and is on no red-list note is unsound
    (decisions 10 and 21 send it to the lead), and a family exists to reach blocks and never to exhibit a defect;
    `castle_triangle_completion` is removed and its blocks return to the reviewed list as `stage_test`, unless a sound
    case reaches them.
  - **Safety F9 and F10 upheld, F8 declined:** the 27-gon witness is asserted to differ from a textbook merge sort at 64
    or more items and the 23-gon to reach 64 or more (its DIFF-67 claim waits for the C++); the castle's false comment
    is corrected; parking 84 blocks as `stage_test` with named rows is the proof 14 rubric, so the thin search is stated
    honestly and not a defect.
  - **Safety F1:** V8 reports only compiled functions, so a ported function that no case calls was invisible to the
    block proof; the proof now fails on a ported function with no coverage entry, with a plant test.
  - **Safety F4 and F5:** `normalisation.ts` and `wavefront-check.ts` join the ported files, and every cited stage-row
    name follows the unit split's feature names, as SSC.D228 requires.
  - Style: all 26 accepted, chiefly reuse of the boundary exporter's id, case record, uniqueness checks and writers
    where the draft copied them.
- **243. Node 7's unit 1 draft (ba5823e, feature/solver-state, c650acc..ba5823e) goes to both reviewers, and unit 2 is
  dispatched on a branch cut from it.**
  - Unit 1 is unbuilt, `check: PASS` on a clean commit. The implementer places the three link structs in
    `wavefront_member.h` (SSC.D228), claims no source needs a fusion probe (none performs floating-point arithmetic of
    its own), and registers its rows by one suite entry plus a rows file per feature.
  - **Unit 2 (`feature/solver-wall-time`, Saved/worktrees/solver-u2) is cut from unit 1's draft ba5823e so it writes
    against real headers;** its sources do compute, so each carries a probe (SSC.D231). It builds after unit 1 merges,
    and a revision of unit 1 may change signatures it calls: its report names them.
  - Unit 1's merge waits for review, one revision at most before the first build, and the verifier's turn (one at a
    time, SSC.D196); the LLVM 22 verifier is running now.
- **244. The user, 2026-12-19: The user rules, 2026-12-19: the scaffolding inventory and the oracle on a second platform
  are dispatched now, the inlining-cost and fusion-versus-outcome measurements wait until LLVM 22 merges so they use the
  pinned toolchain.**
  - The inventory is a read-only Opus job (Saved/Reviews/feature-standalone-solver/scaffolding-inventory.md): every
    decision that shapes numerical code is classed determinism, parity or both, with its evidence or "none", and with
    what node 12 may simplify; it ends with one-line rules for node 7's units 3 to 20 so they are written plainly now.
    It amends and rules nothing.
  - The second-platform run is a read-only Sonnet measurement
    (Saved/Reviews/feature-standalone-solver/oracle-second-platform.md): it records each Node and V8 version, installs
    and downloads nothing, runs the oracle's check in WSL only if a documented-version Node is already there, and
    reports MATCH or DIFFER per data set; the user decides any install.
  - **The user's concern the jobs answer:** by node 12 most numerical code exists, so the cost of a Chesterton's fence
    that comes down must be known before node 7's bulk is written, and the standard the C++ is held to is the TypeScript
    run on one platform only (journal search, 2026-12-19: no earlier cross-platform comparison).
- **245. Node 9's fix a69bba2 (feature/demo-document, on c2c2594) is accepted for the verifier's next turn; it follows
  the LLVM 22 verifier, which is running.**
  - The diagnosis is the lead's to check against the case file, not to retell: the verifier's rerun is the proof (the
    red row passes, 5,812 passed, none red, picture check clean).
  - That rerun is the full sanitised loop again (the picture check never ran), followed by `tooling` and `verify`'s
    three presets at the unit's close (SSC.D237).
- **246. Node 7's unit 1, safety review cycle 1, is in (3 findings, 1 unconfirmed): F2 is upheld, and the revision waits
  for the style report.**
  - **F2 upheld:** `terminate_edges_at_point` re-reads its `ids` span after `add_in_edges` has re-sorted or grown a
    node's `in_edges`, so a later unit that passes a span over that node's own `in_edges` would dangle (CSAFE.R25); the
    function takes the ids it needs by value, or copies them before the first edit, so the guarantee is the function's
    and no caller has to know.
  - F1 (the `weighted_defect` row never sets a non-unit weight, so it passes for any `is_reflex` that reads only the dot
    of two bases) and F3 (the four `is_reflex` rows differ only in data and become one row table, CT.R3) are accepted as
    reported.
  - **The reviewer traced and cleared:** `terminate_edges_at_point`, `cross_wire`, `is_reflex`, `is_accepted`,
    `is_live_bisector` and `find_loop` against upstream, the re-resolution of ids, the bounded loops, the absence of any
    fusion probe's need, and that every one of the 26 rows can fail. `accept_edges` indexing unchecked (a later unit
    grows `accepted` with `graph.edges`) is not a finding.
- **247. The LLVM 22 verifier's first step failed: `tooling` at 1dec2bc ran 454 tests in 860 s and failed 2; configure
  and the sanitised test were not run (the stop rule), and a fresh implementer fixes the two tests while node 9's
  verifier takes the verifier's turn.**
  - **The two reds:** `test_lint.FormatTest.test_an_empty_output_for_a_file_with_content_is_refused_and_never_written`
    ("Refusal not raised", Scripts/test_lint.py:57) and
    `test_toolchains.DeveloperEnvironmentTest.test_a_variable_that_is_read_and_was_not_set_is_refused` (the message now
    lists `VCToolsInstallDir` first, which decision 21 made a required built variable, test_toolchains.py:146).
  - The verifier read both as expectation mismatches and did not investigate; the lead does not take that as a
    diagnosis, so the implementer names for each whether the code or the test is wrong, and never weakens a refusal.
  - **Order:** node 9's verifier runs a69bba2's full sanitised loop now (one verifier at a time, SSC.D196); the LLVM
    tree's `tooling`, configure and sanitised test run again after the fix, in that order.
- **248. Node 7's unit 1, cycle 1, is ruled: the safety (3) and style (18, none unconfirmed) reports go to one fresh
  implementer on feature/solver-state.**
  - Safety F2 upheld (by-value or copied ids), F1 and F3 accepted; all 18 style findings accepted, with
    `solver_state.h`'s include fan-out named as the solver's compile-cost decision and each new header's include count
    reported.
  - **Unit 2 is cut from the draft ba5823e and calls three of unit 1's readers** (`get_interior_edge`,
    `get_clockwise_parent`, `get_weight`): unit 1 keeps those signatures unless a finding forces a change, and reports
    any it changes.
  - The first build of unit 1 is the next stage after this revision (write, review, revise, build), and it takes a
    verifier's turn after the LLVM and node 9 builds.
- **249. The user, 2026-12-19: The user's steer, 2026-12-19: node 10's spec has no further objection outside the
  floating-point and determinism issues under discussion, and every numeric policy is to balance three pillars: raw
  performance, maintainability and reliability.**
  - **Raw performance** is a key pillar of any C++ offering. **Maintainability** means DRY code with no ceremony just to
    perform arithmetic, and strong typing must not trade one cognitive load for another, since bugs grow in whichever
    load there is. **Reliability** means determinism claims that are proven and that a user can rely on, with the
    failure boundary for extreme inputs known.
  - **The lead found, by search, that performance is not yet a recorded pillar:** no benchmark file exists in the
    repository, and the roadmap and vision name none; scope decision 52's deferral says only that a faster algorithm is
    a candidate after parity "once hardening has measured the cost". So no cost claim about the floating-point
    discipline, out-of-line primitives or strong types can be measured today beyond SSC.F27's per-call figures.
  - Node 10's spec stays proposed and its approval waits on the numeric policy ruling (question 7 and the determinism
    policy), which takes the inventory, the two measurements after LLVM 22 merges and the second-platform run as its
    evidence.
- **250. The two LLVM tooling reds were faults of the tests, and the fix 316f21e (feature/llvm-22, on 1dec2bc) is
  accepted for the verifier's next turn, after node 9's verifier.**
  - **`FormatTest...empty_output...`:** the test patched `programs.run_or_refuse` for every caller, including the `git`
    listing that `lint.format_files` runs first, so no file was selected and the refusal was never reached; the mock now
    answers only a `clang-format` call. The refusal in `lint.py` is unchanged and the test still fails if its
    `if original and not done.stdout` check is removed.
  - **`DeveloperEnvironmentTest...not_set_is_refused`:** the code lists every missing variable in one message, so the
    test's arrangement set only some; it now sets all but `WindowsSDKVersion`, and a new test asserts the full list for
    a batch that sets nothing. No refusal was weakened.
  - **The lead's check:** decision 21 of the spec says only that every reported MSVC toolset directory is under
    `VCToolsInstallDir`; the "names every missing variable" behaviour rests on the code of `developer_environment`, not
    on that decision's text, so the verifier's full `tooling` run is the proof. The implementer's note that other tests
    may patch `programs.run_or_refuse` wholesale is a lead to that run.
  - **The verifier then runs, in order:** `tooling` again (the earlier run failed, so the filtered form of two modules
    is not enough), `configure windows_clang_sanitised`, and the full `test windows_clang_sanitised`.
- **251. Node 7's units 3 to 20 follow the inventory's eleven one-line rules for parity-only constructs, and a brief
  cites this decision instead of restating them; where a rule contradicts a spec, the spec wins and the implementer
  reports it.**
  - The rules (from Saved/Reviews/feature-standalone-solver/scaffolding-inventory.md): upstream expressions keep their
    grouping as written (naming a sub-expression is free, regrouping is not); comparisons are copied literally with a
    why-comment citing the decision where a form looks wrong; callers reach arrivals only through `arrivals.h`; each
    comparator is one named function passed to `sort_stably`; every length goes through `compute_hypotenuse` or
    `size_of_vector`, never an inline `sqrt`; thresholds come only by name from the tolerance headers; ties are a
    forward loop with strict `<`; the memo is confined to one lookup and one store; spellings that differ in the sign of
    zero each get a name; `is_truthy` appears only where upstream uses a number as a condition, and each reproduced
    defect stays in one function; stage rows that exist for NaN or signed zero carry a `_nan` or `_signed_zero` suffix,
    so node 12 can find them.
  - **Their purpose** is the user's: the parity choice lives in one named place pinned by one named test, so node 12
    simplifies by editing a place and not by rewriting call sites.
- **252. Node 9's fixed tree a69bba2 passes its sanitised loop (5,812 passed, none red, clang 19.1.5), and its picture
  proof is deferred to the closing `verify`, since the verifier's log shows no picture output and the lead found no
  `pictures` directory in the worktree.**
  - The verifier's record: tree clean before and after, `windows_clang_sanitised: PASS 5812 passed, red: none` and
    `test: PASS`; the previous red `changed_interior_edge_length` is fixed.
  - **The picture check is unresolved, not failed:** `builds.test` runs it unfiltered through `unfiltered_problems` and
    raises on any problem, so a PASS implies it ran without one (the lead's reading of Scripts/builds.py lines 293 to
    321), yet the verifier saw no `skeleton_svg` output and the lead found no files under build/windows_clang_sanitised
    in the worktree, where the tool may keep its build directory elsewhere; the closing `verify` requires every preset's
    pictures byte-identical to `windows_msvc`'s and so proves the pictures or fails by name.
  - **The unit's close** is `tooling` (the `lint_tidy.py` change) and `verify`'s three presets, queued after the LLVM 22
    tree's run; the verifier then reports whether the pictures exist and how many files.
  - The LLVM 22 verifier runs now on 316f21e: `tooling` in full, `configure windows_clang_sanitised`, then the full
    sanitised test, stopping at the first failure.
- **253. Node 7's unit 1 revision (191acc0, feature/solver-state, on ba5823e) is accepted for the first build, and the
  three link structs live in their own header `wavefront_link_types.h`, which amends SSC.D228's placement.**
  - The style review's F2 asked for the structs out of `wavefront_member.h`; the implementer made
    `wavefront_link_types.h` (its one project include is `wavefront_member.h`), leaving `wavefront_links.h` for
    functions only. Events §1's prose is amended to say so (SSC.D228, this decision); the declarations in the §1 code
    block are unchanged.
  - **Safety F1, as the implementer read it:** upstream's `isReflexEdge` is exactly the dot of two bases, so no faithful
    port can fail a row that "reads only the dot"; the row now sets a real 0.2 wall weight on a quadrilateral and fails
    an `is_reflex` made geometric. The lead accepts that reading.
  - Unit 2 (cut from ba5823e) follows: any of its files using `wavefront_links`, `linked_segment` or `collapse_sides`
    include `wavefront_link_types.h`, its CMake lists and includes follow the renamed test files (`solve_stages_checks`,
    `solve_stages_state_tests`, `solve_stages_graph_edit_tests`, `solve_stages_pun_checks`), and `make_bisector` is gone
    (use `hand_bisector{...}`); signatures of `get_interior_edge`, `get_clockwise_parent`, `get_weight` and
    `terminate_edges_at_point` are unchanged.
  - Expected figure on the unit's own tree: 4,542 passed, none red (4,541 plus one new row). The verifier runs after the
    LLVM and node 9 builds.
- **254. The user, 2026-12-19: The user's instinct, 2026-12-19: public inputs of NaN are rejected, and a NaN in any
  public output is per se a bug; the lead adopts this as the invariant that replaces the NaN-payload exception.**
  - **Inputs are already refused:** node 6 refuses a non-finite vertex (`non_finite_vertex`) and a weight that is not
    finite and positive (decision 17: `!is_finite(w) || w <= 0`, so NaN and -0 are refused); no input NaN is "sanitised"
    into a solve.
  - **Outputs:** if no public output can hold NaN, the promise "same bits on every supported platform" needs no NaN
    exception, and the unproven hole of SSC.F107 closes by invariant, not by wording; a test asserts it over the corpus
    and the families.
  - **The one known source is `max_offset`** (node 7 events 14: it "ignores a time below zero and otherwise keeps the
    `minimum`, so either zero and NaN can be stored"), which reproduces upstream's `Math.min` NaN propagation. Until
    node 12 any NaN in a public output is a known upstream defect under SSC.D10 (an issue note and a failing test of the
    correct result) unless the lead rules a deliberate deviation that refuses a NaN at the public boundary; the corpus
    run decides which, as it shows whether a NaN ever escapes.
- **255. The user, 2026-12-19: The user's steer, 2026-12-19: a negative zero in a public position or length is an
  artefact of the arithmetic path and not geometry, and the user dislikes the library emitting it; the lead is to find
  out whether public outputs can be normalised to +0 and what that costs.**
  - The lead's reading: in plane geometry `-0` and `+0` are one point, and IEEE keeps the sign only for limits and
    branch cuts, so the one place it can matter here is `atan2` on a direction along the negative x axis (a branch cut
    of the angle's range), not a coordinate.
  - **Open, to be measured, not assumed:** how many public outputs carry `-0` across the corpus, and whether normalising
    them to +0 changes any downstream bit when output feeds input in recursion (node 11); the inventory's `_signed_zero`
    stage rows and the oracle vectors currently pin the sign.
  - A normalisation would be a recorded deviation from the TypeScript's bits, taken now with a difference-register entry
    or at node 12; the user rules which, on the measurement.
- **256. The user, 2026-12-19: The user rules, 2026-12-19: count the negative zeros in the oracle's public outputs now;
  if there are none, or under about ten, decline to match the behaviour; the lead reads the rule as "decline unless
  normalising changes a downstream result", and that reading is for the user to confirm.**
  - **The lead's first Grep, before the count is made properly:** 6,127 `-0` tokens in 402 files of tests/oracle, with
    inputs and outputs not separated, so the threshold is not met by the raw figure and the proper count of public
    outputs is the measurement's Part A.
  - A read-only Sonnet measurement (Saved/Reviews/feature-standalone-solver/negative-zero-measurement.md) separates
    input from outcome records by family and field kind (Part A), and tests whether normalising input `-0` or output
    `-0` to +0 changes any upstream result, recursion regions included (Part B).
  - Any downstream change the test finds is a finding about the TypeScript's fragility and no veto on declining.
- **257. feature/llvm-22 (316f21e) is merged into feature/standalone-solver on the verifier's record, and node 7's unit
  2 draft (f00669a, feature/solver-wall-time) goes to both reviewers.**
  - **The record the lead read:** tree 316f21e clean before and after; `tooling` ran 455 tests in 735 s and passed (OK);
    `configure windows_clang_sanitised` passed; `test windows_clang_sanitised` passed with 4,541 passed, none red, on
    clang 22.1.8 (pinned), with no error or warning in the captured output; `build/windows_clang_sanitised/pictures`
    holds 93 `.svg` files (60 `single`, 12 `weighted`, 21 `holed`), file presence only. The compiler's identity rests on
    the tool's printed toolchain line, not on the CMake cache.
  - **What the figures do not cover:** the decision 28 and 47 measurement jobs and the decision 35 sample re-proof are
    not done; `linux_clang_sanitised` and `configure linux_arm64_clang` are not run; the job calls for `verify all` (it
    changes the toolchain and presets, SSC.D208), taken with unit 2's close on the merged tree.
  - **The merge brings the three CLAUDE.md edits the user approved (SSC.D199)** and leaves the `verify all` row's "a
    numeric primitive" wording, which is the user's: the row now adds "a toolchain pin" and still lists the numeric
    primitive.
  - **Unit 2's draft (46 stage rows):** the implementer gave neither `wall_time` nor `graph_denormalisation` a fusion
    probe, against the lead's brief, because after reusing `dot`, `subtract` and `denormalise_position` neither performs
    floating-point arithmetic of its own; under decision 49 as amended (SSC.D231) that ruling stands and the safety
    reviewer verifies it by reading. Unit 2 is cut from unit 1's first draft, so a rebase onto unit 1's revision is owed
    before its build.
- **258. The user, 2026-12-19: The user rules, 2026-12-19: the "no public NaN or infinity" invariant is confirmed, and
  the library declines to match a negative zero: no public output carries -0.**
  - **The invariant (amends SSC.D254's proposal to a ruling):** no public output double is NaN or infinite; a test
    asserts it over the corpus and the node 7 families. Together with the decline below, the promise "same version,
    input and options give the same bits on every supported platform" is stated without a NaN exception.
  - **The decline (on SSC.F108):** the only `-0` upstream emits is in an edge's basis vector, 3,635 tokens in 280 case
    files and none in a position, length, offset time or any other field; normalising it, or the input sign of any zero,
    changed no downstream result in 714 solves and 1,080 recursion trees (the recursion zero is vacuous). The library
    normalises a `-0` basis component to +0 at the public boundary, as a recorded deviation from the TypeScript's bits,
    with an invariant row beside the NaN and infinity ones.
  - **Internal values are unchanged:** parity inside a solve is untouched, since only the public result is normalised
    and strips and rings carry no basis.
  - The user's reason for the second ruling: angles 2 pi apart are semantically identical.
- **259. Node 7's unit 2, safety review cycle 1, is in (6 findings, 1 unconfirmed): F6 is declined for unit 2 and put to
  the lead as a cross-unit convention, and the revision waits for the style report.**
  - **Port fidelity: no finding:** the reviewer compared the offset, clearance, direction and rate oracles,
    `make_wall_segment`, the dating wall and the denormalisation step for step with upstream at the pin, including
    `value_or(source)`, `read_weight_or_unit`, the two loops and the probe decision (only `causality_check` has
    arithmetic of its own).
  - **F6? declined for unit 2:** `make_wall_segment` and `inward_distance_from_wall` index `edges` and `nodes`
    unchecked, as upstream does and as unit 1's `get_edge` and `get_node` do; where upstream throws a TypeError on a bad
    id the C++ would be undefined, reachable only from a malformed graph the solver itself built. Whether those two
    readers range-check once, or the ids of a solver-built graph are trusted as a documented contract proved under the
    address sanitiser, is one convention for every later unit, so the lead rules it before unit 3 is briefed, not unit 2
    alone.
  - F1 to F5 accepted as reported: rows for the exact-sign half of antiparallel (parents (0,0), a sine under the bar, a
    negative rate), a clearance and offset row with a `to_unit` other than 1, a sine of 1e-5 to tell
    `max(perceptual, conditioning)` from the perceptual bound alone, tests for the three untested guards, and an
    offset-skip row for a node with no interior edge.
- **260. The user, 2026-12-19: The user approves, 2026-12-19: installing a Linux x64 Node 24.6.0 in Ubuntu for the
  second-platform oracle run, and deleting the leftover Saved/scratch_manifest.py.**
  - **Done:** the lead downloaded node-v24.6.0-linux-x64.tar.xz and SHASUMS256.txt from nodejs.org/dist/v24.6.0 into the
    new empty directory /home/thele/node-24.6.0-download in Ubuntu, verified the tarball's SHA-256 against the published
    list (OK; the list itself came over HTTPS, and its GPG signature was not checked), and unpacked it to
    /home/thele/toolchains/node-v24.6.0-linux-x64, with no PATH, registry or WSL setting changed. It reports Node
    v24.6.0, V8 13.6.233.10-node.24, linux x64: the same Node and V8 the oracle pins on win32 x64, so a comparison
    isolates the platform.
  - The throwaway Saved/scratch_manifest.py (untracked, a regeneration script of the node 9 manifest) is deleted.
  - A Sonnet measurement runs the oracle's export under the Linux Node in a scratch copy with only the platform guard
    relaxed, and compares every data set with the committed tests/oracle by hash; the committed guard and data are
    untouched. Its record is Saved/Reviews/feature-standalone-solver/oracle-second-platform-linux.md.
- **261. Unit 1's branch takes the arc branch by merge, a verifier runs its first build, and the lead corrects the
  expected figure: 4,568, not 4,542.**
  - Unit 1's branch (feature/solver-state, revision 191acc0) was cut from c650acc and so lacked LLVM 22 and the audit-2
    fixes; the arc branch is merged into it (a merge into a topic branch, never the reverse), so the build runs on the
    toolchain that will merge.
  - **The figure:** the arc base is 4,541 and unit 1 adds 27 stage rows (`state` 13, `graph_edits` 14): 4,568 passed,
    none red. SSC.D253's "4,542" and the implementer's "4,541 plus one new row" counted only the row added in the
    revision and are withdrawn.
  - The verifier runs the full `test windows_clang_sanitised` (smoke and picture check included) and reports the
    manifest's `skeleton.solve_stages.` row count, the picture directory's file count and any LLVM 22 warning.
- **262. Node 7's unit 2, cycle 1, is ruled: the safety (6, one unconfirmed) and style (33, one unconfirmed) reports go
  to one fresh implementer, who first merges unit 1's revision into unit 2's branch.**
  - **Safety F6 declined, and the cross-unit convention is ruled:** ids of a solver-built graph are trusted by contract
    (node 6 validates the input, the solver builds the graph); where upstream guards `!edge`, `!node` or `?.` the port
    keeps a range check, and where it does not the code indexes through unit 1's `get_edge` and `get_node`, the one
    indexing site; a bad id is a solver bug the address sanitiser finds in the stage rows and the corpus. Every later
    unit follows this.
  - **Style F8 adjudicated (SSC.D231's one file per feature against SSC.D253's suite-wide pun-check file):** per-feature
    files `solve_stages_<feature>_pun_checks.cpp`, since a suite-wide file is the collision point that parallel writers
    share; unit 1's `solve_stages_pun_checks.cpp` keeps its name, as it covers the suite's first two features. F7: every
    test file carries the `solve_stages_` prefix. F33: the three NaN and signed-zero rows get their suffixes, so
    SSC.D251's rule covers unit 2.
  - **The unconfirmed style finding (`!travel` at causality_check.cpp:358-359)** is ruled by evidence: remove it, run
    `dev.py lint` on the file, and keep the check only if clang-tidy's unchecked-optional-access check then fails.
  - All other findings accepted as reported; unit 2's revision stays unbuilt until review, then waits its turn for a
    verifier.
- **263. The output-invariant amendment (e4b13fa, DIFF-70) is accepted, and the lead rules its four open questions.**
  - **Q1, the comparison against upstream: a narrow, named excuse.** `find_outcome_differences` stays strict on every
    bit except one: a `-0` component in the recorded outcome is read as +0 (DIFF-70), so the 235 corpus cases whose
    upstream basis holds `-0` do not differ, no case is marked in the index, and the viewer shows no spurious
    difference; the C++ output's +0 must equal that reading.
  - **Q2, snapshots:** the invariants (no NaN, no infinity, no `-0` in any public double) are rows of their own over the
    whole `stepped_solve_outcome`, final result and every snapshot, run over every corpus case and every family case
    including `unwound`; `find_unsoundness` and its skip of `unwound` stay as they are.
  - **Q3, other routes to a NaN or `-0`:** the normalisation is general, not only the basis: the result's last step sets
    every `-0` among the public doubles to +0 (positions, lengths, bases, offsets and a causality magnitude, which is
    `-0` when a dot is +0), so DIFF-70 and node 7 40 read "any `-0`". A NaN magnitude for a NaN travel (node 7 37) is
    upstream behaviour kept under SSC.D10 like `max_offset`, found by the invariant rows if the corpus ever shows one;
    no refusal is added.
  - **Q4:** one row `skeleton.single_loop.diff_70` pins the deviation (a case whose upstream basis holds `-0` solves to
    +0 and nothing inside the solve moves), as retirement 9 asks.
  - The edits to DIFF-70, scope 21 and 47, proof 9, node 7 40 and `find_outcome_differences` follow in one small spec
    job.
- **264. The user, 2026-12-19: The user approves, 2026-12-19: the cpp-style patch for CPS.R70, R71 and R73 and the edit
  of CLAUDE.md's `verify all` row, both applied.**
  - **The patch** (Saved/Reviews/feature-standalone-solver/cpp-style-r70-r71-r73.patch) is applied to
    .claude/skills/cpp-style/SKILL.md: CPS.R70 gains the third exception (`vector2` and `double` against
    `normalisation`, placed beside the public types' checks alone, SSC.D178); CPS.R71 says the defaulted equality is
    constrained to a value type that is not floating-point and library code compares floating-point values through
    `.value` (SSC.D167); CPS.R73 puts the public API boundary at `solver/include/` and says `solver/src` headers are not
    exempt (SSC.D167). This closes the user's wait on SSC.D118's skill text.
  - **The CLAUDE.md edit** deletes ", a numeric primitive" from the `verify all` row, so it reads: "all fifteen when a
    unit changes the guard, the environment check, a flag, a preset or a toolchain pin", matching SSC.D208; the pin was
    added by the LLVM 22 job (SSC.D199).
- **265. The user, 2026-12-19: The user approves, 2026-12-19, the three older non-blocking items: further white papers
  to cite, one second GoogleTest download for a full comparison of the vendored tree, and removing spent worktrees after
  the merges once their notes are copied out.**
  - **White papers (SSC.D28, SSC.F29):** an invitation for the user to supply more; nothing for the lead to do until one
    is supplied.
  - **GoogleTest:** a read-only Sonnet job (Saved/Reviews/feature-standalone-solver/googletest-comparison.md) fetches
    the one recorded commit into a new empty directory outside the tracked tree, verifies its hash, and compares every
    vendored file by SHA-256; SSC.D143's quoted hash has 41 hex characters, so it is mistyped, and the job reports what
    the vendored tree itself records. It authorises no other fetch.
  - **Worktrees:** removal waits for the merges, and every working note and review under a worktree's own Saved/ is
    copied out first, because `git worktree remove` deletes ignored files with the directory; never `git clean`.
  - **The lead accepts the spec writer's three choices** (SSC.D263): the invariant rows and the `diff_70` row under the
    existing `skeleton.single_loop` suite, the `diff_70` row's wording as ruled, and finite positions covered by the
    invariant rows.
- **266. Node 7's unit 1 (feature/solver-state, merge head 34f68f8) is merged into the arc branch on the verifier's
  record: 4,568 passed, none red, on `windows_clang_sanitised` with clang 22.1.8.**
  - **The record the lead read:** tree 34f68f8 clean before and after; `test: PASS`,
    `windows_clang_sanitised: PASS 4568 passed, red: none`, which equals the corrected expectation of SSC.D261 (4,541
    plus 27 stage rows, counted in the manifest under `skeleton.solve_stages.`);
    `build/windows_clang_sanitised/pictures` holds 93 `.svg` files. The only `warning:` lines in the build tree are two
    CMake configure-probe lines from lld-link (`ignoring unknown argument '-v'` and `'-V'`); compile warnings were not
    echoed by the tool, so their absence rests on the build tree only.
  - **What the figure does not cover:** `verify`'s three closing presets (`windows_msvc` and `linux_gcc_fma` are not run
    on this unit) and the unit's own `tooling` need (none: no script changed); they come with unit 2's close on the
    merged tree, or at the node's gate (SSC.D208).
- **267. The user, 2026-12-19: The user approves node 10's spec, 2026-12-19, on condition that question 7's
  recommendation (keep `strong_value` bare for now) is unchanged after the discussion; it is unchanged, and the spec is
  approved and merged (b39ad00).**
  - **Question 7 stays:** `strong_value` is bare (no arithmetic, no ordering); each node 10 result is typed by role;
    arithmetic and comparison read `.value` inside the one probed source that owns the operation (node 10 decision 53);
    whether a quantity may opt in to arithmetic or ordering is a separate ruling after the inlining-cost and fusion
    measurements.
  - **Status:** `offsets-faces-decisions.md` and `offsets-faces-proof-decisions.md` are `approved`; the merge resolves
    the index conflict by keeping both new lines and dropping the line of the issue note that `fix/audit-2` deleted.
  - **Question 1 (atan2 from fdlibm, with its notice) is approved as recommended, conditional on a read-only check of
    the source and licence:** the lead owes it and has dispatched it
    (Saved/Reviews/feature-standalone-solver/atan2-source-and-licence.md); if the check disagrees with the spec's belief
    that V8 ports fdlibm's `atan2`, the lead returns to the user before node 10's code starts.
- **268. Node 10's atan2 source is V8 13.6.233.10's `ieee754.cc`, and the approved spec says so (4b4efd7): question 1's
  recommendation stands as the user approved it (SSC.D267), with the source named and the check done.**
  - **The amendment:** decision 44 and §5 question 1 now name `v8::base::ieee754::atan2` of `src/base/ieee754.cc`
    together with that file's `atan`, FreeBSD msun's variant (the `m &= 1` step in the `k > 60` branch that netlib 5.3
    lacks), compiled with floating-point contraction off; the notice in THIRD_PARTY_NOTICES.md carries Sun Microsystems'
    1993 notice and V8's BSD 3-clause text, naming the file and the version. The proof spec names no source and is
    unchanged.
  - **The evidence:** SSC.F110 (the delegate read the source and the licence; nothing was run, so "same bits" rests on
    reading, and the `atan2` vectors decide).
  - Node 10 may begin its code when its prerequisites merge; the first unit that needs `atan2` re-checks the cutoff
    difference between `atan` in V8 (2^-27) and netlib (2^-29) by the vectors.
- **269. The user, 2026-12-19: The user approves, 2026-12-19, a first-pass spec for node 8 (the holed solver) now,
  before node 7's units 13 to 18 are briefed.**
  - **The aim is to test node 7's seam while it is cheap to change:** the claim that node 8 "adds paths and rewrites
    none" (single-loop-decisions.md line 207) is proved only when units 15 to 18 exist; a seam report
    (Saved/Reviews/feature-standalone-solver/node8-seam-report.md) lists every place node 7's approved specs or its unit
    plan must change or are ambiguous, and which of units 15 to 18 each would force to change.
  - **Stage one** is the scope (every upstream multi-ring site node 7 does not port), the holed test data families and
    size, the exit criteria and the holed issue notes; **stage two** is the declarations, marked "to confirm against
    node 7 units 15 to 18".
  - An Opus spec writer works on docs/holed-solver-spec (Saved/worktrees/node8-spec, from e3df45a); its questions go to
    the user, and nothing merges or is built from it before the user approves.
- **270. The user, 2026-12-19: The user rules, 2026-12-19: dispatch everything that can already run in parallel, without
  re-ordering; the lead dispatches four jobs and a verifier, each against merged dependencies only.**
  - **Node 7 units 3 and 4 together** (`feature/solver-links-arrivals`, Saved/worktrees/solver-u34, from e3df45a): the
    two units depend on unit 1 alone, which is merged and green; the lead merged the independent pair as recommended
    (SSC.D228). The rest of the solver waits on them or on unit 2.
  - **Node 9's drawing's move** (`feature/demo-drawing-public`, Saved/worktrees/demo-drawing-public, from the arc head):
    by the exit spec's wait table it waits only on node 4's drawing and node 6's types, both merged; the interaction
    layer, which links the drawing's public headers, waits on this draft and on the document unit.
  - **Node 10, two jobs** (its spec is approved and it needs only node 6's public types, node 5's primitives and the
    oracle): an Opus read-only split into units (Saved/Reviews/feature-standalone-solver/node10-offsets-units.md) and
    its oracle data (`feature/offsets-faces-vectors`, Saved/worktrees/node10-data, up to 8 MB).
  - **A verifier** runs unit 2's revision dece114 (first build; expected 4,627 passed, none red: 4,541 plus unit 1's 27
    plus unit 2's 59).
  - **Not dispatched, because they depend on unmerged work or on a ruling:** the interaction layer and the viewer (the
    document unit and the drawing's move), units 5 to 12 (units 3 and 4, and unit 2 for unit 6), units 13 to 18 (the
    node 8 seam report, SSC.D269), and the post-LLVM measurements (a free machine).
- **271. Node 7's data revision (a25b787, feature/single-loop-vectors, on 808b1ce) goes to a second review cycle, and
  the lead rules the implementer's interpretations: the spec wins where the unit plan differs.**
  - **The implementer's own record** (not a verifier's): `oracle export` and `oracle check` PASS with upstream's root
    D:/Coding/procedural-geometry-ideas, node tests 152 of 152, "proved 1071 cases"; the data is 136 cases, 1,885 KB
    (the castle case removed, SSC.D242); a verifier runs `oracle check` after review.
  - **Ruled:** node 7 decision 3 wins over the unit plan: `makeOffsetDistance` and `sourceOffsetDistance` are
    `not_ported` as functions (the plan's "port the value of them" in units 4 and 7 means the arrival's offset-distance
    field is computed as the spec says, with no function of that name), and the units file is not amended;
    `isPrimaryNonReflex` and `isAcceptedInterior` stay `not_ported` under decision 3's rule ("what no solve reads is not
    ported") with the caller search as evidence, so no spec amendment now; `String(e)` under decision 22 by the same
    kind of search.
  - **For the reviewers to test:** the stage-row names and the verdicts of 45 never-called functions, which are the
    implementer's judgement under proof 14's rubric, and the new `(never called)` coverage block, which closes the hole
    that V8 reports only compiled functions.
- **272. Node 9's drawing's move (6de62b7, feature/demo-drawing-public, e3df45a..6de62b7) goes to both reviewers,
  unbuilt, with `check: PASS` on a clean commit; the safety reviewer is asked to prove the pictures byte-identical by
  reading.**
  - It makes five headers public under demo/drawing/include/skeleton_solver_demo (`element_class.h`, `edge_class.h`,
    `element_colour.h`, `page_colour.h`, `report_lines.h`) and builds the style sheet at runtime from the colour
    getters; the implementer's four readings of the old style sheet (the plain and failed fills, the `mark` colour, the
    ink) are the riskiest points for a picture byte.
  - **One deliberate behaviour change:** `classify_interior_edge` indexes the previous edge by `record.edge_id` through
    `find_index`, so an invalid id gives "not previously targeted" and no undefined behaviour.
  - **No tests were added, as briefed;** whether the public functions' coverage through the pictures alone meets SF.R15,
    or direct rows are needed, is put to the safety reviewer, and the lead rules on its finding.
- **273. The drawing's move, safety review cycle 1, is in (6 findings, 2 unconfirmed, all coverage): the pictures are
  proved byte-identical by reading, and the revision waits for the style report.**
  - **Cleared by the reviewer:** `make_style_sheet()` produces the old literal text exactly (rule order, `rule_end`, the
    `path.outline` rule's `;stroke:none}`, lowercase hex, six-digit padding, all ten class colours and both region
    fills), `make_background_fill()` gives `fill="#ffffff"`, `classify_interior_edge` reproduces every branch of the old
    code, name lookup after the move resolves (ADL for `spell`), and no other target lists the moved sources.
  - **F1, F3, F4, F6 accepted:** direct rows for `classify_interior_edge` (the seven the reviewer lists), `get_colour`
    and `get_region_colour` (all ten classes and both region fills), the whole style sheet (against the full expected
    text, or per rule), and one row for the page's background fill (`fill="#ffffff"` and `<style>`).
  - **F2 ruled:** an invalid id (negative, or at least `before.size()`) yields `newly_targeted`, a defined behaviour
    that the public header's comment states and two rows pin (a negative id and an id beyond `before`).
  - **F5 upheld, by removing the branch:** `make_colour_text` pads with a fixed-width conversion that has no padding
    branch, so no branch is left that no input reaches.
- **274. Node 10 is split into 13 units (Saved/Reviews/feature-standalone-solver/node10-offsets-units.md); the lead
  rules the questions that are his and puts the split to the user before any unit is dispatched.**
  - **The units:** G1 target, errors, checks and environment (creates `skeleton_solver_geometry`, adds `pi` to
    `tolerance_constants.h`, closes on `verify all` because it adds an environment check); G2 the `atan2` port; G3 strip
    types and measures; G4 node times (builds only after node 7's unit 2 merges); G5 offset projection; G6 faces; G7
    clip and tile union; G8 street runs; G9 corner correction; G10 `compute_strips`; then three proof units: G11 the
    reader and digest, G12 the suites and known reds, G13 parity. Ten sources carry a fusion probe; `geometry_checks`,
    `geometry_environment` and `node_offsets.cpp` carry none.
  - **Q9 ruled:** a fusion probe joined into the geometry environment check does not call for `verify all`, as for node
    7's unit 2 (SSC.D231's reading of SSC.D208): only G1, which creates the check, closes on all fifteen.
  - **Recommendations accepted by the lead:** the `atan2` vectors must hit the two places where V8's `atan2` differs
    from netlib 5.3 (the 2^-29 to 2^-27 cutoff band, and the `k > 60`, `x < 0` branch), by adding those inputs to the
    `boundary` group or counting them in the exporter, since SSC.D268's re-check is real only if they do (the node 10
    data unit gets this in its revision); and SSC.D251's eleven rules extend to node 10's units, with decision 45
    overriding its tolerance-header rule.
  - **Four collisions the spec does not cover, for the briefs:** the unity build would redefine a second `pi`, `tiny` or
    `zero` (and `atan` beside `::atan`) in `skeleton_solver::detail` from the fdlibm port; a test file named
    `tests/geometry_checks.h` would shadow `solver/src/geometry_checks.h`; the smoke check in `tests/CMakeLists.txt`
    reads only the core target's sources, so G1 extends it; and the DIFF-06 amendment and DIFF-69 row are not in the
    difference register yet, a notes edit that goes with G1.
  - **Dispatch waits for the user:** the lead recommends G1 first, then G2 and G3 cut from G1's draft, G4 after node 7's
    unit 2 merges.
- **275. Node 8's first-pass spec (630c40c, docs/holed-solver-spec, proposed) and its 23-item seam report are in; the
  lead rules the seam items that change only node 7's text, so units 13 to 18 can be briefed, and leaves node 8's own
  questions to the user.**
  - **The spec:** two files (holed-solver-decisions.md, 436 lines, 48 decisions, declarations marked "to confirm against
    node 7 units 15 to 18"; holed-solver-proof-decisions.md, 201 lines) and the report, listing what node 8 ports
    (`step-driver.ts`'s several-ring branch, `algorithm-complex-cases.ts`, `whole-events.ts`, `vertex-event.ts`'s
    `crossRingRuns`, `gapDirection`, `wallFacingGap` and `bisectionsForMergeOnWall`, `linkMergeGapOnWall`, all of
    `flat-rings.ts`, `ring-components.ts` and `holed-guard.ts`) and what no solve calls (`checkSharedParents`,
    `linkInitialRing`, the two primary-bisector lookups, `loopNeighbours`).
  - **The data it needs is small:** 357 holed cases are already committed; three new families (about 0.3 MB,
    unmeasured): `holed_exhibits` (10), `holed_specimens` (16) and `holed_branches`; 71 of the 336 sweep cells have
    trouble (29 refused by name, 7 blocked by the guard, 5 with an unculled self-loop, 30 complete with a causality
    violation).
  - **Ruled, applied by an Opus spec job:** S1 to S8, S10 (wording only), S13, S15, S17 to S20 and S23 amend node 7's
    events and single-loop specs and the unit plan; the chief changes are a placement variant and optional third front
    on `whole_merge`, a `bear_whole_merge` dispatch that unit 18 calls, runs, gaps and `bear_gaps` declared in
    `vertex_event.h`, unit 18 writing upstream's eight layer phases as named calls, and `order_child_steps` typed for
    components.
  - **S23 is a standing warning, not an edit of code:** node 6's `is_degenerate_ring` tests `<` where upstream's ring
    components test `!(>)`, and the causality rate's antiparallel test is a different expression from
    `wallsAreAntiparallel`; neither is consolidated, since results differ at the bar and on NaN.
  - **Left to the user:** S9 (the mapping of a failure kind to a diagnostic kind), S21 (node 9's frame check), the 21
    appended failure kinds, keeping the `several_rings` name, the `plan_node` pun exception, and the proof spec's three
    questions (notes for 42 sweep cells, K2 and fuzz 199 red, the exporter computing moved specimens).
- **276. The drawing's move, cycle 1, is ruled: the safety (6, per SSC.D273) and style (10, none unconfirmed) reports go
  to one fresh implementer on feature/demo-drawing-public.**
  - The safety rulings of SSC.D273 stand (direct rows for `classify_interior_edge`, `get_colour`, `get_region_colour`,
    the style sheet and the background fill; an invalid id yields `newly_targeted`, stated and pinned; the padding
    branch removed); all ten style findings are accepted as reported.
  - The new rows may change no production behaviour and no picture byte; the verifier holds `dev.py render`'s 93 files
    byte-identical before and after, then runs the sanitised loop.
- **277. Node 7's unit 2 (feature/solver-wall-time, 1aa07e2) is merged into the arc branch on the verifier's record:
  4,627 passed, none red, on `windows_clang_sanitised` with clang 22.1.8.**
  - **The record the lead read:** tree 1aa07e2 clean before and after; `test: PASS`,
    `windows_clang_sanitised: PASS 4627 passed, red: none`, equal to the expectation (4,541 plus unit 1's 27 plus unit
    2's 59); the output has no `error:`, `warning:`, `FAILED` or `Traceback` line (a five-line file, as the tool does
    not echo compiler output); `build/windows_clang_sanitised/pictures` holds 93 `.svg` files (60 `single`, 12
    `weighted`, 21 `holed`). The verifier did not print or check the 86-row `skeleton.solve_stages.` count, which the
    previous verifier's record at dece114 gave as 86 and the fix did not change.
  - **What the figure does not cover:** `verify`'s other closing presets (`windows_msvc`, `linux_gcc_fma`), and the
    unit's own `tooling` need (none: no script changed); the node's gate runs everything (SSC.D208), and the
    fifteen-preset runs wait for the merged tree.
  - **Findings of the review that stand as the record of the unit:** every safety and style finding answered fixed, bar
    safety F6 (declined: ids of a solver-built graph are trusted by contract, SSC.D262) and style F30 (rebutted: the
    formatter rewrites the probe layout).
- **278. Node 7's data, cycle 2, is ruled: the safety (4, one unconfirmed) and style (26) reports go to one fresh
  implementer, and this is the data's last review cycle: the verifier's `oracle check` follows.**
  - **The reviewer's checks:** cycle 1's F1 to F5, F7 and F10 hold; no ported function falls through the coverage (the
    delegate's own script listed every function literal V8 did not report: each is nested in a never-called named
    function or in a zero-count range, bar tslib's `__importStar`, and the 45 `never` entries match the unreported named
    functions exactly).
  - **F1, F2, F3 accepted; F4 (unconfirmed) upheld in a narrow form:** the exporter calls `checkWavefront` at every
    boundary for the coverage session only and asserts no breach on the corpus's clean runs, recording no new field; the
    three functions leave the reviewed list. The `String(e)` citation moves to decision 23.
  - **The stale unit-plan text** (units 4 and 7 saying "port the value of" `makeOffsetDistance` and
    `sourceOffsetDistance`) contradicts decision 3; the plan is amended with the seam changes (SSC.D275).
  - All 26 style findings accepted, including two cycle-1 re-raises (the threaded identity function, and the duplicated
    `ringsOfWavefront` comment) fixed by structure, not by comment.
- **279. Node 7's units 3 and 4 (97d0e13, feature/solver-links-arrivals, e3df45a..97d0e13) go to both reviewers,
  unbuilt, with `check: PASS` on a clean commit; the expected figure is 4,634 passed, none red.**
  - It adds `orbit.h` (`find_orbit<Next>`, a constrained template), `wavefront_links.{h,cpp}` (events §1's nine
    functions) and `arrivals.{h,cpp}` (`arrival_order` and eight functions), one fusion probe (`arrivals_avoids_fusion`;
    `wavefront_links.cpp` and `orbit.h` have none) and 66 stage rows (28 `links`, 38 `arrivals`).
  - **A point for unit 5's brief, ruled now:** `link_initial_rings` does not grow `state.wavefront`, where upstream's
    `openWavefrontSlot` does; unit 1 sizes `wavefront` as long as `graph.edges`, so unit 5's `create_bisector` pushes a
    slot whenever it pushes an edge, and the brief states it; the safety reviewer is asked whether code and spec agree.
  - **The unit plan's "included through `solver_state.h`" for `wavefront_links.h` is superseded:** unit 1's header
    includes only `wavefront_link_types.h`, each caller includes `wavefront_links.h` itself, which is the cheaper
    compile cost.
- **280. Node 7's seam is made ready for node 8 (953bc78), and the lead rules the five items the amendment left open;
  units 13 to 18 may now be briefed when their dependencies merge.**
  - **The amendments:** `find_or_add_node` is declared in `graph_edits.h` (S18); node 7 decision 4 and §4 say node 8
    narrows the `several_rings` refusal to a step holding a ring of fewer than three bisectors, as upstream keeps it
    (S10); decision 7 records where the holed guard sits (S13); proof 9's soundness rule is "connected, reaching every
    exterior node, cycle rank equal to the hole count" (S15); `vertex_event.h` declares `merge_run`,
    `find_contiguous_runs`, `make_merge_gaps` and `bear_gaps` (S3); `whole_merge` is
    `{merge, placement, optional third_front}` with `meeting` always empty on node 7 (S1) and `bear_whole_merge` is the
    layer's only way to bear a whole merge (S2); `order_child_steps` takes `child_group` (a ring, or node 8's component)
    and `find_children_of_one_ring` is declared (S7); `make_vertex_at_offset` joins `split_validation.h` (S17); events
    63 lists upstream's phases as named calls (S5, S6, S8), 64 and 71 say "on a step of one ring" (S4, S20); S23 is a
    standing warning in events §3.
  - **The writer's roster cost:** it merged five roster blocks in events §1 (no declaration changed) to stay under 500
    lines, and the unit plan (untracked) is amended for units 1, 6, 14, 15, 16, 17 and 18.
  - **S19 ruled: the struck-piece helper stays file-local in `layer_links.cpp`** (with `cutSegment`), where node 8's
    `link_merge_gap_on_wall` lands; declaring it would need a piece type with role types and five parameters, over the
    four-parameter limit, for no caller outside the file.
  - **S11 ruled yes:** unit 19 writes the several-ring branch of the driver as one replaceable statement, and its stage
    row is `driver.several_rings`. **S12 ruled yes:** a failure-kind `switch` has no `default`, so -Wswitch catches an
    added kind, as unit 1's `step_failure.cpp` does. **S16 ruled yes:** node 8 removes the 21 `several_rings` rows and
    the parity check's `awaiting` field, and units 22 and 23 register the holed rows from one list. **S22 ruled no:**
    the plan's list of unported sites stays as it is.
  - **Still the user's:** S9 (a failure kind's diagnostic kind), S21 (node 9's frame check), and node 8's own questions.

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
- **F103. Node 9's document unit at c2c2594 builds clean with LLVM 19.1.5 on `windows_clang_sanitised` but has one red:
  `skeleton.oracle_reader.outcome.changed_interior_edge_length` reports no difference where one is expected
  (tests/oracle_reader_outcome_tests.cpp:355); 5,811 passed against the expected 5,812, and the picture check did not
  run.** (a cpp-verifier's record the lead read, 2026-12-19)
  - The verifier's tree was clean before and after and the run lasted about 442 s; CTest passed 9 of 10 suites and
    `skeleton.oracle_reader` ran 1,628 tests, 1,627 passed.
  - **It is a defect of the new comparison or of its new row, since the row was added to answer safety F3 (a row for
    every compared field):** the manifest lists the row and marks no known red.
  - A fresh implementer finds which; the picture check, `tooling` and the closing `verify`'s three presets are all still
    to run on this unit.
- **F104. The red `skeleton.oracle_reader.outcome.changed_interior_edge_length` was a fault of the row and not of the
  comparison: the triangle case holds DBL_MAX as every interior edge's `length` at snapshot 0, so the row's
  `length.value += 1` changed nothing.** (an implementer's diagnosis of a verifier's red, read by the lead, 2026-12-19)
  - tests/oracle/cases/single/triangle.case lines 45 to 47 hold 1.7976931348623157e+308 there (the length sentinel), and
    DBL_MAX plus one is DBL_MAX, so `compare_interior_edge` (graph_comparison.cpp:60, through `compare_value`) correctly
    reported no difference.
  - The fix a69bba2 assigns `length{1.0}`, a value that differs, and keeps the row's expectation (exactly one line); the
    implementer read all 49 sibling rows against the triangle's actual values and found each changes a value.
  - **A row that adds to or scales a `length` of a sentinel-bearing case has the same fault:** rows set an absolute
    finite value.
- **F105. The oracle is pinned to one runtime and platform by design, so no second-platform comparison is possible
  without a deliberate change: `toolchainRefusal` returns `runtime` unless Node, V8, platform and arch all equal
  tools/oracle/pins.mjs's `RUNTIME` (Node 24.6.0, V8 13.6.233.10-node.24, win32, x64).** (a read-only measurement
  delegate, read by the lead, 2026-12-19)
  - The WSL Ubuntu distro has no Linux Node: its `node` is the Windows pnpm-managed Node 22.0.0 (V8 12.4.254.14-node.10)
    reached by interop, and the pinned Node 24.6.0 is the Windows one; `qemu-aarch64` is in Ubuntu but there is no ARM64
    Node.
  - So the TypeScript standard has been one platform's, by the oracle's own guard, and nothing on file compares it
    elsewhere; Core's arithmetic and `sqrt` are fixed by ECMAScript, while `Math.hypot` and, from node 10, `atan2` are
    one V8 build's.
  - A measurement needs a Linux x64 Node 24.6.0 (or an ARM64 one for the existing qemu) installed by the user, and a
    scratch copy of the oracle with the runtime guard relaxed, kept outside the repository; the committed guard stays.
- **F106. Most of the verbose numerical machinery serves determinism or type safety, not parity, so most of it does not
  come down at node 12; what node 12 removes is mostly which expression or comparison stands at a site, and the
  inventory counts about 157 rows, roughly 94 parity-only, 28 determinism, 19 both and 16 type-safety or logic rules
  (the delegate's own count, unchecked).** (a read-only inventory delegate
  (Saved/Reviews/feature-standalone-solver/scaffolding-inventory.md), read by the lead, 2026-12-19)
  - **Stays after node 12:** the guard, the per-source fusion probes, the ARM64 scan and unity probe, the out-of-line
    rule (numeric 26), the ban on standard templates computing on doubles, bit reads to classify NaN and infinity, the
    owned `hypot`, exponent and sort, no floating-point code in public headers, strong types and pun checks. Most of
    their rows rest on measurements (F14, F17, F20, F27, numeric 22 and 28).
  - **Four constructs split:** `hypot` (owning one is determinism, V8's algorithm is parity), the exponent (owning one
    is determinism, inferred; its 19 runs of V8 thresholds are parity), the sort (defined for any predicate is
    determinism, V8's insertion rule below 64 items is parity, the merge from 64 items is determinism) and iteration
    order (determinism is determinism, insertion order is parity).
  - **Deletable at node 12:** the exponent table (derivation, not run: one threshold 0x6a09e667f3bcd), the sort's
    insertion branch, `compute_hypotenuse` in Core (F27: 0 of 10,121 results changed by the plain root of squares, 2.07
    against 4.54 ns), the observable memo, the two spellings of one rate, and sort-then-take-first where a minimum scan
    would do.
  - **Evidence is uneven:** most parity rows cite a rule showing bits can differ; only F27, the sort measurements in
    numeric §5, F10 D5 and F23 measure how often output moves.
  - **CSAFE.R16, R17, R18's exception and R19 name the TypeScript in their text**, so a standing skill carries
    scaffolding whose reasons need restating at node 12.
- **F107. The promise "the same bits on every supported platform" may have a hole at NaN: a NaN made by arithmetic is
  0xfff8... on x64 SSE and 0x7ff8... on AArch64, only a NaN made by a helper is pinned (numeric 12), and the tests count
  any NaN as equal to any other, so they cannot see it (inference: not run).** (a read-only inventory delegate,
  inference from the code it read, 2026-12-19)
  - A public field can hold NaN: node 7's events 14 lets `max_offset` do so, and numeric 37 and proof 12 treat all NaNs
    as equal.
  - If the inference holds, scope 47's promise needs one of two ruled changes: canonicalise a NaN in every public
    output, at the cost of a check, or state the promise as "the same bits, any NaN payload excepted". The user rules
    which.
- **F108. Upstream emits a negative zero only in an edge's basis vector, and normalising it to +0 changed no downstream
  result in anything run: 3,635 `-0` tokens in 280 of the committed case files, every one in `edges[].basisVector` (y
  3,488, x 147), none in a position, interior-edge length, `maxOffset`, normalisation, loop map or weight.** (a
  read-only measurement delegate (Saved/Reviews/feature-standalone-solver/negative-zero-measurement.md), read by the
  lead, 2026-12-19)
  - **Inputs:** 0 `-0` tokens in the input records of the committed cases; the boundary data holds 7 deliberate `-0`
    inputs (5 normalisation, 2 weight_door) that are refusal tests.
  - **Part B(1):** of the 1,071 cases, 714 have no holes; 712 solved and 2 were refused, and all 714 re-solved with 0
    differences in graph, snapshots, diagnostics, completeness, normalisation, loop maps, weights and refusals. A live
    result carries `-0` in 235 of the 712 solved cases (160,845 tokens across the final graph and every snapshot), all
    in basis vectors. Flipping every `+0` input coordinate to `-0` (201 coordinates in 46 cases) also gave 0
    differences.
  - **Part B(2), recursion:** the delegate mirrored `subdivideRecursively`'s driver (it matched the real function bit
    for bit in all 1,080 runs: 180 single-loop polygons, 6 three-level configurations each, 55,662 nodes) and found no
    `-0` anywhere in the trees; the 0 differences there are vacuous, because strips and rings carry no basis. Weighted
    and holed cases were not run through recursion (it takes one ring and no holes), and the `boundary/` and `numeric/`
    data got no split.
  - **Where it could still matter:** a basis vector is a direction, the one place a sign of zero selects a side of
    `atan2`'s branch cut, so a host calling `atan2` on a public basis would get angles 2 pi apart for one geometric
    direction; node 10's own `compute_direction_angle` takes position differences, not the basis.
- **F109. The vendored GoogleTest is byte-identical to a fresh download of the recorded commit: all 37 vendored files
  (36 under `include/` and `src/` plus LICENSE) match by SHA-256, none differ and none exist only in the vendored
  copy.** (a read-only comparison delegate (Saved/Reviews/feature-standalone-solver/googletest-comparison.md), read by
  the lead, 2026-12-19)
  - The recorded commit is `52eb8108c5bdec04579160ae17225d66034bd723` (40 characters), found in
    Notes/core/foundation-decisions.md line 278 and the journals; `git ls-remote --tags origin v1.17.0` agrees, and the
    shallow fetch's `FETCH_HEAD` equals it. The vendored directory holds no provenance note of its own.
  - **Not compared:** git history objects (working-tree bytes only), and the 114 files of `googletest/googletest/` that
    are not vendored (CMakeLists.txt, README.md, cmake/, samples/, test/), which the delegate did not assess for the
    build.
  - SSC.D143 prints the hash with a stray extra `0` (41 characters); it is a typo.
- **F110. Node 10's belief is confirmed: V8 13.6.233.10 implements `Math.atan2` with `v8::base::ieee754::atan2`
  (src/base/ieee754.cc, line 1228), adapted from fdlibm under Sun's permissive notice, and never calls the C library's
  `atan2`; but V8's variant is FreeBSD's, not netlib's 5.3, and it needs V8's `atan` too.** (a read-only research
  delegate (Saved/Reviews/feature-standalone-solver/atan2-source-and-licence.md), read by the lead, 2026-12-19)
  - **Chain:** the builtin `MathAtan2` (math.tq) calls `Float64Atan2`, which on x64 becomes
    `ExternalReference::ieee754_atan2_function`, `base::ieee754::atan2`; TurboFan's constant folding calls the same
    function; Node 24.6.0 reports V8 13.6.233.10 and its deps/v8/src/base/ieee754.cc is byte-identical to the tag's
    (only the x64 generator was read).
  - **Notice:** the file head says "adapted from fdlibm" and carries Sun Microsystems' 1993 notice ("Permission to use,
    copy, modify, and distribute this software is freely granted, provided that this notice is preserved"), then
    "modified significantly by Google Inc. Copyright 2016 the V8 project authors"; V8's LICENSE is BSD 3-clause.
    Carrying both texts in THIRD_PARTY_NOTICES.md, naming `src/base/ieee754.cc` at V8 13.6.233.10, is the safe course
    (the two-layer reading is the delegate's, and it is not legal advice).
  - **Bits:** V8 and FreeBSD add `m &= 1` in the `k > 60` branch, which netlib 5.3 lacks, so V8 differs from netlib's
    bits for |y/x| > 2^60 with x < 0; V8's `atan` cutoff is 2^-27 as FreeBSD's (netlib: 2^-29), expected to round the
    same but not proven. V8's other edits (renaming, `bit_cast` word extraction, `volatile` constants, `-z` for a
    sign-bit flip) change no bit.
  - **Contraction:** V8's and Node's build files set `-ffp-contract=off` only for s390x and ppc64 (and non-clang
    riscv64); nothing for x64 or arm64, so the port compiles this code with contraction off.
  - **For node 15:** `ieee754.cc` also holds `log`, `sin` and `cos` under the one notice, but with
    `V8_USE_LIBM_TRIG_FUNCTIONS` (on in V8's GN build under clang) `sin` and `cos` can fall to glibc's LGPL copies at
    runtime; no match for that macro was found in Node 24.6.0's gyp files, which suggests fdlibm, by inference from
    absence only; node 15 checks on a real Node.
  - **Not verified:** a running Node 24.6.0's behaviour, other code generators, the `atan` cutoff's effect on any bit,
    netlib's `s_atan.c` header text, the notice's legal sufficiency.
- **F111. The oracle reproduces the committed `tests/oracle` byte for byte under Linux x64 Node 24.6.0 (V8
  13.6.233.10-node.24): every data set matches, so the TypeScript standard is the same on Windows and Linux for this V8,
  on x64.** (a read-only measurement delegate (Saved/Reviews/feature-standalone-solver/oracle-second-platform-linux.md),
  read by the lead, 2026-12-19)
  - **Result:** cases (case and trace files) 2,140 of 2,140, numeric 200 of 200, boundary 356 of 356 and the two root
    files (`index.txt`, `numbers.txt`) all MATCH by SHA-256 on two fresh exports (the plain `emit forward` and the
    `first` export of the full `check` run). The `check` run's forward and reverse exports, determinism comparison,
    `--jitless` numeric and boundary exports and `prove` ("proved 1071 cases") passed. There is no separate solve-data
    directory under `tests/oracle` on the arc branch.
  - **The scratch copy relaxed two guards only:** the platform and arch comparison in `isPinnedRuntime()` (the Node and
    V8 version comparisons stay) and the `dirty` test (`upstream_checkout.mjs`; from WSL git reports all 827 tracked
    files of the Windows checkout as modified because that checkout has `core.autocrlf=true`; the oracle reads blobs
    through `git ls-tree` and `git cat-file`, not the working tree, and the `wrong_commit` check stayed). The 5 failures
    of `oracle.test.mjs` (122 passed) are the self-tests of exactly those two relaxed checks (one `runtime`, four
    `dirty`).
  - **What it does not show:** ARM64 (no ARM64 Node exists here, though `qemu-aarch64` does), another V8 version, or the
    Math functions beyond `hypot` that nodes 10 and 15 will use (their vectors are node 10's data unit); the committed
    guard and data are untouched, and `oracle export` was not run.
- **F112. Node 7's unit 2 at dece114 builds clean on clang 22.1.8 (no compile or link error, no warning in the log) but
  has one red: `skeleton.solve_stages.causality.offset_later_target_is_clean` reports one violation where it expects
  none (tests/solve_stages_causality_checks.cpp:35); 4,626 passed against the expected 4,627 and none red, the picture
  check passed with 93 `.svg` files, and the manifest has the expected 86 `skeleton.solve_stages.` rows.** (a
  cpp-verifier's record the lead read, 2026-12-19)
  - The other 85 rows of the suite pass, which includes all 10 rows added for the safety review and every
    denormalisation row.
  - **It is a fault of the code or of the row, not found yet:** a fresh implementer names the single violation the code
    reports and rules which side is wrong against node 7 decisions 33 to 40 and upstream's `causality-check.ts`; the row
    is never weakened.
- **F113. Unit 2's red row `offset_later_target_is_clean` was a fault of its scene, not of the code: the hand-built 2x2
  square put node 5 at (0.6, 1.5), only 0.5 from the top wall, so the clearance oracle correctly reported one violation
  of magnitude 0.1 (reached 0.6 against standing 0.5, plus the floor 1e-6, decision 36), while the offset oracle
  correctly reported none.** (an implementer's diagnosis of a verifier's red, read by the lead, 2026-12-19)
  - Every other offset row has a target at x of 0.5 or less, no farther than the top wall's 0.5, which kept the
    clearance oracle quiet; this row alone exceeded it.
  - The fix (1aa07e2) moves node 5 to y = 1.25, so wall 0 stays its nearest wall for any target x up to 0.75, and only
    the offset oracle can speak; no `solver/` file changed and the manifest is unchanged. The implementer traced the
    weighted scene by hand and found no fault; the exterior-target scene passed in the record and was not re-traced. The
    lead's check is the verifier's rerun, expected 4,627 passed, none red.
