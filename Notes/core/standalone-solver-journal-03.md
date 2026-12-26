---
title: "Standalone Solver: Session 3 Journal"
type: workflow
area: core
status: active
date: 2026-12-18
record_of: [standalone-solver-vision.md, standalone-solver-roadmap.md, standalone-solver-scope-decisions.md]
---

# Standalone Solver: Session 3 Journal

**Superseded as head by [session 4](standalone-solver-journal-04.md),** closed at the user's choice to wrap session 3 at
a quiet point, not a compaction on 2026-12-18 with decision 165 and finding F76. Continues [session
2](standalone-solver-journal-02.md). Decisions continue at 123 and findings at F61, cited project-wide as SSC.D123 and
SSC.F61.

## Reading order for a fresh context

1. §2, §4 and §5 below, then §3 for the operational manual.
2. Earlier decisions and findings only where this journal cites them, each with `journal.py show <id>`. **Do not read
   any journal end to end**, this one included.

## 1. The arc's charter

Convert the UE C++ straight-skeleton package into a standalone, MIT-licensed C++20 library with a host-free demo (SSC.D1
to SSC.D4). The vision is standalone-solver-vision.md, the scope is standalone-solver-scope-decisions.md and the route
is standalone-solver-roadmap.md, all beside this journal.

## 2. State as at bootstrap

**Measured at the close of session 3, 2026-12-18, by verifiers' records the lead read (the lead re-ran nothing
itself).**
- **Branch:** feature/standalone-solver, nothing pushed or merged to main. The last verified tree is 819d714 (SSC.F71);
  later commits are journals and roadmap rows only.
- **Measured:** `check` PASS with findings 0 and the two real waivers; `tooling` PASS with 306 tests (SSC.F69, again at
  819d714); on `windows_clang_sanitised` `configure`, `build` and the unfiltered `test` PASS with 26 tests and none red,
  smoke exit 0 (SSC.F68, SSC.F71). **No other preset has ever been built.**
- **Merged into the arc branch and verified:** node 1's unit 1 (the lint tooling), unit 2's jobs (a) the lint sweep,
  (b1) the build skeleton and library, (c) the dev.py operations, (b2) the pun check and smoke; node 5's vector exporter
  (200 files, 8,338,937 bytes, SSC.F63); node 6's exporter families (354 cases, SSC.F70) and node 6's approved spec
  (SSC.D148).
- **Nothing was running at the close.** Job (c2)'s revision landed (862c8f6 on feature/source-checks in
  Saved/worktrees/unit2-c2, SSC.F73) and all four parts of the first Opus audit landed (SSC.F72, F74, F75, F76, on
  Saved/worktrees/audit-1 pinned at 1d1f2ee, SSC.D165). Each thread waits for its ruling and fix cycle in §4, and none
  has started.
- **Specs:** foundation, lint (split out as lint-decisions.md), warnings and verification are implementing or approved;
  node 4, node 5, node 6 are approved; node 7's spec waits for node 5's first C++ draft (SSC.D163). Upstream is at the
  pin 206b78d9c5604c3f42eea67ad9ea30da7d26be00, unchanged.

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
   Run `journal.py brief`, `git status` and `git worktree list`, and re-measure before relying on this list. Open
   session 4's journal with the true reason: session 3 ended because the user chose to wrap at a quiet point, not by
   compaction. A subagent's cd does not persist, so briefs for worktrees give git -C and absolute paths (SSC.F57).
2. **The lead runs no probe and writes no script, prototype or measurement: it dispatches, rules, reviews and records**
   (SSC.D57, SSC.D121). **Never tell the user a session can close while an agent runs:** bring each to a safe stop and
   check the tree first.
3. **First, read what is waiting on disk** under Saved/Reviews/feature-standalone-solver/. (a) `unit-2-verify-4.md`: job
   (b2) on the merged head, the first unfiltered `test`, the smoke, the `try_compile` of the pun probes. (b) The four
   audit reports `audit-1-cpp`, `audit-1-lint`, `audit-1-operations` and `audit-1-oracle`: read only the count lines,
   `python Scripts/review.py unconfirmed <report>` and any rebuttals (arc-lead). (c) Job (c2)'s answers
   `unit-2c2-answers-1.md` and its commit on feature/source-checks (worktree Saved/worktrees/unit2-c2). If the session
   ended with an agent running, any of these may be absent or partial: a `.draft` file beside a report means that part
   is to be re-dispatched, and an audit part with no report is re-dispatched on the pinned worktree
   Saved/worktrees/audit-1 (detached at 1d1f2ee, range d736cb1..1d1f2ee, SSC.D165).
4. **If unit-2-verify-4 is green, dispatch node 4's first slice at once:** the public headers of headless-demo §1 and
   the oracle reader, decisions 4 to 14 and 43 as amended by SSC.D158, to a cpp-implementer in its own worktree cut from
   the arc head. If it is red, a repair loop: a fresh implementer, the record by path, then a rebuild.
5. **Job (c2):** verify its revision (check and tooling), merge feature/source-checks, then make the smoke-include check
   required in a follow-up commit, so a deleted or renamed smoke is a finding with a test (SSC.D164), then verify the
   merged head.
6. **Audit outcomes (SSC.D165):** an upheld safety or correctness finding blocks node 3's completion and any merge to
   main until fixed through the normal loop; node 3 completes after that. Everything after 1d1f2ee falls to the next
   audit.
7. **Unit 2's close is `verify all` on all fifteen presets** (SSC.D86): only `windows_clang_sanitised` has ever been
   built (SSC.F68). Take them in stages: the other Windows presets, then WSL Linux (GCC, clang, the FMA presets), then
   ARM64 under QEMU. Expect trouble at the ARM64 control-register assembly, at a bare `qemu-aarch64` emulator name that
   the WSL cache check refuses (job (c)'s note), at libstdc++ with the host macros defined before the standard headers,
   and in the smoke's fusion proof, which has power only on the FMA and ARM64 presets. Measure the concurrency bound at
   the first full run (verification decision 11): `verify` is serial until then. Then write unit 2's close entry. Unit
   3, the gate (foundation decisions 25 to 35 and 38, the planted probes, the pun probes' plants, the vendor host),
   follows, then the Opus audit over node 1.
8. **Nodes 4 to 7 (SSC.D158, SSC.D163):** node 4's first slice runs when (b2) is green. Node 5's C++ and node 6's second
   unit start when node 4's first slice merges, in parallel. **Node 7's decision spec is written by an Opus spec writer
   in its own worktree as soon as node 5's first C++ draft commits** (the user's ruling). Nodes 8 to 10 stay unplanned
   (SSC.D102).
9. **A merge to main** needs the audit's fixes, `verify all` and the gate at exactly the known-red list, and the user's
   agreement.
10. **The audit's operations part has landed (SSC.F72, audit-1-operations.md):** read it with the other three reports,
    then one ruling decision and one revision cycle for all four. Rule first on F1 (the ARM64 presets' emulator is
    refused by the cache check, so no ARM64 preset can configure: the spec needs a rule for a WSL emulator), F4 (verify
    must keep a FAIL and finish the later presets) and F7 (verification decision 10 still says parallel); F9 and F13 are
    the unconfirmed two.
11. **Job (c2)'s revision has landed (SSC.F73):** commit 862c8f6 on feature/source-checks (worktree
    Saved/worktrees/unit2-c2), unverified and unmerged. Rule on its four rebuttals and four interpretations (SSC.F73),
    dispatch a verifier on check and tooling on the merged head (it reports 344 tests; the last measured count is 306),
    merge it with --no-ff -n, then make the smoke-include check required in a follow-up (SSC.D164). The unmeasured
    quadratic call of `line_of` (once per hit) in lint_text_rules.text_findings goes to the lint audit's fix cycle.
12. **The audit's C++ part has landed (SSC.F74, audit-1-cpp.md):** five of its ten findings are unconfirmed, among them
    two predictions for presets not yet built, the MSVC smoke under `/w14668 /WX` with the SDK headers not external (F1)
    and `fp_contract` not restored by `float_control(pop)` on MSVC (F2): rule on all of them in the one ruling decision,
    and let the 15-preset close of unit 2 test F1 and F2 for real.
13. **The audit's oracle part has landed (SSC.F75, audit-1-oracle.md), and it is the one that changes committed data:**
    the numeric `fusion` vectors do not meet decision 31 (14 of 64 in one file differ under fusion; the check passes on
    every low-binade draw), and the branch-coverage check of decision 32 mostly asks only whether a function was called.
    Fixing it regenerates data under tests/oracle/numeric, so the user hears of any change in size (SSC.D113) before it
    is committed. A web-team implementer in its own worktree, from the audit report by path; the fixes are reviewed and
    verified like node 5's exporter.
14. **The audit's lint part has landed (SSC.F76, audit-1-lint.md), and with it all four parts are in** (SSC.F72,
    SSC.F74, SSC.F75, SSC.F76: operations 14 findings, C++ 10, oracle 14, lint 27, with 15 unconfirmed between them).
    Write one ruling decision over all four reports, then one fix cycle per area: lint (its decisions 80, 81 and 52 are
    false as worded, several stalls are quadratic, and a waiver can delete another's stale report), operations (ARM64
    cannot configure, a FAIL can be lost), C++ (MSVC presets, the `fp_contract` pop, `strong_value`'s `operator==`) and
    oracle (the fusion data and the branch check, which change committed bytes). The first three touch the arc branch's
    tooling and C++ and can run in parallel worktrees; the oracle fix is its own web-team job, and all four then go
    through review and a verifier like any job. Node 3's completion and any merge to main wait for the upheld findings
    to be fixed (SSC.D165).

## 5. Open items

Waiting on the user, none of it blocking:
- **The LLVM PATH entry:** the trial passed (SSC.F43). Removing the entry, then one watched Piste Perfect rebuild after
  signing in again, is the user's, and its result is unreported. The backup is D:/Backups/LLVM-mixed-2026-12-17 and
  winget holds a blocking pin (SSC.D65).
- **Further white papers to cite** (SSC.D28, SSC.F29) and **further additions to the vision** (SSC.D13).
- **Push and publication:** never without the user's word. The first push publishes the journals and the whole history,
  now with the oracle corpus and about 8.7 MB of numeric and boundary vectors (SSC.D16, SSC.D113).
- **Edits to CLAUDE.md, agent definitions and skills each need the user's approval** (SSC.D118): this session's applied
  patches were SSC.D125, SSC.D137, SSC.D141 and SSC.D158. Job (c)'s texts are applied; no patch is waiting.
- **A second GoogleTest download:** SSC.D143 allowed one fetch of 1.17.0 at 52eb8108. The vendored tree has been
  compared with upstream byte for byte on three files only, so a full comparison needs the first clone if it survives,
  or a second fetch, which the user must allow.

For the lead:
1. **Standing texts of SSC.F34 still to reconcile:** the source-of-logic wording, which is node 12's.
2. **Node 10's atan2 and node 15's log, sin and cos:** sources and licences unexamined (SSC.F34).
3. **Notices:** PNPOLY's and V8's notice obligations on a host's binary go into solver/THIRD_PARTY_NOTICES.md and node
   17's vendoring guide (SSC.F55, SSC.D115). PNPOLY's text is at Saved/Audits/session-2/pnpoly-licence.
4. **Sanitised VS clang cannot catch a C++ exception on this machine** (SSC.F40), cause unknown. No test may depend on
   catching one.
5. **Unmeasured:** every preset but `windows_clang_sanitised`, the unfiltered `test` until (b2)'s verification,
   `verify`, the concurrency bound, the FMA presets, the ARM64 assembly, and whether WSL's own filesystem builds faster
   (SSC.D86).
6. **Lint covers C++ alone** (lint decision 84): the JavaScript under tools/oracle has no linter (SSC.F63).
7. **Pun-check exemptions are global where their header is included** (`is_exempt<double, double>` exempts every double
   pair): node 4's real exemptions must be few and deliberate, and are reviewed as such.
8. **Upstream's root-floor reconciliation package is recorded open** (SSC.F22): node 11 gives its exhibits issue notes
   and failing tests.
9. **Node 17's spec** proposes computing a release's version bump by replaying the last tag's corpus and fuzz seeds
   (SSC.D49).
10. **Bit-exact parity is shown for primitives only** (SSC.F20, SSC.F54), never yet for a whole solve in C++.
11. **No godot-cpp build has been tried here** (SSC.F28), its licence is unconfirmed, and parcel-method patents are
    unsearched.
12. **The extreme-extent boundary is about 2^1022.5, not 2^1022** (SSC.F66): the exporter pins it by two rows, and node
    6's C++ stage must match upstream there.

## Decisions

- **123. The user, 2026-12-18: Helpers have two forms and none is an anonymous-namespace or static function: file-local
  helpers are declared at the top of their own .cpp in the module's named namespace with their definitions below, and
  shared helpers are declared in an internal header, the engineer choosing by judgement.**
  - The user ruled it on 2026-12-18, answering the lead's -Wmissing-prototypes question (SSC.F52, SSC.D117). Anonymous
    namespaces and static break unity builds, where two sources that define the same name collide as one redefinition,
    and solver/ is vendored into an Unreal plugin (SSC.D31). External linkage in a named namespace fails loudly in unity
    and normal builds alike, and flags probable duplication.
  - A file-local helper's declaration appears in its own .cpp alone. A second file or a test that re-declares it is a
    shared function and goes to an internal header (CT.R production test seams).
  - Declaring first satisfies the warning, which keeps catching an undeclared helper. Clang uses -Wmissing-prototypes
    and GCC, where that flag is C only, uses -Wmissing-declarations, so unit 2's warnings decision names both.
  - Unit 2's gate includes a CMake UNITY_BUILD compile of solver/, which also exercises SSC.D71's floating-point guard
    for real.
  - The cpp-style wording on helpers is a skill edit and waits for the user (SSC.D118). Until it is ruled, each C++
    brief states this rule.
  - **AMENDED by the user, 2026-12-18:** Helper names are as simple as the helper is, never padded to be unique: a
    collision between two simple names is the discovery that the helper already exists, and the author reuses or hoists
    it. An artificially specific name hides duplication and lets near-identical clones proliferate.
- **124. The helper-rule patch (unit-2-texts-helpers.patch, CPS.R72) goes back for one revision with four rulings, and
  is not yet put to the user for approval.**
  - The helper namespace is the library's `detail` sub-namespace (CPS.R63), the same one an internal header declares
    into, so the file-local and shared forms differ only in where the declaration sits.
  - The phrase "or a test" comes out of CPS.R72's shared form: a test that calls an internal helper is a production test
    seam (CT.R), and SSC.D123 says a test re-declaring a helper makes it shared, not that a test may use it.
  - The claim that external linkage "reports the collision in every build" is true only of equal signatures. A helper of
    the same name and a different signature is an overload in any build where both declarations are visible, as in
    unity, and the patch's CSAFE.R13 reason and CPS.R72 reason say so. The unity compile in unit 2's gate (SSC.D123) and
    review are what catch it.
  - Applying the patch makes Scripts/lint_samples.py disagree with CSAFE.R13: its CSAFE.R13 sample (line 459), the
    file-namespace entry (line 641) and the `detail::sample_tests_file` samples (lines 276, 305, 311) encode the old
    `_file` form. The lint change goes in the same sweep as the skill text, as unit 2's first job, and
    foundation-decisions.md's lint table is checked for a CSAFE.R13 row.
- **125. The user, 2026-12-18: The helper-rule patch is approved and applied: CPS.R72 helper-forms is added to cpp-style
  and CSAFE.R13 is reworded in cpp-safety, committed at 7bd9090 with `check` PASS.**
  - The user approved the patch on 2026-12-18 (SSC.D118's permission, for this patch alone). The lead applied it and
    reflowed one line past 120 columns.
  - The lint sweep stays open and is unit 2's first job (SSC.D124): the CSAFE.R13 samples in Scripts/lint_samples.py,
    foundation-decisions.md line 448's stale "file namespace's name" and `skeleton-mutable-static` extended to
    file-local `static` functions.
  - Each C++ brief still states the rule until the sweep lands.
- **126. The user, 2026-12-18: Unit 1's second revision is accepted on its two open points, and the spec follows the
  code: foundation §1 is amended so Refusal, bare_environment and the reach check live in programs.py, and shape F2 is
  answered in part with the family tables and LEFT_TO_REVIEW kept as two statements the test holds equal.**
  - The user agreed on 2026-12-18 to both, as the lead recommended (SSC.F60).
  - programs.py's purpose is running a program and Git, and the three pieces belong to it, so the cycle-breaking move
    leaves one cohesive module and not a grab bag. Foundation §1 had placed the environment and reach checks in
    toolchains.py.
  - The duplication in F2 is the check: safety F7 needs an expectation independent of the table, or the test compares
    the table with itself (SF.R17). The remainder of shape F2 is declined for that reason.
- **127. Decision 55's table is split to match LEFT_TO_REVIEW, and the work rides with the by-value fold (SSC.D122).**
  - Where a merged cell holds two remainders, each rule gets its own row: R8's is weight and R64's is privacy (LE.R21,
    CPS.R43). This is the lead's ruling on F60's second flag, which follows the code and was not put to the user.
  - The same delegate that folds the by-value list into foundation §1 and decision 55 makes the §1 amendment and the
    split, so each text is written once.
- **128. Commit c317bca is not accepted as it stands: it trimmed the reasons out of about a dozen approved decisions to
  fit 500 lines, and goes back for a revision that restores them.**
  - Lost reasons that matter: decision 9's "with the canary passing" and decision 10's "only a standard template shared
    by link order crossed that line, and no pragma reaches it" (what the guard cannot cover), decision 12's "decimals
    formatted under a changed mode were wrong", decision 50's "a Linux-only branch has no analysis beyond them",
    decision 57's "adds nothing while `new` is refused", decision 17's note that each notice arrives with its routine,
    and the lint-configuration sentence about a file one directory above that disabled both tools.
  - The by-value list's contents are stated twice, in the spec paragraph and in Scripts/value_parameters.py. **The
    module is the one source, and the spec says what the list is for, that it stops at two words and that it is cited by
    reviewers, and not what it contains** (LE.R1).
  - If the file still does not fit 500 lines with every reason restored, the delegate reports it and does not trim: the
    lint decisions then move to a spec of their own, which the lead rules.
  - The R8 and R64 rows reuse the checks of the cells they were split from, and the implementer verifies them against
    lint_samples.py. The implementer also splits the prototype's scanner out of the data module (the delegate's report).
- **129. Foundation-decisions.md may run to about 510 lines for now: no reason is trimmed and the lint decisions 45 to
  61 do not move to a spec of their own, because the schema's limit is "about 500", a warning and no error.**
  - The lead's "keeping to 500 lines" in SSC.D122's brief was stricter than Notes/_schema.md, which says above about 500
    the approver cannot review with confidence and warns over 500. The restore of SSC.D128 puts the file near 508.
  - A move would repoint five citations of those decision numbers (hooks/format-cpp.py, lint_proof.py, lint_samples.py
    twice, lint_waivers.py) and need a new spec approved. The split is still the right shape if the file grows again:
    the lint decisions are their own change reason (LE.R17), and node 1's unit 2 or 3 spec is the place to do it.
  - If `dev.py check` or `notes_schema.py check` fails on the length alone, the delegate reports and does not trim.
- **130. Node 5's vector exporter is dispatched in its own worktree, Saved/worktrees/node5 on feature/numeric-vectors
  cut from 6fc41e5, to a Sonnet general-purpose implementer under the standing web brief, beside unit 1's by-value lint
  rule.**
  - Its start edge is met: node 3 merged at 3b13242 (SSC.F58), the numeric spec is approved with no question open
    (SSC.D113), and SSC.D116 starts the exporter on that alone. The scope is decisions 29 to 35 and tools/oracle's
    `export` and `check`; the C++ readers and tests wait on unit 2 and node 4's first slice.
  - The standing-web-team skill is written around BuffDeck (`npm run verify`, Postgres reviewers), so this brief takes
    its implementer rules and the order of work only. Verification is oracle check and the oracle tests, named by the
    lead on each commit, and no Postgres reviewer applies.
  - **Before its review the lead registers the TS and TSAFE rulesets in Notes/meta/ruleset-registry.md**, which
    review.py needs to accept their citations here (open item 1), or reviews it with the style and safety reviewers'
    nearest rules named in the brief.
  - Its size is unmeasured: the brief asks for the figure by group and a stop above 9 MB (decision 35 estimates 7 MB).
- **131. The by-value rule at 88e35b7 is ruled on its interpretations and goes to review, with the spec amended by one
  sentence still to come.**
  - **Found types stay:** every `enum class` and every alias of a listed type or of a `strong_value` over one is on the
    list, because CSAFE.R25 names ids and `node_id const&` goes unseen otherwise. The paragraph of SSC.D129 dropped this
    when it stopped repeating the list's contents, so the spec's sentence is added, with pointers and the next limit.
  - **Pointers stay:** `T const*` for a listed T is refused, `char const*` and `char const* const` are exempt, and
    `int*` passes.
  - **`&&` is dropped as the implementer did:** a mutable reference passes, as D122 says.
  - **The per-file limit is accepted and stated:** the rule reads one file, so an alias declared in a header does not
    reach a source that uses it, and reviewers cover that case. A tree pre-pass in lint.py is not added now.
  - The implementer's parameter test (innermost bracket is `(`, then an optional name and one of `, ) = [`) is accepted,
    with `sizeof(int const&)`, `std::function<void(int const&)>` and `if (int const& r = f())` as known false positives
    for waivers.
  - The scanner takes lint_text_rules.py from 257 to about 320 lines and is left for the shape reviewer to rule on under
    LE.R17.
  - Review runs both reviewers on 6fc41e5..88e35b7 and checks that the second revision's answers hold (D122).
- **132. The user, 2026-12-18: The roadmap gains a "State of the nodes" table after its node list, with columns node,
  name, spec and status, state and blocked on, and the arc lead updates it whenever a node changes state.**
  - The user asked for it on 2026-12-18. It carries an "as of" stamp, and says the journals and each spec's `status` win
    where they disagree with it.
  - The schema leaves the roadmap's text unchanged when work goes out of order, and `notes_schema.py report` sees only
    nodes that have specs. The table is the one place that shows nodes 6 to 17 and what blocks them, so it is the lead's
    to keep current at each session's close, with §4's next work.
- **133. The TS and TSAFE rulesets are registered in Notes/meta/ruleset-registry.md (typescript-style and
  typescript-safety, both user-scope), so review.py accepts their citations on node 5's exporter, and the arc branch is
  merged into feature/numeric-vectors so that its worktree carries the registration.**
  - This closes the lead's open item 1 and meets SSC.D130's condition for review. The reviewers read review.py and the
    registry from the tree they review, so a registration on the arc branch alone would not reach the worktree.
  - A merge of the parent into a delegate's short branch is permitted by arc-lead's branch rules; the reverse, merging
    that branch into the arc branch, waits for its review loop, verification and the user's agreement to the vectors'
    size (SSC.F61).
- **134. Both reviews of the by-value rule at 88e35b7 are ruled: every finding of unit-1-shape-3 and unit-1-safety-3
  goes to a fresh reviser, the unconfirmed safety F7 is confirmed, and the scanner moves to a lint module of its own.**
  - **The split (shape F1) is accepted under LE.R17:** the scanner and its tests leave lint_text_rules.py and
    test_lint_text_rules.py for a lint_ module of their own beside lint_{files,source,text_rules,tidy}.py, and §1's
    roster gains its line. It differs from the static-state split declined in SSC.D119 because it reads an outside data
    module and has its own queue of false positives (SSC.D131).
  - **F7 is confirmed:** STRONG_ALIAS and the span pattern backtrack on odd source and stalled lint for 12 and 24
    seconds on probes. The patterns become linear, with a probe-sized sample that fails if they do not.
  - **The `char const*` exemption belongs in value_parameters.py with the list** (shape F4), whose docstring is
    corrected to match the code (F5). The patterns of safety F1, F3, F4 and F5 are fixed, with a sample for each.
  - **Two earlier answers no longer hold and are fixed here:** shape-2 F14 and F12's regressions (the old PRAGMA_ONCE
    and PATH_PART, and samples repeated word for word in the unit tests), and safety-2's F4, where read_flags accepts a
    string as a list of characters.
  - **The spec amendment of SSC.D131 is made in the same revision**: one sentence in decision 55's paragraph for found
    types, pointers and the per-file limit, and the new module's roster line, with the file staying near 510 lines
    (SSC.D129).
- **135. The user, 2026-12-18: The user's raw-pointer policy for internal code, stated 2026-12-18, is the standard the
  style rules are to be brought to: smart pointers own, references borrow what cannot be null, a smart-pointer reference
  borrows what can be null, and a raw pointer is for a public API boundary or for a case its author must justify without
  a small essay of commentary.**
  - The current rules are CSAFE.R2, R4, R5 and R6 on ownership, and CPS.R44, which permits a raw pointer parameter
    wherever null is valid, so it contradicts the policy and is to be replaced.
  - The justification belongs in lint_waivers.py, where a deliberate deviation is an entry and never a suppression in
    source (CLAUDE.md), not in comments.
  - Open for the user: what a nullable borrow is when its owner is a plain value in a container. The skill and lint
    edits wait for the user's approval (SSC.D118) and come as an unapplied patch.
  - The by-value rule's pointer behaviour (SSC.D131) is unchanged and not a raw-pointer policy.
  - **AMENDED by the user, 2026-12-18:** The open question is answered on 2026-12-18: a nullable borrow whose owner is
    not a smart pointer is a std::optional<std::reference_wrapper<T>>, where a standing sentinel or a smart pointer is
    not appropriate; std::optional<T&> replaces it when the library moves to C++26.
- **136. Node 5's exporter draft at 6832170 goes to a fresh reviser under both reports, with decision 30 read as
  forbidding a second source of expectations and not a check that an input has the property the spec requires of it.**
  - Every finding of unit-5-exporter-shape-1.md (29) and unit-5-exporter-safety-1 (7) stands. Shape F10 is confirmed,
    and so is the unconfirmed safety F5: decision 32 covers every fallback of the six modules' functions, not a
    hand-picked subset. Shape F9 and safety F4 are one defect and are confirmed.
  - **The reading of decision 30:** a check on an input may compute what the spec says the input must have, only from
    exact arithmetic or by observing upstream itself, and never by restating an upstream condition. Branch coverage is
    therefore observed from upstream, and the fusion group's operands are checked against an exact-arithmetic fused
    evaluation (safety F1, F2). A rebuttal must show that decision 32 or 31 cannot be met that way, and goes back to the
    lead and the user as a spec question.
  - The proof decodes tokens to doubles and compares bits (safety F3). The spec gains the sentence that `--jitless`
    evaluates 1,024 ulps each side in the threshold search with identical bytes, and one for the reading above, on
    decisions 17, 30 and 33.
  - The vectors' size is not touched: group counts stay as they are until the user rules on SSC.F61's 8.3 MB.
  - The arc branch is merged into feature/numeric-vectors again so that its journal carries these rulings.
- **137. The user, 2026-12-18: The by-value patch is approved and applied: CSAFE.R25's reason in cpp-safety is narrowed
  to the cases off the list, and the cpp-safety-correctness-reviewer's definition says a listed type's parameter is
  check's and never a finding.**
  - The user approved it on 2026-12-18 (SSC.D118's permission, for this patch alone). The lead applied it, reflowed the
    one line past 120 columns, and ran `check`: PASS, findings 0.
  - Node 1's unit 1 is closed at a3ce757 plus this docs commit: its reviews are answered (SSC.D134), its figures
    measured (SSC.F62) and its two text edits applied. No further review round is held, and the Opus audit of the node
    covers its range.
  - The by-value rule's wording is now in place before unit 2 writes the first C++ (SSC.D122).
- **138. Node 5's exporter revision at 84c6ae2 is accepted for verification, with its one rebuttal upheld: shape F8, the
  `--jitless` window, stays because decision 33 as amended by SSC.D136 makes the 1,024-ulp window part of the spec, and
  its threading was cut from six signatures to four.**
  - The reviser fixed everything else it was sent. Branch coverage is observed from upstream by V8 precise block
    coverage, with `Math.min` and `Math.max` spied for which operand each call returns. The fusion group is checked
    against an exact BigInt-rounded fused evaluation, and the proof decodes each token and compares doubles by bits.
    Group counts, the vectors' size and the corpus export are untouched.
  - Two things the reviser could not settle without running are for the verifier: whether the vectors reach every block
    of every covered function, which fails the gather loudly, and whether the new tests pass.
  - The verification runs `export` and then `check` on 84c6ae2 in its worktree, against
    D:/Coding/procedural-geometry-ideas at the pin, because `check` cannot compare vectors that do not exist. `export`
    writes tests/oracle/numeric/, which the lead commits after reading the record, as that is generated data and no
    source.
- **139. The first verification of node 5's exporter at 84c6ae2 is RED: `export` exits 1 with
  "weighted_rate_sum_rounding_bound: no arguments in its domain" from drawArguments (numeric_inputs.mjs:112), so no
  vectors were written and `check` did not run. The repair goes to a fresh implementer, who may run the numeric gather
  alone.**
  - The record is unit-5-verify-1.md. The tree and upstream's head match, and its note that upstream is "not clean" is
    wrong: oracle decision 2 allows untracked paths under the checkout's Saved/, and the export loaded upstream without
    refusing it.
  - **The gather alone (about 15 s, as the first implementer ran it) is permitted to the repairer only, as a smoke
    before it commits:** an unverified repair that fails the gather costs a verifier cycle each time. It never runs
    `export`, `check` or the package's tests, which stay the verifier's.
  - The repair is not sent back to review, since the findings of both reports are answered (SSC.D136, SSC.D138); the
    verifier reruns on its commit.
- **140. The user, 2026-12-18: The user's parameter and pointer discipline, 2026-12-18, sharpens SSC.D135: a type's
  members are never raw pointers, a nullable-borrow parameter is a function to split and not a form to bless, and a
  parameter is taken by value unless copying allocates, copying is deleted, the type is polymorphic, or its identity or
  mutation is the point.**
  - **Members:** CSAFE.R4 stands as written.
  - **Nullable borrows:** a parameter that might be absent is usually two functions, one with the argument and one
    without. The `std::optional<std::reference_wrapper<T>>` form of SSC.D135's amendment stays as the rare last resort,
    and `std::optional<T&>` at C++26.
  - **By value is the default for any parameter that is not a container,** with the four exceptions above. A
    never-plural parameter that seems too big to copy prompts an architecture question before a profiler. The by-value
    list (SSC.D122) is the mechanical, lint-enforced part for small types, and the broader default is a style rule that
    reviewers own, since lint cannot know a type's size or whether it allocates.
  - **The standard behind it:** Rust sets the modern standard on ownership, and where this language cannot enforce the
    rules they are still right: code that would not compile in Rust is mostly code not to write.
  - The patch of SSC.D135 is revised to carry all of this and goes back to the user unapplied (SSC.D118).
- **141. The user, 2026-12-18: The raw-pointer and by-value patch is approved and applied: CPS.R73 raw-pointer-policy
  and CPS.R74 by-value-default are in cpp-style, CPS.R44 is retired in place, and CSAFE.R4 points to R73.**
  - The user approved unit-2-texts-raw-pointers-2.patch on 2026-12-18 (SSC.D118's permission, for this patch alone).
    `check` PASS, findings 0, before the commit.
  - It delivers SSC.D135, its amendment and SSC.D140, including `std::shared_ptr<T> const&` beside
    `std::unique_ptr<T> const&` and the CSAFE.R25 caveat that a reference to an owner dangles if the callee can reset
    the owner.
  - **The lint rule for R73 and the helper sweep (SSC.D124) are not written, and no spec yet states them**: foundation
    decision 55's table has no row for either, so a spec amendment comes before unit 2's brief.
- **142. Two things stand before unit 2's brief and are ruled: a pragma split by a backslash is read as one line by the
  suppression rule, and the lint decisions 45 to 61 move to a spec of their own, with their numbers kept, in the
  amendment that states the new lint rules.**
  - **The pragma (SSC.F52, SSC.D117):** the suppression rule joins line continuations before it matches, so a split
    pragma is refused like an unsplit one, with a sample. It is unit 2's lint sweep.
  - **The split of foundation-decisions.md (SSC.D129):** the amendment for SSC.D124 (the helper sweep, the CSAFE.R13
    samples and `skeleton-mutable-static` over file-local `static` functions) and SSC.D135 and SSC.D140 (a text rule for
    CPS.R73) adds rows to decision 55 and would take the file past 512 lines. The lint decisions are their own change
    reason (LE.R17), so they move to Notes/core/lint-decisions.md with their numbers kept, foundation says where they
    went, and the five citations in tooling comments are repointed in the same commit.
  - **Unit 2 is sliced into three jobs and not one brief** (SSC.D84's scope is too large for one author): (a) the lint
    sweep and the new text rules, Python and no C++, which can start once the amendment lands; (b) the library, CMake
    files, presets, warning sets, vendored GoogleTest and first tests, the first C++ with builds; (c) the dev.py
    operations: configure, build, test and verify, decision 34's source checks and node 3's two operations. (a) runs
    beside the preparation of (b); (c) follows (b).
  - GoogleTest 1.17.0 at 52eb8108c5bdec04579160ae17225d660034bd723 is already approved (SSC.D78, SSC.D80); what is open
    is the download, which the user must allow.
- **143. The user, 2026-12-18: The steps of SSC.D142 are approved as proposed, and so is one download of GoogleTest
  1.17.0 at commit 52eb8108c5bdec04579160ae17225d660034bd723 from its GitHub repository into the vendor directory, when
  unit 2's job (b) starts.**
  - The user approved on 2026-12-18. The steps are: the pragma joined across line continuations, the lint decisions 45
    to 61 moved to Notes/core/lint-decisions.md with their numbers kept and the five citations repointed, unit 2 run as
    three jobs (a) the lint sweep and new text rules, (b) the library, CMake, presets, warnings, vendored GoogleTest and
    first tests, (c) the dev.py operations.
  - The download is of that commit alone, checked against the hash and committed unmodified under
    tests/third_party/googletest. It authorises no other fetch.
  - Node 5's vector exporter is merged into the arc branch at the merge commit of feature/numeric-vectors, after its
    verification (SSC.F63).
  - The next dispatch is an Opus spec writer for the amendment: the move and the new rules' decisions (the helper sweep
    of SSC.D124, a text rule for CPS.R73 and the static-function extension), since the R73 rule's detection is design
    work.
  - **AMENDED by finding SSC.F109:** The commit hash is 52eb8108c5bdec04579160ae17225d66034bd723 (40 characters): the
    text above has a stray extra 0 after d66.
- **144. The user, 2026-12-18: The user lifts SSC.D102's limit for node 6 alone on 2026-12-18, and node 6's decision
  spec is delegated to an Opus spec writer in its own worktree; nodes 7 to 10 stay unplanned.**
  - SSC.D102 held planning at node 5 so that nodes 6 to 8 and 9 would wait for concrete types. Node 4's approved spec
    fixes the public headers and reader, node 5's fixes the numeric foundation, and unit 1 has settled the tooling and
    verification for C++, so node 6's public types can be specified without rewrite churn.
  - The writer works on docs/boundary-public-types in Saved/worktrees/node6-spec, cut from the arc branch at 62f25a8,
    because the lint-spec writer commits in the main tree.
  - The spec must settle SSC.D97's extreme-extent squares and say what oracle data node 6 adds for the refusal kinds the
    corpus lacks (SSC.D70). A new refusal kind for extent is the user's to rule, and it is put to the user and not
    decided.
  - The lead approves the spec as a numbered decision, as the schema allows for a node of an approved roadmap, or puts
    it to the user.
- **145. The lint spec, Notes/core/lint-decisions.md at b5fc38b, is approved by the lead: decisions 63 to 85 stand as
  written, and the writer's open question is ruled: a type is never defined in a `.cpp` at namespace scope, which CPS.R9
  already says, and no new lint rule enforces it.**
  - Approval is the lead's, as the schema allows for a spec that traverses a node of an approved roadmap (node 1). The
    spec is `implementing` because its moved decisions 45 to 61 are built; decisions 63 to 85 are new and unbuilt. The
    notes check's one warning, that it depends on an unfinished foundation, is the dependency the brief asked for.
  - **The file-local class:** CPS.R72 gives a function's two forms, and a class defined differently in two sources is a
    silent one-definition-rule violation outside unity. CPS.R9 puts a new data type in a new header, so a file-local
    type goes to an internal header like a shared helper, and reviewers own the rule: lint's rule set stays as written
    (LE.R7 counts the system, and a seventh check for a rare case adds more than it removes). It is revisited if a
    review finds one.
  - Decision 83 states a decision the warning spec needs, to be made when job (a) is built: -Wmissing-declarations for
    GCC beside -Wmissing-prototypes for clang, in Notes/core/warnings-decisions.md and cmake/development_flags.json.
  - Foundation's `have_same_bits` taking `std::string_view` (the writer's §1 edit, from decision 72) is accepted as a
    consequence of that decision.
  - Job (a) of unit 2 is the implementation of decisions 63 to 85, the repointing of the tooling citations (decision 85)
    and the warning spec's amendment.
  - **AMENDED by decision SSC.D628:** File-local types are allowed, once the freeze lifts and the guidance is applied.
- **146. Both reviews of the lint sweep at c6d1cd4 are ruled: every finding of unit-2a-shape-1 (23) and unit-2a-safety-1
  (10) goes to a fresh reviser, a function-pointer member is a member and so unwaivable, and the two unconfirmed safety
  findings are decided as below.**
  - **F1 of both reports is confirmed and ruled:** `void (*cb)(int);` in a class body is `skeleton-raw-pointer-member`,
    which no waiver names, as SSC.D140 says members are never raw pointers. Decision 74's member test is read with the
    function-pointer pattern, so an array of pointers (`int* data[n]`) and a pointer to an array (`int (*table)[3]`) are
    members too. A class head that holds a parenthesis, such as `__declspec(dllexport)`, does not turn its members
    waivable (safety F8).
  - **Safety F9 (unconfirmed) is confirmed:** a backslash, then spaces or tabs, then a newline is spliced by GCC and
    clang (with a warning), so the suppression rule joins it as it joins a bare backslash-newline, with a sample.
  - **Safety F6 (unconfirmed) goes to the reviser to measure before any change:** lint fails any file the formatter
    would change, so `void(*cb)(int)` without a space may never reach the rule. If clang-format rewrites it, F6 is
    declined with that evidence for that spelling; the other misses of F6, `decltype(g())* p`, `int& (*cb)()` and
    `int (*table)[3]`, are fixed.
  - **The exemption of decision 73 is tightened to what it says (safety F2, F3):** a function a host calls, not any
    declaration with a `(` before an `=`. A variable such as `inline void (*hook)(int) = nullptr;` and a `typedef` of a
    function pointer are refused in a `solver/` header.
  - **The patterns are linear (safety F4, F5):** every quadratic shape probed becomes linear and joins the hostile
    PROBES. The keyword list of the function-pointer pattern is complete for C++ and not five words (safety F7).
  - **The duplication goes (shape F2 to F4):** one brace walk with one home, and one scan of `static` declarations
    shared by the two static rules, as decision 63 says.
  - The reviser keeps the four readings of SSC.D145's brief except as these rulings change them, and answers every
    finding on one line.
- **147. The user, 2026-12-18: The user rules option A for SSC.D97's extreme-extent squares, 2026-12-18: a square whose
  extent the normalisation cannot scale is refused by a new kind, `extent_out_of_range`, checked after upstream's own
  refusals.**
  - It is a deliberate deviation from upstream, which has no such kind: scope §1 and scope decision 21 are amended, a
    register row DIFF-68 is added, and the extreme-extent issue's test goes green on the refusal (node 6's decision 61).
    The kind joins the library's own kinds of decision 8, and node 4's change follows if decision 2's header needs it.
  - The lead's three corrections to the draft go with it: the `depends_on` edges to nodes 4 and 5 are removed (SSC.D116
    states the waiting in decision 65), and `findLoopConflict` as a public name and `groupLoopsByNesting` are assigned
    to node 13's sanitiser.
  - The spec stays `proposed` until the writer's revision is read; the lead then approves it as a numbered decision and
    merges docs/boundary-public-types.
  - **AMENDED by decision SSC.D613:** The limit tightens: a longest side outside 2^-256 to 2^256 is refused. The kind
    and the order stand.
- **148. Node 6's spec, Notes/core/boundary-decisions.md at a1f4292 on docs/boundary-public-types, is approved by the
  lead, as the schema allows for a spec that traverses a node of an approved roadmap, and its branch merges into the arc
  branch once the lint revision in the main tree lands.**
  - It carries the user's ruling on SSC.D97 (SSC.D147, option A: `extent_out_of_range`), amends scope §1 and scope 21,
    adds the register row DIFF-68, and removes the dependency edges to nodes 4 and 5 (SSC.D116). `findLoopConflict` as a
    public name and `groupLoopsByNesting` are assigned to node 13's sanitiser.
  - The lead found one contradiction before approving: decision 44 said the extent check ran after every refusal
    upstream makes, while decision 10 places it before the outline rules, which are upstream's refusals. The step order
    stands, as it is what refuses the extreme-extent squares as the new kind, and decision 44, the register row and the
    scope amendment now say so.
  - Unmeasured and left to the exporter's proof: the 2^1022 boundary row of decision 55 is inferred from decision 22's
    ceiling.
  - Node 6's three units wait as decision 65 says: the exporter's families can start now, since node 5's vector exporter
    is merged; the public headers and reader wait on node 1's unit 2 and node 4's first slice; the C++ stage waits on
    node 5's primitives.
  - The merge waits because a merge writes into the main tree, where the lint revision's implementer is committing.
- **149. The lint sweep's revision at 9b75fe9, with its spec corrections at a901c25, closes the review loop: 32 of 33
  findings are fixed and the one partial rebuttal, safety F6, is upheld for the no-space spelling, so no further review
  round is held and the first verifier runs.**
  - **Safety F6 is upheld for `void(*cb)(int)`, `int(*table)[3]` and `int&(*cb)()`**, on the reviser's own measurement:
    the project's formatter rewrites each to its spaced form, so lint fails the file as a format finding before the
    pointer rule reads it. The spellings `decltype(g())* p`, `int& (*cb)()` and `int (*table)[3]` are fixed.
  - The reviser's structure is accepted: one brace walk, `lint_scopes.segments_holding`; one `declares_function`; one
    static scan in Scripts/lint_statics.py. Lines past 120 columns in Python that no finding named stand, as Python
    layout is not owned by `check` (foundation §3).
  - Lint-decisions.md's decisions 64, 67, 68, 69, 73, 74, 77 and 80 now describe what was built (a901c25). Two
    behaviours have no decision that states them, `ATTRIBUTES` refusing a nested `[[` and the pointer patterns reading
    raw text, and they stay as code until a review asks for a sentence.
  - The verifier runs `check` and tooling on the head, whose code is 9b75fe9 and whose only later commits are this spec
    correction, journals and merges of the approved node 6 spec.
- **150. The user, 2026-12-18: Unit 2's job (b) is sliced and run with job (c) in parallel, as the lead proposed and the
  user approved on 2026-12-18, with two corrections: the manifest and the suite runner move into (b1), and decision 34's
  source checks move to a follow-on (c2).**
  - **(b1), the build skeleton and the library, in Saved/worktrees/unit2-b1 on feature/skeleton-build:** foundation
    decisions 1 to 22 and 37 to 39: the root CMake files and presets with the warning sets
    (Notes/core/warnings-decisions.md), the vendored GoogleTest 1.17.0 (the download approved by SSC.D143), the
    `solver/` tree, and the tests that prove the loop, with `tests/test_manifest.txt`, `run_suite.cmake` and
    `build_mode_check.h`. The `test` operation reads the manifest and the reports (decisions 29, 30, 41), so they cannot
    wait for (b2).
  - **(c), the dev.py operations, in Saved/worktrees/unit2-c on feature/dev-operations:** `builds.py` and `configure`,
    `build`, `test` and `verify` (decisions 40 to 44, 29, 30 and 41), and node 3's two oracle operations (oracle
    decision 53). Decision 34's source checks read `solver/` and CMake files that (c) will not have until (b1) merges,
    so they are (c2).
  - **(b2), after the first verified loop:** the pun check and its probes (decision 23) and the unity smoke target
    (decision 24). The gate and the vendor host are unit 3.
  - **Verification:** both branches go through both reviews and their loops, then merge into the arc branch, and one
    cpp-verifier runs `configure`, `build` and `test` on the merged result, on the sanitised Windows preset first
    (SSC.D86). That is the first C++ built in this repository.
  - `CLAUDE.md`'s command table and its "no C++ build yet" line change when (c) lands (decision 36): a patch put to the
    user (SSC.D118).
- **151. The user, 2026-12-18: Node 6's first unit, the exporter's families, index and proof with the committed data, is
  dispatched on the user's word, 2026-12-18, in Saved/worktrees/node6-exporter on feature/boundary-vectors, to a Sonnet
  implementer under the web brief.**
  - Its waits are met: node 5's vector exporter is merged (SSC.F63) and the one open decision of node 6's spec is ruled
    (SSC.D147). It delivers decisions 53 to 58 of Notes/core/boundary-decisions.md and the first unit of decision 64:
    the refusal families the corpus lacks, 7 of 8 kinds, and the new `extent_out_of_range` kind, with the index and
    proof and their data, as an extension of node 3's `export` and `check`.
  - SSC.D136's reading of decision 30 binds it: every expectation is computed by upstream, branch and kind coverage is
    observed from upstream and never restated.
  - The implementer may run the boundary emit alone as a smoke, as SSC.D139 allowed the numeric repairer, and never
    `export`, `check` or the package's tests, which are the verifier's. The data is estimated at 2 MB; above 4 MB it
    stops and goes to the user before it is committed (decision 58).
  - SSC.D102 is not lifted for node 7: the user answered only the dispatch.
- **152. Job (b1) at 9097969 goes to both reviews, and the names it fixed where the spec was silent are the interface
  job (c) joins to, until a review rules otherwise.**
  - The names: the CTest test is `skeleton.<suite>`; the report is `<build dir>/test_reports/<suite>.xml`, written as
    `<report>.pending` and renamed when it qualifies; the runner is
    `cmake -DEXECUTABLE= -DSUITE= -DREPORT= -DEMULATOR= -P tests/run_suite.cmake`, with the emulator's words joined by
    `|`; a suite the `SKELETON_SOLVER_TEST_FILTER` does not select fails the runner, so `test` selects suites by
    `ctest -R`; nine hidden presets carry shared settings by `inherits` and the 15 named presets are the spec's table.
    Job (c) has been sent them (SSC.D150's interface).
  - The reviewers also weigh the implementer's departures: the framework's warnings handled by order in the root CMake
    file, not by the spec's "takes those warnings out of what it inherits"; `build_mode_check.h` assuming 0 with no
    expectation macro; three control-register helpers in fp_environment_scope.h; one `.flushed` test setting both FTZ
    and DAZ where the spec says "separately"; no test for `strong_value`, whose pun check is job (b2).
  - The unmeasured items go to the verifier: UCRT's `fesetenv` and the MXCSR flush bits, the `SHELL:` force-include
    quoting, clang on Windows' `LINKER:/WX`, and the ARM64 flags and assembly.
- **153. Job (c) at 1e87fe9 goes to both reviews, with four of its departures put to the reviewers as questions: the
  Node path for `oracle`, a timeout as INCOMPLETE, `verify` continuing after a failed `check`, and the extra module
  `judging.py`.**
  - It joined to job (b1)'s interface of SSC.D152 and reports no disagreement. Its tooling figure is 282 tests, 48 more
    than 234 (the implementer's own report; no verifier has run).
  - **Node:** `oracle` runs `C:\Program Files\nodejs\node.exe` with Git on its PATH, and refuses any other. Node is not
    among decision 44's allowed roots, so the spec is silent on a runtime outside them: the reviewers weigh whether that
    is a leak or a needed carve-out.
  - **A timeout** is a `Refusal` and so INCOMPLETE, where foundation decision 11 says a timeout fails. **`verify`** goes
    on to the presets after a failed `check` and reports the worst verdict. **`judging.py`** is a module beyond the
    roster, which the gate will reuse.
  - Until job (b2) adds the unity smoke target, an unfiltered `test` fails with "expected one skeleton_solver_smoke":
    the verifier's first run is filtered, and decision 11's parallelism bound waits on a measurement.
  - Its CLAUDE.md patch (decision 36 and verification decision 14) is unapplied at
    Saved/Reviews/feature-standalone-solver/unit-2c-texts.patch and goes to the user when the loop closes.
- **154. Both reviews of job (b1) at 9097969 are ruled: every finding of unit-2b1-shape-1 (29) and unit-2b1-safety-1
  (11) goes to a fresh reviser, the environment check gains a DAZ probe, and the two unconfirmed safety findings are
  decided as below.**
  - **The check cannot see DAZ alone (safety F4, F5; a defect in foundation decisions 12 and 13):** the no-flushing
    probe's operand is a normal number, so DAZ with FTZ off still passes. Decision 12 gains a probe whose operand is a
    subnormal and whose result is nonzero when subnormal inputs are not read as zero, and "holds only if all three
    probes hold" becomes four. Decision 13's `.flushed` tests set the two bits separately, as it says, on x64: one test
    for FTZ alone, one for DAZ alone, each expecting false; on ARM64 FPCR.FZ flushes both. The spec text is amended in
    the same commit.
  - **Sanitised presets (safety F1):** `windows_clang_sanitised` and `linux_clang_sanitised` build Debug, as the spec
    says, and a test or check proves the build type of each preset from `cmake --preset <name> -N`.
  - **Safety F6 (unconfirmed) is decided without waiting for a measurement:** the environment scope restores the control
    register's flush bits itself, through the helpers it already has, after `std::fesetenv`, so that no test depends on
    whether UCRT's `fesetenv` restores MXCSR.
  - **Safety F9 (unconfirmed) is declined for this unit:** no unit test can fail the fusion probe or prove the listener
    fires, and decision 35 plants both in the gate, which is unit 3.
  - **`run_suite.cmake` (safety F2, F10):** it counts only cases that ran, not `notrun` or skipped ones, so a suite
    whose tests are all disabled fails; and a filter is validated to the plain leading-components form before it is
    spliced into `--gtest_filter`. `add_test` refuses a name with fewer than two dots (F8). `have_same_bits` gets a test
    (F7); `strong_value` gets none, as its tests are the pun check of job (b2) (F11).
  - **Shape F1 is the first application of SSC.D145:** the four types defined in `.cpp` files (`registered_test`,
    `environment_listener`, `probe_result`, `rounding_row`) go to headers, per CPS.R9. `build_mode_check.h` is an
    `#error` when its macro is unset (shape F4, safety F3). The control-register helpers get a header and source pair of
    their own, and the mask `0x8040` is named as its two bits (shape F2, F7, F8).
  - **Spec amendments in the same commit:** foundation decision 4's sentence on the framework's warnings states the
    order of the root CMake file, as built; decisions 12 and 13 as above.
- **155. Both reviews of job (c) at 1e87fe9 are ruled: every finding of unit-2c-shape-1 (33) and unit-2c-safety-1 (12)
  goes to a fresh reviser, a timeout fails as foundation decision 11 says, the four unconfirmed safety findings are
  confirmed or settled as below, and Node enters decision 44 for the oracle alone.**
  - **Decision 44 is kept before use (safety F1):** the existing cache is checked before `cmake --preset` runs, so a
    stale cache can never make configure run an out-of-roots compiler. The cached-tool list covers every tool the cache
    names, including `CMAKE_C_COMPILER`, the launchers, `CMAKE_CXX_CLANG_TIDY` and `CMAKE_CROSSCOMPILING_EMULATOR`
    (safety F2, confirmed), and the WSL check follows links as decision 44 says (safety F9, confirmed).
  - **A timeout is a failure (safety F3, shape F7):** foundation decision 11 governs, and both timers give the same
    verdict, FAIL. On Windows the timeout kills the process tree, so a grandchild holding the pipes cannot make it
    unbounded. In WSL the inner `timeout` is the limit and the outer timer a longer backstop; one event gets one
    verdict.
  - **Decision 43's environment (safety F8, confirmed):** ctest and the test list and smoke run under the same bare
    environment. The first real build shows whether a sanitised executable needs its runtime beside it, and any copy of
    that runtime is the build's, not a PATH entry.
  - **Concurrency (safety F5, unconfirmed): `verify` runs its presets serially until a bound is measured** (verification
    decision 11), as a guessed bound is worse than a slow one. The first real run measures one preset against two.
  - **Node (safety F7, shape F9):** foundation decision 44 gains a line like Git's, "Node, for the oracle alone", and
    `oracle` validates its upstream-root argument and has a timeout. `judging.py` takes a roster line in §1 (shape F8).
    A known-red issue note must be a `Notes/**/ISSUE-*.md` path (safety F6). One preset's `OSError` cannot drop every
    preset's lines (safety F4).
  - **Shape:** `worst` joins `Verdict` in toolchains.py and lint's hand-spelled ranking uses it (F1); each judgement is
    computed once (F2, F3); the report patterns live with the report directory (F4); one way to turn an exit code into a
    verdict (F14) and one refusal line (F15).
  - The unapplied CLAUDE.md patch of decision 36 stays with the reviser, to be regenerated if its wording changes.
- **156. Both reviews of node 6's exporter at a0df9be are ruled: every finding of unit-6a-shape-1 (53) and
  unit-6a-safety-1 (11) goes to a fresh reviser, the three unconfirmed findings are all confirmed, the dead `boundary`
  child mode is used for the `--jitless` comparison, and decision 55's boundary row is corrected in the same commit.**
  - **Confirmed:** shape F41 (the `for_solve` line carries a count as the loop-table and diagnostics blocks do, one
    form); safety F7 (the pinned-vertex fact is read from the single-loop `canonicaliseForSolve` and not from
    `prepareBoundary`, and nothing shows the `as_given` degenerate-hole conflict branch fires: coverage shows it);
    safety F8 (decision 55's staircase above the floor: the family holds a case whose per-vertex deviation upstream's
    own report shows above the floor and so kept, or, if canonicalisation cannot hold a staircase, the row is corrected
    and the reviser reports).
  - **The proof's undeclared name (shape F1, safety F1) stopped every operation:** `proof.mjs` calls `underNumeric`,
    which the change renamed `underOtherData`. The reviser runs the boundary emit and then `prove` on the emitted
    scratch directory, which the first smoke omitted, and never `export`, `check` or the package's tests (extending
    SSC.D151's smoke).
  - **The `boundary` child mode (shape F6, safety F3):** the `--jitless` byte comparison calls it, as node 5's numeric
    comparison calls its own, so the boundary searches are compared under `--jitless` and the mode is no longer dead
    code.
  - **Duplication goes (shape F2, F3, F7 to F12, F24, F25, F32, F34, F35):** one write and one prove for each data set,
    parameterised by directory and prefix; the case proof lists the other data directories in one place; the threshold
    index, window, smallest-normal constant and `around` are node 5's and double_bits.mjs's, not copies; the loop-table
    and diagnostics blocks have one writer and one reader. The coverage check that cannot fire (safety F2) is made able
    to fail and tested.
  - **Spec correction in the same commit:** decision 55's `normalisation` and `extent` rows say what the two new rows
    pin: sides 2^1022 and the next double out are prepared, and the first side that sets `degenerate_extent` is about
    2^1022.5, because the exponent is the rounded log (SSC.F66).
  - The vectors are 0.35 MB and unchanged by this ruling except where the corrections add rows.
- **157. A preset's build type is proved by job (c)'s `configure` operation, and job (b1)'s CTest test
  `presets.<preset>.build_type` is removed, so that CTest holds suites alone.**
  - Foundation decision 30 requires the executable's list, the manifest and the reports to have the same unique names. A
    CTest test outside the `skeleton.<suite>` family, with no report and no manifest line, either fails job (c)'s
    judging or makes it ignore a name, which is a loophole. The build type is a property of the configuration, which
    `configure` reads (`cmake --preset <name> -N` or the cache), so the check lives there and fails a preset whose build
    type is not the one the spec names, Debug for the two sanitised presets (SSC.D154, safety F1).
  - Job (b1) at e5c401e is otherwise accepted for the merge, with its other departures: the expectation macro carried by
    lint's flag file as `-D` (so `#error` on an unset macro lints), the new suite `skeleton.same_bits` of seven tests,
    `.flushed` split into `.flushed.ftz` and `.flushed.daz`, `have_same_bits` in `same_bits.h/.cpp`, new headers for the
    types that left the `.cpp` files, and the nine hidden presets consolidated. The §1 roster needs lines for the new
    files.
  - Safety F7 and F9 stay declined for this unit (the gate plants those tests, and `strong_value`'s tests are job (b2)'s
    pun check); safety F10's fix has no test, as `add_test` aborts and a death test would be needed.
- **158. The user, 2026-12-18: The user amends SSC.D116's start edge for nodes 4, 5 and 6 on 2026-12-18, and approves
  the CLAUDE.md patch of foundation decision 36, applied by the lead.**
  - **The amended edge:** nodes 4, 5 and 6 start after node 1's unit 2's first verified loop, meaning jobs (b1) and (c)
    verified on the sanitised Windows preset (`windows_clang_sanitised`) and job (b2)'s pun check built. Unit 2's
    15-preset closure (SSC.D86) and unit 3's gate run beside them, and each node still finishes only after node 1's gate
    has proved it. Unit 2's own close is unchanged: it closes on all fifteen presets, as it changes the guard, the
    environment check, flags and presets.
  - The patch (unit-2c-texts.patch) adds `configure`, `build`, `test`, `verify` and `oracle` to CLAUDE.md's command
    table and replaces the line "there is no C++ build yet" with the rule that a test's result is its report. It leaves
    `gate` for unit 3. The lead applied it, and `check` passed (findings 0) on the merged tree of jobs (b1) and (c);
    that run is also the first lint over real C++, with only the two predicted waivers, `main`'s `argv` and the
    registry's factory return.
  - Jobs (b1) and (c) are merged into the arc branch (merge commits of feature/skeleton-build and
    feature/dev-operations), unbuilt: the first real build is the verifier's next run.
- **159. Node 6's exporter revision at f46e1ec goes to its verifier: the partial rebuttal of shape F17 is upheld and the
  one spec line beyond the two named rows is accepted.**
  - **F17 upheld:** the families read upstream's `SMALLEST_NORMAL_DOUBLE`, and `MIN_NORMAL` in format_writer.mjs stays,
    since it is decision 26's number table, the proof checks it against bit patterns held apart, and the writer loads no
    upstream.
  - **The grammar line:** the `for_solve` line carries a count, `for_solve solved <vertex count> <removed> ...`, which
    shape F41 (confirmed in SSC.D156) requires, so the spec's grammar line changes with it. The case files differ from
    the draft's only in that line, and the data set gains two cases, `weight_door/second_hole_count_long` and
    `canonicalisation/staircase_above_the_floor` (upstream's report: 0 removed, all 12 vertices kept), so it is now 354
    cases.
  - The reviser ran the boundary emit three times and under `--jitless` (byte-identical), a full `emit forward` that
    matches tests/oracle byte for byte for the corpus, numeric and index files, and `prove` ("proved 1071 cases",
    numeric and boundary proofs included) twice. It did not run `export`, `check` or oracle.test.mjs: the new and
    renamed tests have never run, so the verifier runs `export` and then `check`, as for node 5.
- **160. The tooling repair of SSC.F67 is merged at d764d5c, and unit 2's remaining jobs (b2) and (c2) are dispatched in
  parallel, in their own worktrees, with a verifier re-measuring tooling on the merged head.**
  - The cause, from the repairer: `copy_tools` in Scripts/test_support.py copied the real lint_waivers.py into the
    scratch repository, which holds no tests/test_main.cpp or tests/test_registry.cpp, so lint reported both real
    waivers as stale. The fix gives the scratch copy an empty waiver list and changes no expectation. The repairer
    reported no tooling test count, so the verifier measures it.
  - **(b2), in Saved/Worktrees/unit2-b2 on feature/pun-and-smoke:** foundation decisions 23 and 24, the pun check and
    its tests and probes, `strong_value`'s tests with them, and the unity smoke target; the first verified loop of
    SSC.D158 completes with it. The vendor host and the planted probes of decision 35 are unit 3's.
  - **(c2), in Saved/Worktrees/unit2-c2 on feature/source-checks:** decision 34's source checks in `check`, proved by
    unit tests on planted scratch copies; their plants in the full gate are unit 3's (decision 35). SSC.D84 had left
    them to unit 2.
  - The lead writes nothing into the main tree while the verifier measures it.
- **161. The three approved specs that name the wait on node 1's unit 2 now say what SSC.D158 rules, unit 2's first
  verified loop: node 4's decision 43, node 5's order-of-work table and node 6's decision 65.**
  - The user's ruling changed the edge from a closed unit 2 to a first verified loop and the pun check built; the specs
    still carried SSC.D116's "closed" and would have sent a delegate to wait for the 15-preset close. The lead aligned
    the wording of the three and changed no design.
  - Node 4 needs no edit for `extent_out_of_range`: its header list names types, and the enumerators come from scope §1,
    which SSC.D147 amended; its decision 31's "every enumerator of the three kinds it spells" now covers one more.
  - Node 4's first slice, the public headers and the reader, can start in its own worktree when job (b2) is verified:
    its edge is met when the pun check is built, not when (b2) first commits.
- **162. Both reviews of job (b2) at 838967e are ruled: every finding of unit-2b2-shape-1 (18) and unit-2b2-safety-1 (6)
  goes to a fresh reviser, the probes are compiled at configure so the macros' failure paths have an executed test, and
  the unconfirmed findings are decided as below.**
  - **The probes (safety F1, confirmed over the shape reviewer's reading of decision 35):** node 4's first slice invokes
    the field and parameter macros on every public struct before the unit 3 gate exists, so a broken failure path would
    pass silently. `tests/CMakeLists.txt` compiles the four probes at configure with `try_compile`, with the preset's
    own compiler: `pun_good` must compile, and each bad probe must fail with the diagnostic the spec names,
    `pun_missed_field` with the compiler's structured-binding error (safety F4, accepted). Unit 3's gate keeps the
    plants of decision 35 for its detectors and does not duplicate this proof. The spec amendment states it in the same
    commit.
  - **Safety F2 (unconfirmed) is declined:** where the host mode cannot fuse, the smoke's two results are equal with or
    without the guard, as decision 35 plants the missing end include only on the four FMA and two ARM64 presets, where
    it must fail the smoke. **Safety F5 (unconfirmed) is confirmed as a limit:** the parameter macro takes an explicit
    function signature, so overloads, member functions and constructors can be checked; covering every public struct and
    parameter list is node 4's first slice's work and its review's check. **The shape reviewer's unconfirmed finding is
    confirmed and settled:** an exemption is keyed on the ordered pair of types, for a field and a parameter alike,
    never on a function's type.
  - **Shape F-findings (all stand):** one samples header replaces the four copies of the role aliases and the strong
    owner and the point's field check; `pun_check.h`'s self-check types move out of it (CPS.R6); the eleven tests become
    the rows of one helper with an expectation enum, named one way; the field macro no longer calls a lambda in place
    (CPS.R49), which also removes the MSVC lambda-in-`decltype` item from the unmeasured list; the fusion probe
    functions are declared in `detail` atop the file (CPS.R72); `host_interface` and the host macros move to a header
    (CPS.R9, SSC.D145); the smoke takes its include path and C++20 requirement from `skeleton_solver_core`; `#undef` is
    written only for a macro some included header defines (near, far, min and max, interface), and the standard-header
    list separates scope §1's headers from the helper's own.
  - The reviser answers every finding on one line, amends the roster's `check_all_pairs` name and decisions 23 and 24 as
    the findings require, and returns the revision unbuilt, with `check` PASS.
- **163. The user, 2026-12-18: The user rules on 2026-12-18 that node 7's decision spec is written as soon as node 5's
  first C++ draft is complete, which lifts SSC.D102's limit for node 7 on that trigger.**
  - The trigger is node 5's first draft of its C++ (the primitives, which waits on unit 2's first verified loop and node
    4's first slice, SSC.D158), not its verification: node 7's spec can then be written against concrete primitives and
    public types while node 5's reviews and builds run.
  - SSC.D102's limit still holds for nodes 8 and 9 and beyond, and node 10's spec has no trigger yet. The dispatch of
    node 7's spec writer, an Opus spec writer in its own worktree as for node 6 (SSC.D144), is a step of the lead's when
    node 5's first draft commits.
- **164. Both reviews of job (c2) at e4d67e5 are ruled: every finding of unit-2c2-shape-1 (33) and unit-2c2-safety-1
  (19) goes to a fresh reviser, source findings are unwaivable, and the unconfirmed digest-framing finding and the
  unruled changelog-heading finding are decided as below.**
  - **Source findings cannot be waived:** they are structural properties of the vendorable library, such as the guard
    being first, and nothing in the specs lets a waiver reach them. They are reported through lint's finding form and
    join its single list after waivers apply, so a waiver never touches one.
  - **Safety F13 (unconfirmed) is confirmed:** the digest is framed with lengths, a path length, the path, a byte length
    and the bytes, so no two trees can hash alike. It also covers tests/third_party/CMakeLists.txt, which compiles
    `gtest-all.cc`, and refuses a git-ignored file inside googletest/ (F13 and the digest findings).
  - **Safety F12, unruled, is ruled:** the changelog's newest heading must begin with `version_string`, optionally
    followed by the breaking marker the policy asks for before 1.0, and the three version numbers are compared with the
    string.
  - **The include forms:** any include in solver/ that is not a plain quoted or angle-bracket literal, such as
    `#include NAME`, `#include_next` or `#import`, is itself a finding, as it cannot be checked (safety F1). A
    guard-last check reads the last directive and ignores a continuation line of a multi-line `#define` (F2).
  - **CMake reading (safety F6, F7):** a small tokenizer that is aware of line and bracket comments, quoted arguments
    and any letter case of a command; a list or target name it cannot read, such as `${VAR}`, is a finding that says so
    and never a silent pass or a false one; `.cmake` files are read as well as `CMakeLists.txt`.
  - **Stalls:** every pattern is linear and `line_of` is computed once per file, with hostile-input tests (safety F16);
    the existing `lint_source.scan` is fixed in the same commit, as the new checks feed it solver files (62 s on 100,000
    unclosed `R"(`).
  - **The smoke check stays conditional on the file's existence in this revision** (job (b2)'s smoke is not on this
    branch), matches a source by its path and not its basename (safety F9), and becomes **required** in a follow-up
    commit once (b2) merges: a smoke that is deleted or renamed must then be a finding, with a test (safety F19).
  - **Shape:** the detectors build on lint's forms, which end the double report of `NOLINT` and the copied directive,
    include and path patterns, and a file is scanned once; the plant table moves to `gate_plants.py` (the roster's home
    for it); `RECORDED_DIGEST` gets a data module of its own; the scratch seed that copies `solver/` and the vendored
    tree is given to the two `check` tests that need it alone, and the plants stop depending on the live library's text;
    `check_operation` stops repeating `lint_operation`'s body; the `skeleton-source-` prefix is replaced by a name that
    does not borrow lint's reserved `skeleton-` text-rule names (lint decision 53); and the plants for an added, renamed
    and CRLF-changed vendored file, a missing licence and a missing version header, and a `check` that fails on a source
    finding, are added (safety F15, F17).
- **165. The arc's first Opus safety audit is dispatched, over d736cb1..1d1f2ee, in four parts on a pinned detached
  worktree, Saved/worktrees/audit-1, because it was overdue under the arc-lead rule and the lead had not run it.**
  - **Why now:** an audit runs at three triggers, whichever comes first: a node's work is complete (node 3's is, since
    job (c) brought its two `dev.py` operations, SSC.F58), three work units have completed since the last audit (unit 1,
    jobs (a), (b1) and (c), node 5's exporter and node 6's exporter all have, and no audit has ever run in this arc),
    and before any merge to main. The lead's omission is recorded here and not hidden.
  - **The four parts, each an Opus reviewer with the audit mandate** (interplay across units, the specs' own claims
    checked against the code, vacuous tests): A, C++ and CMake (solver/, tests/ without the vendored framework and the
    oracle data, the root CMake files, presets and cmake/); B1, the lint family and its flag file; B2, the build, test
    and verify operations; C, the oracle JavaScript and the committed data under tests/oracle. Reports:
    Saved/Reviews/feature-standalone-solver/audit-1-cpp, audit-1-lint, audit-1-operations and audit-1-oracle.
  - **The head is pinned** at 1d1f2ee in a detached worktree so that merging jobs (b2) and (c2) meanwhile does not
    change what is read; those two jobs, and everything after 1d1f2ee, fall to the next audit. Node 3's completion waits
    on the audit's outcome (an upheld safety or correctness finding blocks it until fixed, through the normal review
    loop), and so does any merge of the arc branch to main.
  - Node 3's `dev.py` operations are in (job (c)): what node 3 still needs to complete is this audit and its fixes.

## Findings

- **F61. Node 5's vector exporter is drafted at 6832170 on feature/numeric-vectors, unreviewed and with its checks never
  run: the vectors measure 8,328,784 bytes against decision 35's estimate of 7 MB.** (node 5's vector-exporter
  implementer, 2026-12-18; the lead read the report and re-ran nothing)
  - By group: short_answers 4,228,824 (the estimate was 1.7 MB: 65,536 four-item answer matrices), random 1,621,779,
    hostile 1,510,596, boundary 253,913, fusion 209,832, thresholds 168,067, binade_ends 167,680, powers 82,716, keys
    76,586, and 17 constants 1,786. The scalar groups total about 3.7 MB against an estimate of 5 MB. The index is 7,005
    bytes.
  - The implementer's own emit ran three times, twice over the full window and once under `--jitless`, with identical
    bytes, and `proveNumeric` found no failures. The package's `export`, `check` and tests have not been run, and
    tests/oracle/numeric/ is not committed.
  - It split five modules beyond the spec's two (inputs, primitives, sort, corpus and format) and departs from the spec
    in four places it lists: the `--jitless` threshold search evaluates 1,024 ulps each side where the spec measured
    65,536 with identical bytes, fusion operands are not checked against a fused evaluation, an empty answer matrix is
    written `-`, and no `parseNumericIndex` exists.
  - The user agreed to about 7 MB (SSC.D113); the figure is the user's to rule on.
- **F62. Node 1's unit 1 is verified at a3ce757: `check` PASS with findings 0 and no waivers, and `tooling` PASS with
  217 tests run and none failing.** (the first cpp-verifier (Haiku) on a3ce757, record unit-1-verify-1.md, 2026-12-18;
  the lead checked the commit, the clean tree and the filters against the dispatch)
  - It is the first verifier record for the unit, and the first measured figure: the 209, 213 and 217 of earlier reports
    were the implementers' own, and only 217 was re-run, as 209 and 213 were not.
  - The one notice in the run, "not yet provable: foundation 19 skeleton-static-registration, its conforming sample
    needs tests/third_party/googletest/", was in the unit before this revision and clears when unit 2 vendors the
    framework.
  - No C++ exists, so no C++ build or test was run.
- **F63. Node 5's vector exporter is verified at ee4ab87: `export` and `check` both exit 0, 86 tests ran with 86
  passing, the 1,071 corpus cases are unchanged, and the numeric vectors are 8,338,937 bytes in 200 files, the size the
  user approved.** (the verifier's record unit-5-verify-2.md (Haiku, on ee4ab87), 2026-12-18; the lead checked the head,
  the clean tree and both commands against the dispatch)
  - The first verification at 84c6ae2 was RED (SSC.D139): the gather found no argument for
    weighted_rate_sum_rounding_bound, whose two coefficients are both 2^-52, so a fused and an unfused sum never differ
    for operands in unit space. The repair draws its fusion operands from the lowest binades, where the product rounds,
    and no other primitive has a site made only of power-of-two coefficients.
  - The vectors are committed in the node5 worktree at 93a70f8, generated by `export`. The largest group is sort_stably
    at 4,305,410 bytes; the 17 constants total 1,786.
  - `dev.py lint` refuses .mjs files, so the exporter has had no lint; unit 2's tooling decides whether JavaScript is
    covered.
  - This is node 5's data half only: its C++, the primitives and the two readers, waits on node 1's unit 2 and node 4's
    first slice (SSC.D116).
- **F64. Node 6's decision spec is drafted at 99c42c6 on docs/boundary-public-types, Notes/core/boundary-decisions.md,
  proposed, 65 decisions in 499 lines, with one decision, 44, for the user: whether an extent the normalisation cannot
  scale is refused by a new kind (SSC.D97).** (node 6's spec writer (Opus), 2026-12-18; the lead read the numbered
  decisions, the roster, the order of work and the deferred list, and ran nothing)
  - The writer's options: A, a new kind `extent_out_of_range` checked after upstream's own refusals, which amends scope
    §1 and scope 21, adds DIFF-68 and turns the extreme-extent issue's test green on the refusal; B, no new kind before
    parity, where two squares stay refused under other kinds and the test stays red; C, reuse `input_too_large`. It
    recommends A, and all three squares arrive with `degenerate_extent` set (inferred from reading the TypeScript, not
    run).
  - The lead found three corrections before approval: the `depends_on` edges to nodes 4 and 5 go (SSC.D116's pattern
    states the waiting in decision 65 and removes the edges), `findLoopConflict` and `groupLoopsByNesting` are assigned
    to node 13's sanitiser, which the register already places beside the second, and decisions 44, 61 and 65 follow the
    user's ruling.
  - Readings of the TypeScript the writer marked as interpretations: `loop-table` has no C++ kind; an invalid option is
    a perceptual floor not finite and positive or a noise floor not finite and at least 0; coincident points are a zero
    perimeter (DIFF-66); the outline rules apply to inputs with no holes, in the order self_intersecting, without_area,
    touches_itself.
  - The boundary data is estimated at about 2 MB and goes to the user if the export passes 4 MB.
- **F65. Unit 2's job (a), the lint sweep, is verified: `check` PASS with findings 0 and no waivers, and `tooling` PASS
  with 234 tests run and none failing, on the head whose code is 9b75fe9.** (the cpp-verifier's record
  unit-2a-verify-1.md on 25804a1, 2026-12-18; the lead checked the head, the clean tree and both commands against the
  dispatch)
  - The 234 is the first measured figure, against 217 at a3ce757 (SSC.F62): 17 tests more, from the new raw-pointer and
    static rules and their hostile-text probes.
  - The one notice, "not yet provable: foundation 19 skeleton-static-registration", is unchanged and clears when job (b)
    vendors GoogleTest.
  - Job (a) is complete: decisions 63 to 85 of lint-decisions.md are built, the tooling citations repointed, and
    warnings-decisions.md has its decision 18. Jobs (b), the first C++ with builds, and (c), the dev.py operations, have
    not started.
- **F66. Node 6's exporter families are drafted at a0df9be on feature/boundary-vectors, unreviewed and with `export`,
  `check` and the package tests never run: 352 case files and an index, 0.35 MB against the spec's 2 MB estimate, and a
  measurement that contradicts decision 55's boundary row.** (node 6's exporter implementer, 2026-12-18; smoke only (the
  boundary emit three times, byte-identical), and the lead re-ran nothing)
  - **Spec decision 55's row "2^1022 prepared, next double out refused" is false:** sides 2^1022 and the next double out
    are both prepared, and the first side that sets `degenerate_extent` is about 2^1022.5, found by bisection. The draft
    pins it with the rows `side_below_first_flagged` and `side_first_flagged`; the row in the spec, an inference from
    decision 22's ceiling (SSC.D148), needs correcting.
  - **Groups by bytes:** roster_reversed 192K in 114 files (93 reversed under `normalise` and 21 holed under
    `as_given`), winding 29K, canonicalisation 29K, normalisation 26K, weight_door 20K, vertex_checks 17K,
    loop_conflicts 14K, outline_rules 7.7K, extent 5.3K, options 5.1K, index 18.8K.
  - **Smoke:** the boundary emit alone ran three times in 2.5 s each with identical bytes, its coverage assertion and
    the per-case `solveSkeleton` agreement passed, and a scratch script re-parsed and re-formatted every file with no
    difference. Nine modules were added under tools/oracle and no second writer, reader, proof or loader.
  - **Departures:** the index format takes the computed index data; `Upstream` gains `loops`, patched during a prepare
    so `findLoopConflict` is observed; DIFF-68's rule is stated once, as `degenerate_extent` set and not every vertex
    coincident; boundary-stage refusals are also checked against `solveSkeleton`, the extent refusals alone skipped. The
    index holds no `corpus_outline` line because no corpus outline meets any outline predicate (oracle §4's probe
    agrees).
  - Unmeasured: the one-ulp threshold rows assume the switch is monotone and were checked only by reading four
    neighbours.
- **F67. The merge of job (b1) and job (c) at d86b582 is red in tooling: 306 tests run, 3 fail, all in
  Scripts/test_dev.py, while `check` itself passes on the same clean commit; no build ran, because the brief stopped at
  the first non-PASS.** (the cpp-verifier's record unit-2-verify-1.md on d86b582, 2026-12-18; the lead read the report
  and the three failing names, and re-ran nothing)
  - The failures: `test_a_finding_fails_lint_and_changes_no_file` (findings 4 against the expected 2),
    `test_check_passes_a_clean_tree_and_fails_one_with_a_finding` and `test_check_says_that_the_tree_is_not_clean`
    (`check: FAIL` where PASS is expected). They run dev.py on a planted scratch repository, so the likely cause is that
    the scratch seed no longer matches what the merged lint reads (job (b1) changed cmake/development_flags.json and
    Scripts/lint_waivers.py, and added `solver/` and `tests/` that a seed may now see). Not diagnosed.
  - 306 tests is now a measured count (234 at 25804a1). Neither branch was tested with the other: that is the class of
    defect a merged run exists to find.
  - The brief's rule "stop at the first non-PASS" was the lead's error for this run: `configure` and `build` do not
    depend on the tooling tests. The build steps are re-dispatched on the same commit, and the tooling repair goes to a
    delegate in its own worktree.
- **F68. The first C++ built in this repository is green: on `windows_clang_sanitised`, `configure`, `build` and four
  filtered `test` runs all end `PASS` on the clean merge of jobs (b1) and (c) at 0c2ad60, with 16 tests passing and none
  red.** (the cpp-verifier's record unit-2-verify-2.md on 0c2ad60, 2026-12-18; the lead checked the commit, the clean
  tree, the filters and the manifest counts, and re-ran nothing)
  - `configure` holds `CMAKE_BUILD_TYPE:STRING=Debug` in the cache for the sanitised preset, so the safety review's
    Release defect is fixed. The `/WX` link option, the force-include of build_mode_check.h and the sanitiser flags were
    accepted, since the build passed with them.
  - The counts match the manifest: skeleton.version 1, skeleton.fp_environment 6 (including `.flushed.ftz` and
    `.flushed.daz`), skeleton.same_bits 7. The FTZ and DAZ tests passed with no "floating-point environment leaked": the
    new DAZ probe works on real hardware, and so does the scope's own restore of the flush bits, with no dependence on
    UCRT's `fesetenv`.
  - Per-test names for three of the four runs come from the manifest and dev.py's counts, because each `test` run
    deletes old reports first (decision 29); only the last run's report survived, 803 bytes.
  - Still unmeasured: the unfiltered `test` (it needs job (b2)'s smoke target), `verify`, every other preset, and
    tooling on the merge (red until the repair of SSC.F67 merges).
- **F69. The merge of unit 2's jobs (b1) and (c) with the tooling repair is green on its clean head, fbb573b: `check`
  PASS with findings 0 and the two expected waivers, and `tooling` PASS with 306 tests run and none failing, the three
  failures of SSC.F67 cured.** (the cpp-verifier's record unit-2-verify-3.md on fbb573b, 2026-12-18; the lead checked
  the commit, the clean tree and both commands against the dispatch)
  - 306 is now a measured count: 234 at 25804a1 (SSC.F65) and 306 here, 72 more from the build operations, the judging
    module and the new raw-pointer rules' tests.
  - With SSC.F68, this is the first verified loop that SSC.D158 names for jobs (b1) and (c): configure, build and four
    filtered test runs green on `windows_clang_sanitised`, and the tooling suite green on the same tree. The amended
    start edge for nodes 4, 5 and 6 now waits only on job (b2)'s pun check.
  - Still unmeasured: the unfiltered `test` (needs (b2)'s smoke target), `verify`, and every preset but
    `windows_clang_sanitised`.
- **F70. Node 6's exporter families are verified at f46e1ec: `export` and `check` both exit 0 with 110 tests run and all
  passing, the 1,071 corpus cases and node 5's 200 numeric files (8,338,937 bytes) unchanged, and 355 new boundary
  files, 354 cases and an index, at 366,983 bytes.** (the verifier's record unit-6a-verify-1.md on f46e1ec, 2026-12-18;
  the lead checked the head, the clean tree, both commands and the expected figures)
  - The boundary data by group (files and bytes): canonicalisation 14 and 30,422; extent 9 and 5,376; loop_conflicts 36
    and 13,832; normalisation 30 and 26,452; options 9 and 5,169; outline_rules 10 and 7,747; roster_reversed 114 and
    192,339; vertex_checks 46 and 16,797; weight_door 45 and 20,755; winding 41 and 29,255; the index 18,839. It is
    about 0.35 MB against the spec's 2 MB estimate and the 4 MB stop.
  - The two lines of the node 6 spec that the draft contradicted are corrected in this revision (decision 55's boundary
    row, SSC.F66) and pinned by rows `side_first_flagged` and `side_below_first_flagged`; the extent family holds the
    issue's squares, each refused as `extent_out_of_range`.
  - The Node stack trace in both logs is the child-mode refusal test (`no order 'sideways'`), recorded and not a
    failure. The generated data is committed in the worktree at 5f2c333, and the branch merges into the arc branch.
  - Unit one of decision 64 is complete. Units two and three, the public headers and reader and the C++ stage, wait as
    decision 65 says: unit 2's first verified loop (SSC.D158) and node 4's first slice, then node 5's primitives.
- **F71. Job (b2) is verified on the merged head 819d714: `check` PASS with findings 0, `tooling` PASS with 306 tests,
  and on `windows_clang_sanitised` `configure`, `build` and the first UNFILTERED `test` all PASS, 26 tests passing with
  none red, the smoke target having run and exited 0.** (the cpp-verifier's record unit-2-verify-4.md on 819d714,
  2026-12-18; the lead checked the commit, the clean tree, that 8818527 is in the head, and every figure against the
  dispatch)
  - The pun probes' `try_compile` works as ruled (SSC.D162): `pun_good` compiles, `pun_field` and `pun_parameter` fail
    with `accidental type pun`, and `pun_missed_field` fails with the compiler's
    `decomposes into 3 elements, but only 2 names were provided`, which the regex matches. The qualified explicit
    specialisation of `detail::field_types` at global scope compiles on clang 19, and `host_macros.h` compiles beside
    `windows.h`.
  - The 26 tests are the manifest's 26 lines: version 1, same_bits 7, fp_environment 6, pun_check 12; reports are 552,
    1,908, 1,710 and 3,077 bytes. The smoke prints nothing, so its fusion equality is inferred from exit 0 and proves
    nothing about the guard on this preset, where no FMA is available without flags: its power is on the four FMA and
    two ARM64 presets, as decision 35 plants.
  - Unconfirmed: the library-source half of the smoke check in tests/CMakeLists.txt iterates core's `SOURCES`, and if
    that property were empty the loop would pass silently; the include half was exercised. The verifier's reading that
    CLAUDE.md "still says no C++ operation exists" is stale on its side: the patch of SSC.D158 is in the tree.
  - With jobs (b1), (c) and (b2) verified, SSC.D158's first verified loop is complete: nodes 4, 5 and 6 may start on
    their edges. Job (c2) and the 15-preset close remain for unit 2.
- **F72. The operations audit (build, test and verify) finds 14 issues, 2 unconfirmed, and two of them block the plan:
  the two ARM64 presets can never configure, so `verify all` can never PASS, and a FAIL can be turned into INCOMPLETE
  and lost.** (Opus audit part B2, audit-1-operations.md on the pinned tree 1d1f2ee, 2026-12-18; the lead read the
  report's summary and ruled nothing yet)
  - **F1, ARM64:** the cache the arm64 preset writes holds
    `CMAKE_CROSSCOMPILING_EMULATOR:UNINITIALIZED=qemu-aarch64;-L;/usr/aarch64-linux-gnu`, and `configure` refuses its
    first element as a tool outside the roots ("CMAKE_CROSSCOMPILING_EMULATOR is qemu-aarch64"), proved on a planted
    cache. This is the bare-emulator-name risk job (c) predicted; the spec's roots need a rule for a WSL emulator.
  - **F4:** `verify` after `check` FAIL, then `windows_clang_sanitised` FAIL, then an unforeseen KeyError ends
    INCOMPLETE (exit 2), skips `linux_gcc_fma` and loses both FAILs, though decision 27 says FAIL outranks everything.
  - **F2 and F3, vacuous tests:** under a mutant that checks only `CMAKE_(C|CXX)_COMPILER` the test of every cached tool
    still passes, because rows 2 to 8 hit row 1's leftover cache; the same leftover-cache problem hides rows in the
    cached-path and after-configure tests.
  - **The rest:** on Windows `realpath` opens an offending path before refusing it, against decision 44 (F6); a timeout
    is FAIL from the outer timer and INCOMPLETE from the inner one, and an orphaned grandchild can leave a stage
    unbounded (F10, F13 unconfirmed); a stage that could not run in WSL is FAIL, not INCOMPLETE (F11); verification
    decision 10 still says parallel where the code is serial (F7, a spec amendment owed); there was no smoke target at
    1d1f2ee, so every unfiltered `test` and `verify` failed there, which job (b2) has since fixed (F8); the cached-tool
    list names tools one by one (F9 unconfirmed); `vswhere -latest` would switch to Visual Studio 2026 beside 2022
    (F14).
  - **Expected to break on the presets not yet run:** WSL needs CMake 3.24 and Ubuntu 22.04 ships 3.22; `wsl.exe` runs
    with no USERPROFILE or LOCALAPPDATA; `wsl_path` assumes drives under /mnt; builds on the mounted D: drive are slow
    against the 1,800 s stage limit; `linux_clang_sanitised`'s list and smoke run without `ASAN_OPTIONS`; under QEMU the
    300 s per-suite limit will fire as the oracle suites land; MSVC's Release build depends on VCRUNTIME140 and MSVCP140
    in System32. Held: a result is the report, a stale report is deleted first, the build type is read from the cache,
    the oracle's Node exception, and the three-versus-fifteen tiering.
  - The mutants.py and planted.py that proved F1 to F3 are in the scratchpad of this session and are not kept.
- **F73. Job (c2)'s revision is committed at 862c8f6 on feature/source-checks, unverified and unmerged: the reviser
  reports `check` PASS and `tooling` PASS with 344 tests, 32 more than the 312 of the draft, with four rebuttals and
  four interpretations for the lead to rule on.** (job (c2)'s reviser, 2026-12-18; the lead read its report and re-ran
  nothing)
  - **What changed:** gate_checks.py is rewritten; new Scripts/gate_plants.py and Scripts/vendored_digest.py; a
    line-table helper, the `lint_source.scan` stall fix and test_lint_source.py touch lint_source.py; lint.py gains
    `joined_with`; dev.py's `lint_and_report` serves both `lint` and `check`; foundation's roster gains a line for
    vendored_digest.py. The answers are in Saved/Reviews/feature-standalone-solver/unit-2c2-answers-1.md.
  - **Rebuttals to rule on:** shape F4 (gate_checks.py against the roster's word "detectors") and F8 (the include rules
    as lint text rules; source findings stay unwaivable); shape F10 (`seed_source_inputs` also copies directories,
    unlike lint_proof's copy); shape F16 and F17 (the shared `SMOKE` constant and the snake-case stem would need edits
    to lint_files.py and lint_text_rules.py, outside its roster); safety F19 in part (the smoke check stays conditional
    per SSC.D164).
  - **Interpretations to confirm:** a "breaking marker" in a changelog heading is the version string, a space and the
    word "breaking" in any case; the plants run on a small synthetic tree that gate_plants.py builds, so nothing pins
    the live library's text, and only the three `check` tests in `CheckOperationTest` seed the real solver/ and vendored
    tree; the smoke check resolves an include beside the smoke or under `solver/include` or `solver/src`, as job (b2)'s
    smoke uses `#include "fp_environment.cpp"`; in `lint_source.scan` an unclosed block comment or raw literal now runs
    to the end of the file, which changes what lint sees only in ill-formed code.
  - **Open, out of its mandate:** `lint_text_rules.text_findings` still calls `line_of` once per hit, which is quadratic
    on a file with a very large number of findings.
- **F74. The C++ and CMake audit finds 10 issues, 5 unconfirmed, and predicts failures on two of the fourteen presets
  nobody has built: the three MSVC presets and the MSVC FMA preset.** (Opus audit part A, audit-1-cpp.md on the pinned
  tree 1d1f2ee, 2026-12-18; the lead read the report's summary and ruled nothing yet)
  - **F1 (unconfirmed), `windows_msvc` and its two MSVC siblings:** the smoke that decision 24 requires includes
    `<windows.h>` under `/w14668 /WX`, and the Windows SDK headers are not treated as external
    (`/external:anglebrackets` is off, and nothing names `/external:env:INCLUDE`), so warning C4668 should fail those
    builds.
  - **F2 (unconfirmed), `windows_msvc_fma`:** on MSVC `float_control(pop)` does not restore `fp_contract`, so the
    guard's `fp_contract(off)` outlives each library source; in a unity build, host code after the sources loses
    contraction, which decision 10 says cannot happen, and the smoke's fusion comparison should fail there.
  - **F3 (unconfirmed):** `strong_value`'s defaulted `operator==` is a public template; for the `double` instantiations
    scope §1 declares it is a floating-point comparison built under the host's flags, which scope 30 and decision 9 do
    not cover.
  - **F4 (unconfirmed, and a vacuous test):** on ARM64 `.flushed.daz` sets the same FPCR.FZ bit as `.flushed.ftz`, so no
    ARM64 test fails if `reads_subnormals` is removed from the check; and FEAT_AFP's FPCR.FIZ flushes inputs alone, so
    decision 13's premise that FZ is ARM64's only flush mode is incomplete.
  - **F6:** the fusion canary proves only its own translation unit, and decision 8 claims more. **The rest:** CT.R14,
    because the environment tests assert on a `detail` function with no CT.R15 issue note (F5); SF.R20, because the
    manifest regex accepts names `judging.py` refuses (F7); when CTest's timeout fires it kills only the `cmake -P`
    runner and leaves a hung test executable or `qemu-aarch64` running (F8, unconfirmed); foundation §1 no longer lists
    the declarations SSC.D154 and SSC.D157 added (F9); CSAFE.R23, two narrowing casts with no range check (F10).
  - **Joins that hold:** the guard's push and pop on clang and GCC, `run_suite.cmake` against the manifest and
    `judging.py`, the listener with the `.flushed` tests and the scope's restore order, every preset's mode against
    `build_mode_check.h`, and the probe arithmetic of decision 12, all four probes. The auditor found nothing predicting
    a failure on GCC, Linux clang or the two ARM64 presets, which the operations audit contradicts for ARM64 (SSC.F72,
    F1).
- **F75. The oracle audit finds 14 issues, none unconfirmed, and the two largest show that two checks the lead recorded
  as green (SSC.F63, SSC.F70) are weaker than their names: the numeric fusion check passes on every draw it should
  reject, and the branch-coverage check mostly asks only whether a function was called.** (Opus audit part C,
  audit-1-oracle.md on the pinned tree 1d1f2ee, 2026-12-18; the probes were run by the auditor, the lead read the
  report's summary and ruled nothing yet)
  - **F1, a fusion check that always passes:** `fusedSum` multiplies by `2 ** exponent`, which is 0 for any exponent
    below -1074, so every low-binade site of `weighted_rate_sum_rounding_bound` gets a fused sum of 0 and counts as
    differing; this is the repair of SSC.F63. An exact recount of the committed
    `weighted_rate_sum_rounding_bound/fusion.vectors` finds that only 14 of its 64 vectors have a fused evaluation that
    really differs. **F4:** `fusedSum` models a doubly exact dot product, not an FMA contraction; the committed cross
    and dot fusion groups hold 1 and 2 vectors that neither FMA order changes. The committed numeric vectors (SSC.F63)
    therefore do not meet decision 31's contract for the `fusion` group.
  - **F2, branch coverage:** `unreachedBlocks` never reads `isBlockCoverage`. V8 reports block ranges only for a
    function compiled for the first time inside the coverage session; a second session, or a function compiled earlier,
    gets one function-level range, so decision 32's branch check reduces to "the function was called" in `emit` and
    `prove` (which have already solved all 1,071 cases), in the test process (V8 shares compiled code between identical
    upstream instances) and for every `also` function such as `normalize` under `make_basis`. Only the `--jitless`
    numeric child really checks blocks, because nothing ran before it.
  - **F3:** the `unrefused` check in boundary_coverage.mjs compares a record's outcome with the flag that produced it,
    the same cannot-fail pattern the earlier reviews found and SSC.D156 ruled out, and it can never fire on real data.
    **F5:** the `equal_deviations` row removes all four bumps in any order, so no row depends on "lowest index wins a
    tie". **F6, F7:** the boundary case and index readers accept files cut short, a missing `outline`, `for_solve` or
    `blocking` line still reading as valid, against oracle decision 31. **F8:** the turn-bar and near-contact rows step
    the vertex's y by one ulp, which is not "one ulp either side" of the sine bar or the floor (decision 55). **F9:**
    the tool restates DIFF-68's extent rule, though boundary decision 54 allows three restated defaults only. The rest
    are test gaps (F10 to F12), unchecked patching of upstream's module objects and the global `Math` (F13, TSAFE.R20)
    and a control-character refusal the spec does not ask for (F14).
  - **Claims that hold:** 1,071 index cases with decision 9's suite counts; 7 known defects and 2 refused weighted
    cases; 81 pins read from the pinned blob with the 60/21 split enforced; the digest layout against upstream's
    `serialiseGraph`; the `numbers.txt` bit patterns; the boundary data's 354 cases by family; and the `--jitless`
    comparison covers both the numeric and the boundary data.
  - **The consequence:** the committed vectors under tests/oracle/numeric (and the fusion group's contract) and the
    proofs of node 5's and node 6's exporters need a fix cycle, and regenerating the fusion data changes bytes and
    possibly the 8,338,937 bytes the user approved (SSC.D113), which the user is told. The verifications SSC.F63 and
    SSC.F70 stand for what they ran; this audit shows what they could not see.
- **F76. The lint audit finds 27 issues, 4 unconfirmed, and shows that three claims of the lint spec are false: that
  only the suppression rule needs to join continuations (decision 81), that the suppression rule cannot be got around
  (decision 80), and that a linear-time test proves a rule is linear.** (Opus audit part B1, audit-1-lint.md on the
  pinned tree 1d1f2ee, 2026-12-18; the auditor ran every case through lint's own code, the lead read the report's
  summary and ruled nothing yet)
  - **F1:** a word split by a backslash-newline passes every text rule that no other tool backs: `ne\` newline
    `w int(1)`, `en\` newline `um`, `flo\` newline `at` and `stat\` newline `ic` in solver/ passed the whole of lint,
    and `test_only_the_suppression_rule_joins_continuations` asserts the `new` and `enum` misses as intended.
  - **F2 to F4, the unwaivable suppression rule can be got around:** three formatted spellings each silenced `-Wshadow`
    in a planted file with no finding: a digraph directive split by a backslash-newline (`%\` newline `:pragma`), a
    directive whose `#` and `pragma` are parted by a multi-line block comment, and a `_Pragma` built by token pasting.
    **F5:** the guards may carry any pragma at all as decision 52 is worded, including `#pragma warning(disable ...)`
    and `#pragma clang diagnostic ignored`, which would silence those warnings in every source that includes the guard.
    **F6:** a waiver naming the check `waiver` itself deletes the stale and ambiguous reports of earlier waivers.
    **F7:** the six files lint formats but never lints (`NOT_LINTED`) do not exist at this commit and nothing checks
    that they do, so whatever is written there skips every rule.
  - **F8 to F12, pointer and linkage rules:** an unnamed namespace with an attribute passes everything; a `__stdcall`
    function-pointer member is the waivable rule and not the unwaivable member rule; a direct-initialised
    namespace-scope object in a solver/ header gets the host-boundary exemption; a pointer inside a `#define` gets the
    exemption when a function declaration follows it; `(*const cb)`, `(*&cb)` and a `__typeof__` member are missed by
    both pointer rules. **F22 (unconfirmed):** the exemption covers the internal solver/src headers, not only the public
    ones.
  - **F14 to F17, stalls measured on this commit:** 2,000 chained `using` aliases (40 KB) take 13 s and 4,000 take 52 s;
    20,000 unterminated `R"(` with a 16-character delimiter (380 KB) take 16 s; four more scans are quadratic. The
    linear-time tests time one size against a fixed 3 s limit, so every one of them passes the tests.
  - **The rest:** `skeleton-hidden-red` cannot see a `DISABLED_` name because tests are registered by string (F13);
    false refusals on `a > (*p)[0]`, on a const static whose type holds a parenthesis and on a macro body's `w* h` (F18
    to F20); an unqualified `sort(...)` reaching `std::sort` is missed (F21); a test asserts three known false positives
    as expected output (F23); the sample proof runs only under `tooling`, never `check` (F24); float and long double
    literals are missed (F25); the platform-math rule omits complex and special-function maths such as `std::arg` (F26);
    a clang-tidy run that crashes after printing diagnostics is treated as complete (F27).
  - **Held:** the format check is unwaivable, `LEFT_TO_REVIEW` matches the rows of decisions 55 and 78, every configured
    check and text rule has a sample, and the formatter turns CRLF into LF while lint refuses CRLF. Baseline at 1d1f2ee:
    `check` PASS with both real waivers, `tooling` PASS with 306 tests.
