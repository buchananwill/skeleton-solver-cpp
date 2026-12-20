---
title: "Standalone Solver: Session 2 Journal"
type: workflow
area: core
status: active
date: 2026-12-17
record_of: [standalone-solver-vision.md, standalone-solver-roadmap.md, standalone-solver-scope-decisions.md]
---

# Standalone Solver: Session 2 Journal

**Superseded as head by [session 3](standalone-solver-journal-03.md),** closed at the user ended session 2 to sleep; a
new session in a fresh context, with no compaction on 2026-12-18 with decision 122 and finding F60. Continues [session
1](standalone-solver-journal-01.md). Decisions continue at 55 and findings at F36, cited project-wide as SSC.D55 and
SSC.F36.

## Reading order for a fresh context

1. §2, §4 and §5 below, then §3 before running any command. §4 is the state at session 2's close.
2. **For node 1:** `python Scripts/journal.py show SSC.D84 SSC.D86 SSC.D107 SSC.D117 SSC.D119 SSC.F52`, and from the
   three node 1 specs only the decisions of the unit in hand.
3. **For node 5's exporter:** `show SSC.D111 SSC.D112 SSC.D113 SSC.D116`, and numeric-foundation-decisions.md's
   decisions 29 to 35.
4. **For node 4's first slice:** `show SSC.D108 SSC.D109 SSC.D116`, and headless-demo-decisions.md §1 and decisions 4
   to 14.
5. **The vision,** in full, before any planning.
6. **How the user steered session 2,** in one call:
   `show SSC.D57 SSC.D61 SSC.D66 SSC.D86 SSC.D94 SSC.D102 SSC.D103 SSC.D118`.
7. Other entries only where cited, by `show <id>`. **Do not read any journal end to end**, this one included, nor the
   audits and probes under Saved/ unless a decision here sends you to one. ue-src is retired and stays closed.

## 1. The arc's charter

Convert the UE C++ straight-skeleton package into a standalone, MIT-licensed C++20 library with a host-free demo (SSC.D1
to SSC.D4). The vision is standalone-solver-vision.md, the scope is standalone-solver-scope-decisions.md and the route
is standalone-solver-roadmap.md, all beside this journal.

## 2. State as at bootstrap

**Measured at the opening of session 2, 2026-12-17.**
- **Branch:** feature/standalone-solver at 1f27cf4200440bc0a701713a16551b6c911a004c, clean before this journal was
  opened. Nothing was pushed or merged by this session.
- **Code:** none, so there is no C++ suite, gate or known-red list to measure.
- **Tooling:** the 129 Python tests pass.
- **Upstream:** procedural-geometry-ideas is at 206b78d9c5604c3f42eea67ad9ea30da7d26be00, the pin. Its suite was not
  re-run: SSC.F6's figure is inherited.
- **Node 1:** its spec is proposed. The lead and the user have now read it, and the user has challenged its decision 18,
  which declines a test framework.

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

## 4. Next work

1. **Bootstrap:** load arc-lead and standing-cpp-team (never standing-ue-team), and standing-web-team for JavaScript.
   Run `journal.py brief`, `git status` and `git worktree list`, and re-measure before relying on this list. A new
   context opens the next session's journal, and re-measures the suites: §2 is session 2's bootstrap, when nothing was
   built. A subagent's cd does not persist, so briefs for worktrees give git -C and absolute paths (SSC.F57).
2. **The lead runs no probe and writes no script, prototype or measurement, however small: it dispatches, rules, reviews
   and records** (SSC.D57, SSC.D121). **Never tell the user a session can close while an agent runs:** bring each to a
   safe stop and check the tree first.
3. **Node 1, unit 1, first job:** its second revision is complete at 2b3d048, clean and unverified (SSC.F60; answers in
   Saved/Reviews/feature-standalone-solver/unit-1-answers-2.md). Rule on F60's partial answer and two flags, and have a
   delegate fold what follows into foundation §1 and decision 55.
4. **In the same unit, all delegated (SSC.D122):** a Sonnet delegate folds the always-by-value parameter list into
   foundation §1 and decision 55, keeping to 500 lines, and a fresh cpp-implementer builds the rule from that and the
   prototype. Review that change with a check that the second revision's answers hold, close the loop, then dispatch the
   first cpp-verifier on check and tooling. Ask the user about the two text edits the rule needs.
5. **Node 1, unit 2, the bottleneck:** the first C++, with builds.py, configure, build, test, verify, decision 34's
   source checks, the texts unit 1 left (SSC.F52) and node 3's two operations in dev.py (oracle decision 53). Before its
   brief, settle the -Wmissing-prototypes convention and the backslash-split pragma (SSC.F52, SSC.D117), and name the
   GoogleTest 1.17.0 copy to vendor from: session 2's scratchpad copy is temporary, so confirm the commit 52eb8108 or
   ask the user to allow a fetch. It closes on verify all (SSC.D86). Unit 3, the gate, follows, then the Opus audit over
   the node.
6. **Node 5's vector exporter can start now, beside unit 2, in its own worktree** (SSC.D116): JavaScript in
   tools/oracle, so standing-web-team.
7. **When unit 2 closes:** unit 3 and node 4's first slice (public headers and reader) in parallel, then node 5's C++
   beside the rest of node 4 (SSC.D116).
8. **Node 3:** merged at 3b13242 and verified (SSC.F58). It completes after its dev.py operations and an Opus audit of
   its range.
9. **Node 2 is completed. Planning goes no further than node 5** (SSC.D102). After node 6, nodes 7, 9 and 10 run in
   parallel (SSC.D103). Node 9's spec starts from SSC.F56.
10. **Worktrees left, both clean:** Saved/worktrees/node3 (merged, its records through safety-2 and verify-2 copied to
    Saved/Reviews/feature-oracle, removable) and Saved/worktrees/viewer-spike (evidence, never merged, report in
    e10aafd's message).
11. **A merge to main** needs the Opus audit, the gate at exactly the known-red list, and the user's agreement.

## 5. Open items

Waiting on the user, none of it blocking:
- **The LLVM PATH entry:** the trial passed (SSC.F43). Removing the entry, then one watched Piste Perfect rebuild after
  signing in again, is the user's, and its result is unreported. The backup is D:/Backups/LLVM-mixed-2026-12-17 and
  winget holds a blocking pin (SSC.D65).
- **Further white papers to cite** (SSC.D28, SSC.F29) and **further additions to the vision** (SSC.D13).
- **Push and publication:** never without the user's word. The first push publishes the journals and the whole history,
  the 24 MB corpus with them (SSC.D16).
- **Edits to CLAUDE.md, agent definitions and skills:** SSC.D118 was permission for one patch alone. Ask before the
  next, unit 2's texts included.

For the lead:
1. **Register the TS and TSAFE rulesets** in Notes/meta/ruleset-registry.md before the next TypeScript review: review.py
   refuses their citations here.
2. **Standing texts of SSC.F34 still to reconcile:** the source-of-logic wording, which is node 12's. R18 is done
   (SSC.D101), and .gitignore (SSC.D99).
3. **Node 6's spec settles the extreme-extent squares** (SSC.D97): a refusal kind for extent would be the user's, and
   adds the oracle data of SSC.D70, as the corpus reaches 1 of 8 ported refusal kinds.
4. **Node 10's atan2 and node 15's log, sin and cos:** sources and licences unexamined (SSC.F34).
5. **Notices:** PNPOLY's and V8's notice obligations on a host's binary go into solver/THIRD_PARTY_NOTICES.md and node
   17's vendoring guide (SSC.F55, SSC.D115). PNPOLY's text is at Saved/Audits/session-2/pnpoly-licence.
6. **Sanitised VS clang cannot catch a C++ exception on this machine** (SSC.F40), cause unknown. No test may depend on
   catching one.
7. **Unmeasured until node 1 is built:** CMake and CTest around GoogleTest 1.17.0, 1.17.0 with both switches on, the FMA
   presets, the gate as a whole, and whether WSL's own filesystem builds faster (SSC.D86).
8. **Upstream's root-floor reconciliation package is recorded open** (SSC.F22): node 11 gives its exhibits issue notes
   and failing tests.
9. **Node 17's spec** proposes computing a release's version bump by replaying the last tag's corpus and fuzz seeds
   (SSC.D49).
10. **Bit-exact parity is shown for primitives only** (SSC.F20, SSC.F54), never yet for a whole solve in C++.
11. **No godot-cpp build has been tried here** (SSC.F28), its licence is unconfirmed, and parcel-method patents are
    unsearched.
12. **No cpp-verifier has yet been dispatched:** the other three cpp agents have now been used.

## Decisions

- **55. Node 1's spec is not approved with decision 18 as written: the lead recommends GoogleTest as a test-only
  dependency, and the choice waits on the user.** The user challenged decision 18 on 2026-12-17, and SSC.D52 leaves a
  new third-party dependency to them. SSC.F36 holds the evidence.
  - Recommended: GoogleTest at a pinned release (1.18.0, commit 063de7e9578f82b369302001269680b4b1553359), its
    googletest sources and BSD-3-Clause licence vendored under tests/, so that the gate needs no network. Nothing under
    solver/ changes.
  - If the user agrees, the spec keeps the gate, the known-red list, the manifest that catches a lost test, the pun
    check, the smoke target and the lone-copy host.
  - It replaces the test_case and test_context roster and decisions 18 and 20, and revises 22, 29, 30 and 35: one
    process per suite, exception catching off, a report required for every registered test, and a plant for an early
    exit.
  - Linux x64 and both ARM64 toolchains are measured before the amended spec is approved.
  - Points 1 to 4 of SSC.F35 are untouched by this and still to be ruled.
  - **AMENDED by decision SSC.D56:** The user approved the recommendation on 2026-12-17. The spec amendment and the
    Linux and ARM64 measurement remain before approval.
- **56. The user, 2026-12-17: GoogleTest is approved as the test framework: a test-only dependency, vendored under
  tests/ at a pinned release, as SSC.D55 recommends.**
  - It replaces decision 18 of node 1's spec and settles point 5 of SSC.F35.
- **57. The user, 2026-12-17: The framework probe may run in WSL, and a delegate runs it, not the lead.**
  - The approval lifts the denial recorded in SSC.F36 for that probe alone: building and running the scratchpad's
    test-harness binaries, with nothing installed.
  - The lead's own Windows run in this session should equally have been delegated.
  - **AMENDED by decision SSC.D57:** The last bullet is the lead's reading of the user's 'pass to a delegate??', not the
    user's words.
- **58. The user, 2026-12-17: clang-format and clang-tidy are adopted from day one, in node 1, and the formatter is no
  longer deferred.**
  - The user's reasons: agents are otherwise a liability at keeping to a house style, and linting is cheaper than tokens
    or human effort.
  - It reverses the formatter line in §3 of node 1's spec.
- **59. Formatting and lint run before review, and node 1's amendment goes to an Opus spec writer while a Sonnet
  delegate runs the framework probe.**
  - Formatting and lint need no build, so they do not break review-before-build. A reviewer never spends tokens on what
    either tool catches.
  - The tools come from one pinned location and version, never from PATH (SSC.F37).
  - The spec writer amends the spec for SSC.D56 and SSC.D58 and leaves it proposed. Points 1 to 4 of SSC.F35 stay for
    the lead, though the writer reports whether lint can enforce point 1.
  - The probe is Sonnet and not Haiku, because its Linux script has known bugs to repair and its results need judgement.
    It covers Linux x64, both ARM64 toolchains, a build without exceptions and the FP-environment tests under
    GoogleTest.
  - The spec writer has no WSL permission: SSC.D57 covers the framework probe alone.
  - **AMENDED by decision SSC.D307:** Keep formatting before review. Schedule full lint for builds and earlier at lead
    discretion.
- **60. The user, 2026-12-17: Formatting and lint before review is agreed, and the pin to Visual Studio's LLVM 19.1.5 is
  accepted on condition that the whole toolchain works outside the UBT environment.**
  - It confirms SSC.D59's ordering. The pin does not stand until that condition is shown by measurement.
  - **AMENDED by decision SSC.D307:** Lint frequency now follows the build cadence. Formatting remains in place.
- **61. The user, 2026-12-17: The repository has a standing, one-shot script that shrinks every operation to a single
  command, with any arguments packed into that script.**
  - The lead's reading, not the user's words: one entry script under Scripts/ covers format, lint, the pre-review check,
    configure, build, test and the gate. A caller gives the operation and at most what it acts on (a preset or a test
    filter), and never a tool path, flag, environment or shell chain.
  - Also the lead's reading: the commands in CLAUDE.md and the agent definitions become that script's, in place of spec
    decision 36's by-hand CMake and CTest lines.
- **62. The user asked whether a delegate can clean up the LLVM PATH mess without breaking the UE toolchain: a Sonnet
  delegate diagnoses it read-only first, and nothing on the machine changes until the user approves an exact plan.**
  - CLAUDE.md forbids modifying C:/Program Files/LLVM, and the question does not waive that. A plan that needs a change
    there asks for the waiver by name.
  - PATH and that install are machine-wide, and serve work outside this repository.
  - The clean-room boundary stops any agent learning UE's dependence on them from engine source, build logs or a build,
    so the plan marks that dependence unknown where the machine's own state does not show it, and the user runs any UE
    check.
- **63. At the user's request to spec any of nodes 2 to 7 meanwhile, nodes 2 and 3 get an Opus spec writer each
  (standing-cpp-team step 0), and nodes 4 to 7 wait.**
  - Node 2 rests on the bootstrap audits alone, and node 3 on pinned upstream and the approved scope: neither waits on
    node 1's amendment.
  - Node 4 draws node 3's files, node 5 takes node 1's floating-point rules (still to be ruled) and node 3's vectors,
    node 6 builds on 5, and node 7 on 6. Node 4 is the next that can start, once node 3's format is reviewed.
  - Node 2's writer reads named audit sections only, because audit-coupling also records engine internals and the host
    game's proprietary detail, which no spec may carry.
  - Both specs stay proposed. A ruling that would add a deviation to scope decision 21, or a dependency, goes to the
    user.
  - Upstream is at the pin. Its untracked Saved/ dates from 2026-12-12 and 13, before this arc, and is not touched.
- **64. GoogleTest stands after the probe (SSC.F40), under six rules that node 1's amended spec carries.**
  - A result is a report: each run deletes the old one first, and a missing report, a missing test or a skip fails. This
    holds for the one-shot script's test operation as well as the gate, because plain CTest cannot see it.
  - Exception catching is off, and no test depends on catching an exception.
  - The tests and GoogleTest build with exceptions and RTTI on. The smoke target alone proves the library without them,
    as scope 13 needs.
  - GoogleTest has its own warning flags. The project's flags stay on the test files.
  - A listener fails and restores any test that leaks a floating-point environment. A test that changes it restores by
    RAII and asserts after restoring.
  - CTest runs one process per suite, so a fatal case fails its whole suite, and no known red may be fatal.
  - **AMENDED by decision SSC.D66:** Its third rule is replaced: the suite builds and runs with exceptions and RTTI off
    on every preset. The other five rules stand.
- **65. The user, 2026-12-17: A delegate backs up C:/Program Files/LLVM and pins it in winget now.**
  - Removing the PATH entry is not approved: the user asked for the trial and the removal to be explained.
  - The user put the fork at that path so that UE would find it, having reached what "just worked" by trial and error.
- **66. The whole test suite builds and runs with exceptions and RTTI off on every preset: this replaces the third rule
  of SSC.D64, and the framework must meet it.** The user challenged that rule on 2026-12-17, as game-engine hosts build
  that way.
  - The smoke target was no substitute: it exercises almost none of the solver, while scope 47 promises the same bits in
    every build configuration and scope 13 a library that works with both off.
  - SSC.F40 separates the two switches: GoogleTest 1.18.0 built and ran with exceptions off everywhere measured, and
    failed only with RTTI off, only on VS clang, at an unguarded std::any printer that the MSVC library does not declare
    in that mode.
  - A delegate measures, in order of preference: an unmodified GoogleTest release that meets the rule, 1.18.0 with a
    minimal recorded patch, and doctest and Catch2 under the same flags.
  - SSC.D56 stands unless the user rules otherwise on that evidence. A patch to vendored code or a change of framework
    goes to the user.
- **67. The lead's first review of node 1's amended spec rules points 1, 3 and 4 of SSC.F35, holds point 2 for a
  measurement, and corrects SSC.D66's reach.**
  - Point 1 is approved: spec decision 9 stands as a rule of this library's own code, inside scope 28. Lint cannot
    enforce it (SSC.F44), so node 5 tests it.
  - Point 2 is not accepted yet: a guard that changes a host's own code later in a unity build is a defect if it can be
    avoided. Push and pop are measured first.
  - Point 3 is approved: both refusals meet scope 28's own criterion, a known failure of the guard that the compiler
    makes detectable.
  - Point 4 is accepted until node 6 gives the lone copy a public solve to call.
  - The suite runs with exceptions and RTTI off on all twelve presets, and also with both on in three more, one each for
    MSVC, GCC and clang, as scope 47 covers both kinds of host.
  - A text rule that proves noisy is retired by a decision and not papered over with waivers.
  - The spec stays proposed until the framework is measured, point 2 is ruled and the user has answered on the settings
    hook.
- **68. The user, 2026-12-17: The implementation of node 1 may register a formatting hook in .claude/settings.json, and
  delegates may use WSL for this repository's builds, gate and probes.**
  - Both answer the lead's questions as put: the hook is the one that formats a C++ file as an agent writes it, and no
    other settings change is approved. WSL use excludes installs, which are still asked for.
- **69. The lead's review of node 2's spec confirms its three interpretations and rules two of its four open rows;
  DIFF-66 and CAP-19 wait on the user.**
  - DIFF-24 is follow, and is no question: scope 19 already requires upstream's bits outside a registered deviation, so
    node 5's sort gives the pinned runtime's permutation, and returns to the user if that needs third-party-derived
    code.
  - CAP-18 is node 10's: the three helpers are additions that change no result, and its spec declares them.
  - DIFF-66 is put to the user, recommended yes: zero perimeter is no visible area in SSC.D44's words, but not under the
    rule as measured.
  - CAP-19 is put to the user, as scope 55 requires every capability: recommended that stepped output serves until
    parity, with a public observer held as candidate DIFF-23.
  - The spec stays proposed until both are answered, and is then amended and approved under the roadmap rule.
  - **AMENDED by decision SSC.D112:** DIFF-24's follow ruling holds below 64 items and for every consistent comparator.
    From 64 items an inconsistent comparator's permutation is the deviation DIFF-67, by the user's ruling.
- **70. The lead's review of node 3's spec accepts its format and interpretations and rules its questions 4 and 5;
  questions 1 to 3 are the user's.**
  - Question 4: the C++ reader is one development-only library under tools/, standard library only, which the tests and
    the demo may both use and solver/ never does (scope 44, 45). Node 4's spec declares it.
  - Question 5: each consuming node's spec adds its data through this exporter, under a first line of its own. Nodes 5
    and 6 settle theirs in their specs, as their exits need it.
  - Question 1, the installed compiler as a development-only dependency: recommended yes.
  - Question 2, the size committed: recommended yes, as scope 33 needs the corpus here.
  - Question 3, agreement with a wrong upstream answer: it bears on SSC.D10, so it is not the lead's. Recommended: the
    test of such a case asserts the correct result and is red, and a separate parity check, never counted as a passing
    test and ended at parity by scope 50, fails on a bit that differs from upstream.
  - The spec stays proposed until the three are answered.
- **71. The guard is pushed and popped in every library source, which settles point 2 of SSC.F35 and replaces spec
  decision 10.**
  - A vendored library does not change the meaning of its host's code (SSC.F47). The one regression depends on code that
    spec decision 9 bans, and node 5's test of that rule covers it on ARM64 GCC -Os in a unity build.
- **72. The user, 2026-12-17: The oracle's exporter may use upstream's installed TypeScript 5.9.3, by path and hash.**
  - It answers question 1 of node 3's spec as put: a development-only dependency of regenerating the oracle, with
    nothing installed. Questions 2 and 3 of SSC.D70, and DIFF-66 and CAP-19 of SSC.D69, are still open.
- **73. The user, 2026-12-17: The oracle's corpus may be committed whole: 24.6 MB in the tree, 5.5 MB packed.**
  - It answers question 2 of node 3's spec as put. Question 3 of SSC.D70, and DIFF-66 and CAP-19 of SSC.D69, are still
    open.
- **74. The user, 2026-12-17: The solve refuses an outline whose points all coincide, as outline_without_area: DIFF-66
  is a deviation.**
  - It extends SSC.D44's rule to zero perimeter, and scope decision 21 is read with it.
- **75. The user, 2026-12-17: The port's observer inside a solve is left out until parity: stepped output serves, and a
  public observer stays candidate DIFF-23.**
  - This is the user's agreement that scope decision 55 needs for CAP-19.
- **76. The user, 2026-12-17: Where upstream's answer is wrong, the test asserts the correct result and stays red, and a
  separate parity check fails if the library's bits differ from upstream's.**
  - The check is never counted as a passing test, and stops gating at the parity milestone (scope 50).
  - It is the one qualification of SSC.D10: no test is green on a defect, and agreement with upstream is measured apart
    from the tests.
- **77. The parity check compares every oracle case, sound or not, and the folding of the user's answers into nodes 2
  and 3 goes to one Sonnet delegate, as clerical work (SSC.D35).**
  - Covering every case means that nothing has to classify a case before its bits are held, and a wrong answer that
    upstream does not signal is held too.
  - A case is a green test's expectation only where nothing marks it wrong: no known-defect roster, no issue note and no
    failed invariant.
  - The check is built by the first node that has C++ results to compare, and runs in the gate beside the tests,
    reported apart from their figures.
  - **AMENDED by decision SSC.D69:** An issue note does not bar a green test on a refusal by name, as CT.R11 and the
    confirmed decision 18 of node 2's spec say: such a case is green on the refusal and its note stays open.
- **78. The vendored GoogleTest is 1.17.0, unmodified, at 52eb8108c5bdec04579160ae17225d66034bd723, in place of the
  1.18.0 that SSC.D55 named.**
  - It is within SSC.D56: the same framework at a pinned release, with no patch. The lead told the user before the probe
    that a change of version alone needed no new approval, and tells them of this one.
  - The runner does not pass the flag that 1.17.0 lacks and fails a report with no test case, and add_test uses one
    fixture class for every test of a suite (SSC.F48).
  - The pin moves to a later release by a decision, once one meets SSC.D66 unmodified.
- **79. The specs of nodes 2 and 3 are approved under the roadmap rule, as amended for SSC.D69, SSC.D70 and SSC.D72 to
  SSC.D77.**
  - Each traverses its node of the approved roadmap, and every question either raised that was the user's has been
    answered by them.
  - The lead read both in full before the folding and checked every folded decision that bears on a ruling after it.
  - Node 3's implementation waits on node 1's entry script, by its depends_on edge.
  - **AMENDED by decision SSC.D96:** Node 3's implementation starts before node 1 is finished, and only its completion
    waits on the entry script.
- **80. The user, 2026-12-17: GoogleTest pinned at 1.17.0, unmodified, is approved.**
  - It confirms SSC.D78.
- **81. The user, 2026-12-17: The raised warning sets of SSC.F49 are approved for node 1.**
  - The answer was "Yes, raised sets approved", to a question that also asked for fatal linker warnings. The lead reads
    the yes as covering both.
  - Each set is named flag by flag, never -Weverything or /Wall, with -Wswitch-enum and C4061 in it and floating-point
    equality out.
- **82. The warning sets become a component spec of node 1, Notes/core/warnings-decisions.md, proved by a Sonnet
  delegate before both specs are approved.**
  - foundation-decisions.md is at the 500 lines above which the schema says to split, and the sets change for a reason
    of their own, a compiler's or a noisy warning's.
  - Node 1's decision 4 points at it, and no other decision of node 1 is renumbered.
  - The proof is on the gate's toolchains: each warning fires on a plant, the clean samples and GoogleTest's use stay
    silent, and a linker warning is fatal on each linker. A flag that is noisy or cannot fire is reported to the lead,
    never dropped silently.
- **83. The user, 2026-12-17: The session continues: node 1 is to be approved and engineered before it wraps, if
  possible, and the user signs out later.**
  - Merging, pushing and publication are not part of this and still need the user's word.
- **84. Node 1 is implemented in three units, in series, each through write, both reviews, revise and verify, with the
  Opus audit over all three before the node counts as engineered.**
  - Unit 1, the tools: Scripts/dev.py with its toolchain and lint modules, both tool configurations, the samples and
    waivers, the format hook (SSC.D68), and the standing texts and commands of spec decision 62. It comes first because
    spec decision 61 wants check to pass before any review, and cpp-verifier runs only commands that CLAUDE.md names.
    Its own first review is the one that cannot have check as a precondition from an earlier commit: check runs from the
    unit's own tree.
  - Unit 2, the library and suite: solver/, the CMake files and presets, the warning sets, vendored GoogleTest, the
    tests and the smoke target, with the configure, build and test operations.
  - Unit 3, the gate: its modules, every detector's plant, the lone copy and the host-flag matrix.
  - They are serial because each uses the one before and all three touch the entry script.
  - Each unit ends in a commit and a journal entry, so the user can sign out between units and lose nothing.
  - **AMENDED by decision SSC.D84:** check in unit 1 is lint alone: spec decision 34's source checks read solver/ and
    CMake files, so unit 2 adds them to check.
- **85. The user, 2026-12-17: The session closes in about two hours, at about 00:56 UTC on 2026-12-18. That is no reason
  to hurry: if node 1 is not finished by then, the journal wraps up somewhere suitable.**
  - The lead's reading, not the user's words: no review, proof, verification or audit is shortened or skipped for the
    time. The hand-off is written before the deadline from wherever the work stands, naming the last commit, what is
    unbuilt or unreviewed, and any delegate that was cut off.
- **86. The user, 2026-12-17: Verification is tiered as the lead proposed, and that proposal is adopted whole.**
  - Before every review: check. Each build in a fix loop: windows_clang_sanitised. Once as a unit closes: that,
    windows_msvc and linux_gcc_fma, as one verify operation.
  - A unit that changes the guard, the environment check, numeric primitives, flags or presets closes on all fifteen
    presets instead. The full gate, every plant in it, runs on a node as a body and before any merge, on the final
    commit after the audit's fixes.
  - The gate runs presets in parallel. Linux builds move to WSL's own filesystem only if a measurement shows it faster.
    Plants are never cached or skipped.
- **87. The tiers become a second component spec of node 1, Notes/core/verification-decisions.md, written by the lead
  from SSC.D86 while the warnings delegate owns foundation-decisions.md.**
  - That spec is at the 500-line limit and is being edited, and the tiers change for a reason of their own (SSC.D82's
    grounds).
  - verify takes at most one target, all, for the fifteen presets, so that U2's close is one command under SSC.D61.
  - A parallel run may not turn load into failure: the gate bounds its concurrency, and a timeout still fails and is
    never retried.
  - foundation-decisions.md gets its pointer once the delegate has returned it.
- **88. Node 1's foundation and verification specs are approved under the roadmap rule, and its warnings spec stays
  proposed for one answer from the user.**
  - Both traverse node 1 of the approved roadmap, and every point of SSC.F35 and every later steer of the user's is
    ruled in them.
  - The smoke defines min and max on Windows alone (SSC.F50): hosts there get them from windows.h, and lint's host-macro
    rule covers the source everywhere.
  - The warnings spec's decisions 7 to 11 answer flags that rejected correct code, which the lead told the user would
    come back to them. Recommended: keep every flag and adopt the five conventions.
  - Unit 1 (SSC.D84) starts meanwhile, as neither answer changes it beyond a flag in lint's list, and those flags are
    approved (SSC.D81).
- **89. The user, 2026-12-17: DIFF-29's closing sentence is reworded to the clearer statement: a site written as a
  comparison is not converted to the helper, nor the reverse.**
  - The lead reads "Yes that is a clearer statement" as this rewording alone. The two further examples for CSAFE.R16,
    asked in the same question, stay open.
- **90. The user, 2026-12-17: CSAFE.R16's examples gain truthiness and empty extrema.**
- **91. The user, 2026-12-17: All five conventions of warnings-decisions.md decisions 7 to 11 are accepted, so every
  approved flag stays.**
  - With that answer the lead approves the warnings spec under the roadmap rule, as SSC.D88 left it waiting on this
    alone.
- **92. The user, 2026-12-17: Notes/core/reference-retirement-decisions.md is approved, and the user asks for its
  implementation to begin.**
  - It confirms SSC.D79 for node 2. Moving ue-src remains the user's own act.
- **93. Node 2's documents are written by a Sonnet delegate in parallel with unit 1, uncommitted until the lead's
  clean-room sweep.**
  - The files are disjoint from unit 1's. The delegate stages nothing, so no commit of the implementer's can take an
    unswept note.
  - It works from the spec and the pinned TypeScript, with the spec writer's exhibit probes as leads, and is given no
    audit (spec decision 26).
- **94. Node 2's delegate moves to its own worktree, Saved/worktrees/node2, on docs/difference-register, after the user
  asked why it was not in one.**
  - It should have started there: one tree and one index shared with unit 1's implementer put node 2's unswept notes in
    that implementer's status, check and commits, guarded only by instructions.
  - The worktree holds no ue-src and no audit, as both are untracked.
  - Nothing is committed on that branch before the lead's sweep (SSC.D93). The lead then commits there, merges into the
    arc's branch with --no-ff, and removes the worktree.
  - The notes hook checks the main tree alone, so the delegate runs the notes check in the worktree itself.
  - A delegate that writes beside another starts in its own worktree from now on.
- **95. The user, 2026-12-17: Node 3 is approved, and the user asks for it to start in its own worktree.**
  - It confirms SSC.D79 for node 3.
- **96. Node 3 no longer waits on node 1 to start, only to finish: its depends_on edge is removed and the dependency is
  written as oracle decision 53.**
  - The edge was its writer's interpretation, for the entry script alone, and the schema reads an edge as "cannot
    start". This supersedes SSC.D79's last bullet.
  - It is built on feature/oracle in Saved/worktrees/node3 and merges into the arc's branch. tools/oracle runs by
    main.mjs until node 1's unit 2 is merged, when the two operations join Scripts/dev.py, which the node does not
    complete without.
  - It is JavaScript, so it goes to standing-web-team: a Sonnet writer, the two TypeScript reviewers, then a verifier.
    The corpus is generated and committed only after review and verification.
- **97. Node 2's register and eleven notes pass the lead's clean-room sweep and merge into the arc's branch, and three
  of its delegate's interpretations are ruled.**
  - The sweep was a full read of every new line and a search for engine, host and machine words. All eleven exhibits
    reproduced, by the delegate's measurement.
  - The register's Until values stand: none set for a standing deviation, the first release for DIFF-11, parity for a
    candidate.
  - Fuzz 139 stays red, as upstream's test is: its refusal follows from the weighted defect and is not a refusal of that
    input by design. Whether K2 is green on the guard is node 8's spec's to state.
  - Node 6's spec settles the extreme-extent squares: scope §1 has no refusal kind for extent, and a new one is the
    user's.
  - The node completes when the user has moved ue-src and spec §4's standing-text edits are committed (its decision 29).
- **98. The user, 2026-12-17: ue-src is deleted from this repository's working directory.**
  - It is the user's word that reference retirement decision 29 completes node 2 on. The closure stands for any copy,
    wherever it is (its decision 30).
- **99. Node 2 is completed, verified by inspection and the notes check, with its §4 wording edits made in the commit
  that records the move.**
  - The ban on git clean and git stash --all stays, on the reason that outlives ue-src: untracked work with no other
    copy, such as the audits under Saved/ and the original paper.
  - The .gitignore line stays (its decision 30), and its stale comment, named in SSC.F34, is corrected.
  - The offered deny rule for ue-src is moot and is withdrawn.
- **100. Node 4, the headless demo, has no spec, so an Opus spec writer is dispatched for it at the user's prompt, in
  its own worktree on docs/headless-demo (standing-cpp-team step 0, SSC.D94).**
  - It declares the oracle's C++ reader (SSC.D70), which node 5 uses after it.
  - It works from the approved oracle format and node 1's three specs, not from either implementation, as both are still
    being written.
  - Its spec returns proposed and uncommitted, for the lead's review.
- **101. Node 5's spec writer is dispatched at the user's prompt, on docs/numeric-foundation in its own worktree, and
  CSAFE.R18 is reconciled with scope decision 31 first, as SSC.F34 requires.**
  - SSC.D63 held node 5 for node 1's floating-point rules and node 3's vectors. The rules are ruled (SSC.D67, SSC.D71),
    and SSC.D70 has each consuming node spec its own oracle data.
  - CSAFE.R18 now lets an inconsistent ported comparator reach only the library's own stable sort.
  - The writer copies and reads no third-party source to match the runtime's sort: if black-box measurement cannot
    settle that permutation, it is a question for the user (SSC.D69).
  - The oracle's C++ reader is node 4's to declare, and node 5's spec cites it without designing it.
- **102. The user, 2026-12-17: Planning goes no further than node 5 for now: nodes 6 to 8, and 9, wait for concrete
  types, to avoid rewrite churn.**
  - The user floats running node 9 behind a facade on a parallel track after node 6, to meet node 7, and asks for the
    lead's view. That part is not yet ruled.
- **103. The user, 2026-12-17: The lead's three proposals on parallel tracks are accepted: (a) node 9 after node 6 on
  oracle replay, (b) node 10 after node 6, (c) an SDL3 and Dear ImGui build spike at any time, to start immediately in
  its own worktree.**
  - (a): the viewer sees only public types, the replay lives in the demo and stays as node 7's divergence debugger, and
    node 9 is completed only once it runs on node 7.
  - (b): node 10 takes only public results.
  - (c) was put with its need to download both libraries, so those two downloads are approved. Nothing is installed.
- **104. The viewer spike runs on feature/viewer-spike in Saved/worktrees/viewer-spike, by a Sonnet delegate, and is
  evidence that is never merged.**
  - It answers whether both libraries build and render on this machine's stock toolchains, and pins the releases that
    node 9's spec can cite.
  - Its code is no draft of node 9, which is written to its own spec.
- **105. Two findings of node 3's shape review amend oracle §1: proveExport takes the pinned sources and is the one
  proof, and a trace states its exterior edge count.**
  - proveExport(upstream, sources, directory): an empty result again means every proof of decision 40 held, the 81 pins
    among them.
  - A trace's line after boundaries is exterior <count>, so that a reader infers nothing from which records happen to
    appear. Node 4's reader follows the amended grammar.
- **106. Node 3's safety review amends three points of the oracle spec, and both reports go to a fresh reviser with
  every finding standing.**
  - The proof holds each suite's count and the total of decision 9, so a corpus shortened before the index is written
    cannot prove itself (its F1). A change of those counts is a change of the spec.
  - option winding takes - for an omitted option, as decision 13 asks of every option.
  - An explicitly empty holes array fails the export under decision 19, as the grammar cannot say it and no corpus case
    gives one.
  - The wrong or inferred behaviour each finding names is fixed, or rebutted with evidence. The trace's exterior count
    is SSC.D105's.
- **107. Four findings of unit 1's shape review amend foundation §1's module list.**
  - lint.py keeps the operation, and file selection, text rules and compiled analysis become lint_files.py,
    lint_text_rules.py and lint_tidy.py (its F1).
  - lint_samples.py stays the list of what lint owns, and its runner becomes lint_proof.py (F10).
  - configure, build, test and verify get builds.py, in unit 2, so that dev.py stays a dispatcher and gate.py the
    verdict (F2).
  - The warning sets and build-mode flags have one machine-readable home, cmake/development_flags.json, read by lint
    and, from unit 2, by the development build (F11). solver/ neither holds nor reads it.
- **108. The lead's review of node 4's spec accepts its questions 1, 3 and 4, and puts question 2 to the user, whose
  planning limit (SSC.D102) it touches.**
  - Question 1: skeleton_svg may link the reader until node 7, as the roadmap and SSC.D70 have it, and the drawing keeps
    scope §1's rule to the letter.
  - Question 3: strong_value.h inside a development library is within SSC.D70's standard library only, as solver/ is the
    project's own and standard library only.
  - Question 4: node 4 may extend node 1's surfaces as listed, and its number and mapping units close on verify all.
  - Question 2, recommended: node 4 lands scope §1's public output types, declarations alone, in solver/ with their
    changelog line. The reader's copies and most of the demo's scene then go, and node 9's replay gets the types
    SSC.D103 promises. Node 6 keeps validation, behaviour and any change to those types.
  - The spec stays proposed until the user answers.
- **109. The user, 2026-12-17: Node 4 adds the public output types scope §1 already fixes, as declarations only, with
  their changelog line.**
  - It answers node 4's question 2 as SSC.D108 recommends: node 6 keeps validation, behaviour and any change to those
    types.
  - **AMENDED by decision SSC.D109:** The lead narrowed the user's words in recording them. The sentence the user quoted
    and approved reads 'node 4 adds the types scope §1 already fixes, as declarations only, with their changelog line',
    so the two floors and winding_policy, which the reader needs, are within it.
- **110. Node 4's spec is approved under the roadmap rule, as amended for SSC.D108 and SSC.D109, and merges into the
  arc's branch.**
  - Foundation decision 23's pun check runs in the node that lands a public type, so node 4 runs it for these.
  - The spec waits on node 1 to start, by its depends_on edge, and on node 3's committed corpus to finish.
  - **AMENDED by decision SSC.D116:** Node 4 waits on node 1's unit 2 to start, and on node 1's gate and node 3's corpus
    to finish.
- **111. The lead's review of node 5's spec rules its question 3 and the interpretations of question 4, and puts three
  points to the user.**
  - Question 3: node 4's decision 14 holds, so node 5's spec declares the skeleton_numeric reader over node 4's parsers.
    The brief predated that approval.
  - Question 4: decisions 4, 34 and 36 are confirmed as written.
  - DIFF-16's figures are corrected in the register when the answers are folded in, marked as computed from the table.
    Its ruling is unchanged.
  - The sort from 64 items, the user's by SSC.D69: the lead recommends option B, a textbook stable sort as DIFF-67,
    against the writer's A. The vision keeps the library free of other people's terms, the gap was not reached by the
    oracle, and parity's end retires the obligation. B would replace SSC.D69's follow ruling for that range alone.
  - PNPOLY's licence text needs one fetch of its author's page, and about 7 MB of vectors exceeds what SSC.D73 agreed:
    both are the user's, both recommended yes.
  - The spec stays proposed on docs/numeric-foundation until the three are answered.
- **112. The user, 2026-12-18: Node 5's sort takes option B: a textbook stable sort from 64 items, as deviation
  DIFF-67.**
  - Below 64 items the measured rule stands, and no third-party sort is ported.
  - The other two questions of SSC.D111, the PNPOLY fetch and the 7 MB of vectors, are still open.
- **113. The user, 2026-12-18: A delegate may fetch W. R. Franklin's PNPOLY page once for its licence text, and about 7
  MB of numeric vectors may be committed.**
  - Both answer SSC.D111's questions as put, and leave node 5's spec with no question open.
  - **AMENDED by the user, 2026-12-18:** The user approved the measured 8,328,784 bytes of numeric vectors on 2026-12-18
    (SSC.F61), against the 7 MB agreed here; the sort answers are the overage and keep their exhaustive coverage.
- **114. Node 5's spec is approved under the roadmap rule, as amended for SSC.D111 to SSC.D113, and merges into the
  arc's branch with DIFF-67.**
  - The lead added DIFF-67's test to its decision 25, and amended the completed retirement spec's DIFF-24 row to point
    at the register, as that row would otherwise contradict the user's ruling.
  - The fold's reader names and types are confirmed.
  - The spec waits on nodes 1, 3 and 4, by its depends_on edges.
  - **AMENDED by decision SSC.D116:** Node 5's vector exporter waits on node 3's merge to start and its C++ on unit 2
    and node 4's first slice. The node finishes after node 1's gate.
- **115. The user, 2026-12-18: Both updates are acceptable: SDL's ban on AI-generated contributions, and PNPOLY's
  licence with its notice condition on binary distributions (SSC.F55, SSC.F56).**
  - The lead's reading, not the user's words: SDL stays node 9's library, with no agent-written report or patch ever
    sent to it, and the PNPOLY-form routine stays, with solver/THIRD_PARTY_NOTICES.md and node 17's vendoring guide
    stating what a host that ships a binary owes.
- **116. The user, 2026-12-18: The start edges of nodes 4 and 5 are narrowed as proposed: each starts on what it needs,
  and finishes only after node 1's gate has proved it.**
  - Node 4 starts after node 1's unit 2. Node 5's vector exporter starts once node 3 merges, and its C++ after unit 2
    and node 4's first slice, the public headers and the reader.
  - It supersedes the waiting stated in SSC.D110 and SSC.D114, and follows SSC.D96's pattern: the edges go and the specs
    state the waiting.
- **117. Unit 1's revision at 9443feb goes to its second reviews, and its six text fixes wait for the user as a patch
  the lead has not applied.**
  - The reviser's harness held that a brief cannot authorise edits to CLAUDE.md, agent definitions or skills. The lead
    neither applies the patch on an agent's request nor sends another agent to do it: it is put to the user.
  - The patch is Saved/Reviews/feature-standalone-solver/unit-1-texts.patch. Until it is ruled, each C++ review brief
    names LEFT_TO_REVIEW itself.
  - The rebuttal of shape F12 is upheld for unit 1: the guard's one home arrives with unit 2, which removes the sample's
    copy.
  - test_support.py and Verdict's home in toolchains.py are accepted.
  - Foundation decision 26's snapshot takes cmake/, which lint now reads (SSC.D107).
  - For unit 2: a pragma split by a backslash still passes the suppression rule.
- **118. The user, 2026-12-18: Unit 1's text patch may be applied: CLAUDE.md, four cpp-* agent definitions and
  standing-cpp-team, as Saved/Reviews/feature-standalone-solver/unit-1-texts.patch holds it.**
  - It answers SSC.D117's question as put, for that patch alone. It is no standing permission to edit such files.
- **119. The second shape review of unit 1 amends §1's module list twice and is declined once.**
  - F4 is accepted: the scanner and Source become lint_source.py, as the rules, tidy and lint all read them.
  - F7 is accepted: running a program and Git become programs.py, which builds and the gate will also use, and
    toolchains.py keeps environment, pins and reach.
  - F6 is declined: the static-state analysis is one text rule's own body and changes with that rule, so a module for it
    is a concept more than it saves (LE.R7, SSC.D50).
  - Every other finding stands for the next revision.
- **120. The user, 2026-12-18: The aliasing gap between readability-non-const-parameter and
  bugprone-return-const-ref-from-parameter is closed in advice, as the linter cannot do it: an input passed by const
  reference can live in what the function mutates.**
  - The user's example: void mutate_vector(std::vector<int>& int_vec, int const& could_be_aliased), both a performance
    and a use-after-free hazard.
  - The lead wrote it as CSAFE.R25 no-aliased-input, with a pointer from CPS.R44. The exception for upstream's object
    semantics is the lead's own, as blanket by-value would change ported behaviour there.
- **121. The user, 2026-12-18: The value-parameter prototype should have been delegate work.**
  - The lead's reading, not the user's words: this is SSC.D57's steer a second time, and it covers every probe,
    prototype, measurement and script, however small. The lead's own warning-gap, code-generation and aliasing probes of
    this session fell under it too. The lead dispatches, rules, reviews and records.
- **122. The user's blocklist of always-by-value parameter types is adopted, as one lint rule reading one list that
  reviewers cite, and both its spec amendment and its implementation are delegated.**
  - The user proposed it on 2026-12-18: an illegal declaration of a listed type is a review finding immediately.
  - One list, as data in a module of its own, is both the script's input and the reviewers' reference. It runs inside
    dev.py lint and check (SSC.D61), as a text rule with samples and waivers like the rest. A mutable reference is
    allowed.
  - It lands at unit 1's close, before its verifier, so that it exists before unit 2 writes the first C++.
  - It narrows CSAFE.R25's "no check reports this" to the cases off the list. That wording, and the reviewers' pointer
    to the list, are skill and agent edits to put to the user (SSC.D118).
  - The lead's prototype is a lead for the implementer and no draft:
    Saved/Audits/session-2/value-parameters/value_parameters.py, untracked. Its 30 samples pass and the approved specs'
    ten C++ blocks give no finding once the list stops at two words. With segment and ray listed, node 5's spec gave
    eight, so types over two words stay with the reviewers.

## Findings

- **F36. The harness that node 1's spec declares reports false greens, and GoogleTest closes the worst of them only when
  the gate requires its report.** (the lead's probes in the session scratchpad with MSVC, VS clang and VS clang with
  ASan and UBSan, 2026-12-17) The spec's harness was rebuilt from its §1 and decisions 18 to 20, and compared with
  GoogleTest 1.18.0, Catch2 3.16.1 and doctest 2.5.3 on Windows x64 only.
  - A test calling exit(0) exits 0 under the spec's harness, which its decisions 22, 29 and 30 count as a pass.
    GoogleTest also exits 0 but writes no report, so a gate that requires the report catches it.
  - A failed comparison under the spec's harness prints the expression and no values. GoogleTest printed both doubles to
    round-trip precision, and a ten-line predicate printed both bit patterns.
  - A test with no assertion passes under the spec's harness and under GoogleTest. Catch2 with --warn NoAssertions exits
    42, although its JUnit case shows no failure.
  - -0.0 equals 0.0 under all three default comparisons, so bit-exact tests need an own comparison whatever is chosen.
  - GoogleTest's default exception catching reported a thrown exception as an ordinary failure, and an access violation
    too, which a known red would hide. With --gtest_catch_exceptions=0 neither wrote a report.
  - GoogleTest registered, listed and selected 6,840 runtime rows by dotted snake_case name through its public API, and
    compiled under the spec's warnings. Catch2 needed an internal invoker for captured rows and left broken reports on
    some crashes. doctest listed no row, as its tables are subcases.
  - One process per test cost 11 ms with the spec's harness and 61 ms sanitised, against 18 to 20 ms and 190 to 196 ms
    with GoogleTest (means of 20). GoogleTest ran 6,840 trivial rows in one process, with a report, in 0.16 s, and 3.7 s
    sanitised.
  - The spec's "no exceptions" reason does not follow: scope 13 binds the library, and spec decision 24 proves it in a
    smoke target apart from the tests.
  - Not measured: Linux, ARM64 under QEMU, building without exceptions, and the FP-environment tests under a framework.
    The WSL run was denied by the permission classifier and was not retried.
- **F37. Node 1's deferral of a formatter contradicted the standing texts, and the LLVM tools on PATH are the wrong ones
  to adopt.** (the lead's read of the standing texts and tool versions, 2026-12-17)
  - cpp-style gives layout to the formatter that CLAUDE.md names, cpp-implementer runs that formatter and any
    pre-compile lint, and the style reviewer treats layout as machine-owned. CLAUDE.md names neither tool.
  - Visual Studio's clang-format and clang-tidy both report 19.1.5 under VC/Tools/Llvm/x64/bin.
  - The clang-format and clang-tidy first on PATH are in C:/Program Files/LLVM, the mixed install of SSC.F21.
- **F38. The LLVM tools on PATH are from two different builds, and Visual Studio's are the stock ones that SSC.D60
  pins.** (the lead's version checks after the user's clarification, 2026-12-17)
  - On PATH, under C:/Program Files/LLVM/bin: clang and clang-format are RedpointGames' Unreal-oriented fork 19.1.7
    (253c1d1), and clang-tidy is LLVM 22.1.1.
  - Visual Studio's clang reports 19.1.5 with no fork's repository, and its resource directory is inside Visual Studio's
    own tree.
  - The user has clarified that they had misread the pin's purpose: it avoids the Unreal clang on PATH. They did not
    withdraw SSC.D60's condition, whose end-to-end proof is still with the spec writer.
- **F39. One user PATH entry causes the LLVM mix, and the fork in that directory is exposed to an LLVM upgrade or
  uninstall.** (a read-only Sonnet diagnosis delegate, 2026-12-17; the lead read its report and its PATH script, and
  re-measured nothing)
  - C:/Program Files/LLVM/bin is the only PATH source of LLVM tools, and the LLVM installer's record says it did not add
    it.
  - The official uninstaller owns 115 file names that are now the fork's, clang.exe and lld-link.exe among them. winget
    offers an upgrade and holds no pin. No other copy of the fork was found in the places searched, which left out
    project, Unreal, cloud-synced and build folders.
  - Whether UE depends on the PATH entry, the directory or the LLVM registry key is unknown, and only the user's own
    build can show it.
- **F40. GoogleTest works on the five Linux and three Windows configurations measured with exceptions and RTTI on, and
  only a gate that requires its report can trust it.** (a Sonnet probe delegate on eight configurations, 2026-12-17; the
  lead read its report and re-ran nothing)
  - Linux x64 and both ARM64 toolchains listed and ran each of 6,840 rows by exact name. The four FMA presets, CMake,
    CTest and the presets' exact flags were not measured.
  - exit(0) exits 0 with no report and leaves an older report in place. A skip exits 0. A sanitizer stop exits 1, as a
    failed expectation does. One crash or early exit loses the whole process's report.
  - A test that leaks a floating-point mode passes and the next one fails, or nothing fails with one process per test.
    An OnTestEnd listener that checks and restores fails the culprit. Decimals formatted under a changed mode were
    wrong, and hex bit patterns were right.
  - VS clang cannot build GoogleTest with RTTI off, and rejects gtest-all.cc under the project's warnings.
  - Sanitised VS clang 19.1.5 cannot catch a C++ exception on this machine: a lone try/catch with no GoogleTest died
    with an access violation. The cause is unknown.
  - Every compiler, linker, include root and runtime it used resolved outside Unreal, AutoSDK and C:/Program Files/LLVM,
    from an environment built from scratch. clang-format, clang-tidy, CMake, Ninja and CTest are still to be shown for
    SSC.D60.
- **F41. Piste Perfect's normal build runs C:/Program Files/LLVM/bin/clang-cl.exe 19.1.7, the fork, so that directory is
  live.** (the user, running the lead's process watcher, 2026-12-17)
  - This is the PATH trial's baseline. It does not show how the compiler is found: the resolved path reads the same
    either way. The trial without the PATH entry has not been run.
- **F42. The audit sections the lead allowed node 2's writer, chosen by heading alone, also carry engine or host-game
  detail, so its spec needs a clean-room check before it is committed.** (the node 2 spec writer's disclosure,
  2026-12-17; the lead has not opened the ranges)
  - The writer names sixteen line ranges across audit-parity §1, §2, §4 and §5 and audit-coupling §2, and says that none
    of their detail enters the spec.
  - The repository will be public and its first push publishes the whole history (SSC.D16), so the check comes before
    the first commit of that file, not before the merge.
  - No other delegate is given those audits.
- **F43. With C:/Program Files/LLVM/bin hidden from PATH, Piste Perfect's build script still ran the same fork clang-cl
  19.1.7 from that directory, so that build does not find its compiler by that PATH entry.** (the user, running the PATH
  trial, 2026-12-17)
  - Not shown: the linker, whether the build succeeded (not reported), other ways of starting a build, other targets,
    and a process that might read PATH afresh from the registry. A rebuild after the entry is removed and the user has
    signed out and in covers the last.
  - Removing the entry is the user's own step, and nothing is changed.
  - **AMENDED by the user, 2026-12-17:** The user reports that both builds succeeded and linked with C:/Program
    Files/LLVM/bin/lld-link.exe, so neither the compiler nor the linker of that build needs the PATH entry. Other ways
    of building, other targets and the rebuild after removal are still untested.
- **F44. Node 1's amended spec delivers SSC.D56 to SSC.D61, and the LLVM pin's condition is met on the evidence
  reported.** (the node 1 spec writer's report, 2026-12-17; the lead read the amended spec in full and re-ran no probe)
  - From an environment built from scratch on Windows, MSVC, VS clang with both sanitizers, clang-format, clang-tidy,
    CMake, Ninja and CTest all resolved inside Visual Studio, Windows Kits or Windows. Linux's compilers were shown by
    SSC.F40, and its CMake and CTest are unmeasured.
  - An ancestor .clang-format-ignore silently disabled clang-format even with a named config. The spec feeds it standard
    input instead.
  - Lint is 77 clang-tidy checks and in-house text rules, each with a sample reported to fire. The text rules are
    prototype regexes.
  - Lint cannot enforce spec decision 9: clang-tidy caught 0 of 7 probes and clang-query 4 of 7.
  - With every preset built exceptions and RTTI off, as SSC.D66 says, no suite covers the common host default of both
    on.
- **F45. Node 2's spec is written with 66 differences, 19 capabilities and eleven upstream defects, and passes the
  lead's clean-room check.** (the node 2 spec writer's report, and the lead's own full read of the spec and query of
  git's path records, 2026-12-17)
  - The lead found no engine identifier, engine behaviour or host-game detail in it on a full read, which settles
    SSC.F42's condition for that file. The register and the issue notes are swept again when they are written.
  - No commit on any ref records a path under ue-src, by git's path records alone.
  - Two defects are new, measured by the writer at the pin: offset rings vanish a few ulps below an event time, and the
    parcel slicer's 512 guard leaves an over-wide parcel.
  - Three or four coincident points return complete upstream, and the area rule of the eighth deviation (SSC.D44) does
    not catch them, as it is false at zero perimeter.
- **F46. Node 3's spec is written, and its prototype oracle reproduces upstream's 81 pinned digests from committed-form
  text alone.** (the node 3 spec writer's report, 2026-12-17; the lead read the spec in full and re-ran nothing)
  - 1,071 cases, 24.6 MB in a tree and 5.5 MB packed, byte-identical over two runs, reverse order and a second
    transpiler. Windows x64 only was measured.
  - Node cannot load upstream by itself. Upstream's installed TypeScript 5.9.3 can, with nothing installed.
  - The corpus reaches 1 of 8 ported refusal kinds and 9 of 13 diagnostic kinds, so it does not meet node 6's exit
    alone.
  - Besides the 7 enrolled defects, 99 sweep cells signal trouble upstream, so about one case in ten has an upstream
    answer that is wrong or suspect. Wrong answers that upstream does not signal are not counted.
- **F47. The floating-point guard can be popped at the end of each library source, with one regression, confined to code
  that spec decision 9 already bans.** (the node 1 spec writer's probes on Windows and in WSL, 2026-12-17; the lead read
  its report and re-ran nothing)
  - On Windows 1,053 probes gave identical library results, and host code kept its own mode in 590 of 590 cases against
    140 unpopped. On Linux x64 and emulated ARM64, 3,000 of 3,001 were identical, and the host kept its mode in 1,789 of
    1,792 against 385.
  - The regression is ARM64 GCC -Os in a unity build whose host loosens the mode between sources: std::inner_product
    fused past the canary. The same escape already occurs unpopped in 633 Linux probes.
- **F48. With exceptions and RTTI both off, unmodified GoogleTest 1.17.0 and 1.16.0 meet SSC.D66 on all eight
  configurations measured, and doctest and Catch2 do not.** (a Sonnet probe delegate on eight configurations,
  2026-12-17; the lead read its report and re-ran nothing)
  - 1.18.0 removed a guard on its std::any printer (upstream 16d4f8ef), and an open upstream pull request, 5175,
    restores one.
  - 1.17.0 is 52eb8108c5bdec04579160ae17225d66034bd723. It lacks --gtest_fail_if_no_test_selected: an absent name exits
    0 with an empty report, and passing the flag prints help, runs nothing and exits 0 with no report.
  - A suite that registers two fixture classes fails every test of the second.
  - doctest's fatal assertion does not stop the test and it has no runtime rows. Catch2's fatal assertion and skip kill
    the process, and its runtime rows need internal headers.
- **F49. Node 1's warnings are above -Wall -Werror and short of the useful maximum: 11 of 31 sampled defects pass every
  compiler and lint, and 10 of those 11 can be caught.** (the lead's probe of 31 one-defect samples and four clean ones
  on MSVC 19.44, VS clang 19.1.5, GCC 15.2 and node 1's lint configuration, 2026-12-17)
  - Under the spec's flags MSVC caught 8, clang 13 and GCC 14. Their union caught 16, and lint four more. MSVC /W4 has
    no sign-conversion, missing-enum-case or fallthrough warning.
  - The 11: an enum case hidden by default, an undeclared external function, an alignment-raising cast, a non-virtual
    destructor, an undefined macro in #if, a duplicated condition, identical branches, a comma operator, an unused
    macro, a global constructor, and floating-point equality.
  - A raised set of named warnings caught nine of them and was silent on the clean samples (solver-like code, a
    GoogleTest test, the spec's guard, windows.h). -Wswitch-enum and MSVC C4061 catch the tenth and were silent on the
    same samples within the maximum sets.
  - Floating-point equality is the one to leave off: it fired on the solver-like sample, and exact comparison is the
    solver's contract.
  - -Weverything and /Wall fired on clean code for compatibility, padding, inlining, switch-default and exceptions-off
    reasons.
  - MSVC's /WX does not reach the linker: a linker warning exited 0, and 2 with /WX at link. GNU ld was not probed.
  - The samples are small and hand-written: they show that a gap exists, not how often it would bite.
  - **AMENDED by decision SSC.D81:** The question this finding put to the user is answered: the raised sets are
    approved.
- **F50. The approved warning sets hold on six compilers and three linkers with no flag dropped, after five small
  conventions in our own code.** (the warnings delegate's proof and the lead's read of the user's Bash hook, 2026-12-17;
  the lead re-ran nothing)
  - Every clang (30) and GCC (26) flag fired on a plant. MSVC's fired but C4928, whose code is an error under
    /permissive-.
  - Four flags rejected correct code until it was written another way: a three-way result compared with 0, an
    init-capture reusing its name, GCC's denormals macro, and unused macros in the smoke and in pun_check.h.
    warnings-decisions.md decisions 7 to 11 hold the other ways.
  - A linker warning can be made fatal on link.exe, lld-link and GNU ld.
  - Node 1's smoke could not build on Linux: function-like min and max ahead of the headers break libstdc++.
  - The user's Bash hook refuses a python3 command and asks for python, and WSL has no python. The delegate followed it
    by driving WSL's compilers from Windows python. Node 1's gate needs no Python inside WSL. The lead's own WSL probes
    called python3 through PowerShell, which that hook does not match.
- **F51. A comparison written as an if or as a ternary compiles to the same branchless code, and a helper with
  Math.min's meaning costs a few instructions more.** (the lead's code-generation probe with VS clang 19.1.5 for x64 and
  GCC 15.2 for ARM64 at -O2, 2026-12-17)
  - Both forms were one minsd on x64, and fcmpe with fcsel on ARM64.
  - A naive helper's std::signbit was an out-of-line call to _dsign on Windows, on its tie path, with a stack frame on
    every path. Node 5's helper reads the sign bit without a library call.
- **F52. Unit 1's draft is complete at 31e14f7, unreviewed and not yet verified by a verifier: its author reports
  tooling PASS (168 tests) and check PASS on a clean tree.** (unit 1's implementer, 2026-12-17; the lead checked the
  settings diff alone)
  - The format hook is live, and is exactly the one registration SSC.D68 approved. It costs a few seconds per C++ edit.
  - For unit 2: -Wmissing-prototypes fired on 13 helpers in named file namespaces, a convention warnings decisions 7 to
    11 do not name, and lint took 36 s on an 18-file prototype with GoogleTest.
  - The implementer cloned GoogleTest 1.17.0's approved commit from GitHub into its scratchpad to prove one lint sample,
    which its brief had not asked for. Nothing from it is in the repository.
- **F53. Node 4's spec is written, and its prototype drew all 1,071 prototype-export cases to identical bytes in 13
  builds on six toolchains.** (node 4's spec writer, its report, 2026-12-17)
  - A coordinate mapping whose sum took a product gave other bytes under contraction, and MSVC's /fp:precise did not
    undo a preset's /fp:contract.
  - Two slips, disclosed by the writer: the ignored arc pointer in the main tree was rewritten with the same value, and
    one probe resolved the banned clang on PATH, failed at link with no output seen, and was re-run by explicit path.
- **F54. The pinned runtime's sort is reproducible from measurement below 64 items and not above, and the gap can change
  a complete solve in rare weighted input.** (node 5's spec writer, its report and spec, 2026-12-18; the lead read the
  spec in full and re-ran nothing)
  - The rule matched every answer path for 2 to 10 items and 1,152,000 runs to 63, and first fails at 64.
  - The oracle's 1,071 cases and 360 recursion trees never reach the gap among the lists checked (114 over 1,024 items
    were not checked). Over 144,158 accepted solves of weighted regular polygons built to reach it, a merge sort from 64
    changed 1 complete result and the short rule 2, the latter's exhibited difference being at most 2.2e-16 in two node
    positions.
  - The owned hypot and the exponent's table reproduced Node exactly in everything measured.
  - The register's DIFF-16 row understates its candidate: up to 251 ulps from a half step and 341,982 doubles, computed
    from the table and not run.
- **F55. PNPOLY's licence is on file: the MIT grant with three conditions added, one of which binds whoever distributes
  a binary.** (a Haiku delegate's single fetch under SSC.D113, 2026-12-18; the lead checked its key lines against the
  saved page)
  - Copyright (c) 1970-2003, Wm. Randolph Franklin, from https://wrfranklin.org/Research/Short_Notes/pnpoly.html. The
    text is at Saved/Audits/session-2/pnpoly-licence/licence.txt, untracked, with the page and its SHA-256
    (51e15ac8...e731).
  - Binary distributions must reproduce the copyright notice in their documentation or materials, and the author's name
    may not endorse derived products. So a host that ships a binary containing the routine owes that notice, as it does
    under V8's BSD-3-Clause for hypot: solver/THIRD_PARTY_NOTICES.md and node 17's vendoring guide must say so.
- **F56. SDL3 3.4.22 and Dear ImGui 1.93.1 build from empty and render here on MSVC and VS clang, with exceptions and
  RTTI off, outside the UBT environment.** (the viewer spike's delegate, 2026-12-18, its full report being the body of
  commit e10aafd on feature/viewer-spike; the lead looked at one frame and re-ran nothing)
  - SDL release-3.4.22 is 4efb4a0d95e8 (zlib) and Dear ImGui v1.93.1 is 1ddd7ee13d12 (MIT). Their bundled third-party
    code was all permissive or offered under a permissive choice.
  - The sanitised build needs the static runtime. Our source is silent under the warning sets only with their headers as
    system headers, and their own targets must not inherit the sets (about 10,000 warnings each).
  - Dear ImGui fills no polygon with holes: bridging leaves a seam, so node 9 owns a triangulation and decides on its
    edge anti-aliasing.
  - Frames from a window never shown were byte-identical over repeated runs. Software rendering also matched across the
    compilers and draws thick lines aliased.
  - The Ninja preset needs a developer environment, so node 9's one preset runs through Scripts/dev.py or says which
    shell it needs.
  - SDL's repository carries CLAUDE.md and AGENTS.md barring generative AI from contributions to SDL. They loaded into
    the delegate's context as instructions would: they are another project's policy and bind nothing here, and no
    agent-written report or patch is sent to SDL.
  - spike/REPORT.md was not written, as the harness refused it: next work's mention of that file means e10aafd's
    message.
- **F57. Node 3's exporter is green on its first run at cb82cd4: 64 tests pass and none fail, export proves 1,071 cases,
  check passes against that export, and upstream is unchanged.** (a Haiku verifier, verify-1.md in node 3's worktree,
  its commit and status claims corrected by the lead, 2026-12-18)
  - The verifier's record and report name b190086. That is the main tree's commit of the moment, read because its cd did
    not persist. It ran the tool by the worktree's absolute path, and the lead found that worktree at cb82cd4, with only
    the exported tests/ untracked and nothing of the export in the main tree.
  - A cd does not persist between a subagent's Bash calls, as three delegates found this session (node 4's and node 5's
    writers and this verifier): a brief for a worktree gives `git -C` and absolute paths, never a cd.
  - The second safety review found two small defects (safety-2), neither on the export's output. The corpus is committed
    after their fix is verified.
- **F58. Node 3's exporter and corpus are verified and merged into the arc's branch at 3b13242: oracle check passed with
  64 tests and none failing, over 1,071 cases, with upstream unchanged.** (a Haiku verifier's record at ede65c1,
  verify-2.md, read whole by the lead, 2026-12-18)
  - The corpus passed the lead's search for engine, host and machine words before its commit.
  - The node stays implementing: its two operations join Scripts/dev.py with node 1's unit 2 (oracle decision 53), and
    the Opus audit of a completed node is still to run.
  - Its review records are copied, untracked, to Saved/Reviews/feature-oracle in the main tree.
- **F59. An aliased const-reference input is invisible to every clang-tidy 19 check and to clang -Weverything, and only
  its dangling form is visible to ASan.** (the lead's probe with VS clang and clang-tidy 19.1.5, 2026-12-18)
  - Growing the container gave a heap-use-after-free under ASan. Scaling {2, 3, 4} by a reference to its own first
    element exited 0 under ASan with {4, 12, 16}, where by value it gave {4, 6, 8}.
  - At -O2 both forms vectorised, and the by-reference one took 46 instructions against 37. No time was measured.
  - A text rule could catch the narrow case of a scalar or id spelt as a const reference. The general case needs a
    reviewer.
- **F60. Unit 1's second revision is complete and committed at 2b3d048 on a clean tree, unverified: its author reports
  check PASS and tooling PASS (209 tests).** (unit 1's second reviser at its close, 2026-12-18; the lead checked the
  head, the tree and the live agents, and re-ran nothing)
  - Every finding of both second reports is answered: shape F6 declined (SSC.D119), shape F2 in part with a reason the
    lead has still to rule on.
  - Two flags to rule on: programs.py also holds Refusal, bare_environment and the reach check, to break an import
    cycle, against foundation §1's description; and decision 55's table merges cells that LEFT_TO_REVIEW now splits
    (LE.R21, CPS.R43).
  - No cpp-verifier has run on unit 1.
