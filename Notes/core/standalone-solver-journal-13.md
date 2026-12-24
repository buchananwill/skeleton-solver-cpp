---
title: "Standalone Solver: Session 13 Journal"
type: workflow
area: core
status: active
date: 2026-12-24
record_of: [standalone-solver-vision.md, standalone-solver-roadmap.md, standalone-solver-scope-decisions.md]
---

# Standalone Solver: Session 13 Journal

**This is the head of the thread**, continuing [session 12](standalone-solver-journal-12.md). Decisions continue at 539
and findings at F152, cited project-wide as SSC.D539 and SSC.F152.

## Reading order for a fresh context

1. §2, §4 and §5 below, then §3 for the operational manual.
2. Earlier decisions and findings only where this journal cites them, each with `journal.py show <id>`. **Do not read
   any journal end to end**, this one included.

## 1. The arc's charter

Convert the UE C++ straight-skeleton package into a standalone, MIT-licensed C++20 library with a host-free demo (SSC.D1
to SSC.D4). The vision is standalone-solver-vision.md, the scope is standalone-solver-scope-decisions.md and the route
is standalone-solver-roadmap.md, all beside this journal.

## 2. State as at bootstrap

**Not yet measured.** Session 12's §2 is the last measured state; re-measure, then replace this with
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

1. **Check first whether `.claude/rules/delegate-sop.md` loads by itself** in this new session (SSC.F149): spawn a
   delegate told only its role's name. Until it does, briefs name `role.py` outright. The team's agents do not load
   here, so each role is a general-purpose agent (SSC.D516), with its boundary word for word in the brief.
2. **Finish the port's verification.** Read `Saved/verify/linux-first-verify/` in the port's worktree. Rerun whatever
   did not finish: `test linux_clang_sanitised`, the picture comparison, `viewer check` and `tooling`. Baseline: 11,854
   passed, the manifest's 59 reds, parity 849 and 1 of 850.
3. **Judge `check`'s 56 findings under SSC.D526 and Linux workspace decision 21.** Each real defect is fixed; a finding
   from Linux headers alone is waived per site with a Linux-only marker and a named guard. If there are too many to
   judge one by one, the lead rules again and tells the user. A fix to C++ needs a build.
4. **Merge the port to the arc branch,** then delete its worktree and
   `~/.local/share/skeleton-solver/{trial-gcc15,trial-clang,mamba-root,micromamba,llvm-wheels,wheels}`, after checking
   that provisioning does not use them. `Scripts/linux_toolchain.lock` is what provisioning reads.
5. **Give the user a bundle from `dev.py bundle`, for `gate` on a new clone on Windows** (SSC.D533), which is also node
   1's owed fresh-clone run. The tooling is not stable until that passes. Expect small MSVC fixes. Ask them to try
   `skeleton_solver_viewer`'s MSVC path too, since the moved Windows code has never run.
6. **Oracle on Linux (SSC.D528):** provision Node 24.6.0 and TypeScript 5.9.3, export at 6ae0121, and compare with
   `tests/oracle`. A difference is a finding about reproducibility. This comes before node 8's exporter units E1 and E2.
7. **Node 8's first wave:** H1 to H8 and T1, with E1 beside them (`node8-solver-units.md`). It holds until the port
   clears (the user agreed).
8. **Node 1's two guidance texts** (verification 14): `standing-cpp-team` names the tiers, and `cpp-verifier` says it
   never substitutes a narrower one.
9. **Node 11's six questions** go to the user one per turn, when they say "next question"
   (`recursive-subdivision-decisions.md` §5). Not urgent.
10. **Before any merge to main:** `gate` on Windows, the owed audit from 81670de, whose Opus requirement needs a ruling
    since models can't be chosen here, and the user's agreement.

## 5. Open items

No push, publication or merge to main without fresh agreement. Copy out ignored notes and reviews before retiring any
spent worktrees (SSC.D265).

**Waiting on the user, none of it blocking:**
1. Their own pushes: the arc branch was more than 230 commits ahead of origin at session 10's close.
2. A behaviour-only description, in their own words with no engine source, generated files or game code, of their host
   build tool's ISPC handling: default floating-point settings and whether a module can turn off fused multiply-add and
   fast maths; generated header names, include form and namespace; how .ispc files in a vendored folder are discovered;
   macros seen by both C++ and ISPC; ISPC version and target instruction sets (SSC.D435). Not urgent until a first
   kernel is proposed.
3. Their judgement of the window's look (SSC.D485).

**For the lead:**
4. Standing texts of SSC.F34 still to reconcile: the source-of-logic wording, which is node 12's.
5. Check node 10's atan2 vectors against the chosen source (SSC.D268). Node 15's log, sin and cos still need source and
   licence review (SSC.F34).
6. PNPOLY's and V8's notice obligations on a host's binary go into node 17's vendoring guide (SSC.F55, SSC.D115).
7. Sanitised VS clang cannot catch a C++ exception on this machine (SSC.F40): no test may depend on catching one.
8. A new thread may not inherit the floating-point rounding mode (SSC.F96): it bears on the library's host
   documentation.
9. `tooling` takes about 14 minutes alone (SSC.F97), unprofiled.
10. The rule that the smoke includes every library source exists twice and the two differ in edge cases (SSC.F78).
11. boundary-decisions.md is at its 500-line budget, and standalone-solver-scope-decisions.md is over it: the next
    amendment to either splits it.
12. Upstream's root-floor reconciliation package is open (SSC.F22): node 11 gives its exhibits issue notes and failing
    tests.
13. Node 17's spec proposes computing a release's version bump by replaying the last tag's corpus and fuzz seeds
    (SSC.D49), and states the cost at the size bound (SSC.D218, SSC.D221, measured by node 18).
14. Bit-exact parity is shown for two whole solves only: units 22 and 23 show the rest.
15. No godot-cpp build has been tried (SSC.F28), its licence is unconfirmed, and parcel-method patents are unsearched.
16. foundation-decisions.md's list of Scripts modules is stale (SSC.D234); correct it when the gate unit lands.
18. Parked: the fast hypotenuse switch waits for SSC.D314's differential; the rebutted switch-to-table candidates of
    SSC.D352; node 7's search scripts are untracked in Saved/retired-node7-search-scripts.
19. Demo leftovers: the `replace_session` pun check is partly empty (SSC.D475); mark rings still use `AddCircle`;
    `get_input_selection` has no headless row; the six edit and view buttons are never clicked by a test; the frame
    check's double-click row depends on real time.
20. MSVC's throwing `std::filesystem` calls read freed memory in a no-exceptions build (SSC.F139): use the `error_code`
    forms.

**Lessons for the manual:**
21. A verifier brief for a worktree says to `cd` there first: two runs started in the main checkout.
22. A first MSVC build fails on warnings-as-errors that lint cannot see; window files are tidied only by `viewer check`,
    so a new window unit costs several rounds there.
23. Branches written in parallel can define one name twice in one namespace, which links and crashes (SSC.D472).
24. Delegates share the scratchpad's root and have overwritten each other's scripts: every brief names a subfolder.
25. An automated test does not judge how the demo looks before the user has seen it (SSC.D485).
26. **For the user: after unit 24, the 21 holed cases among the 93 rendered pictures show the C++ solver's refused,
    incomplete solve instead of upstream's recorded skeleton, until node 8.** The specs allow it (headless demo 35), and
    the user approved the earlier page (SSC.D209). Not yet seen or run.
27. **For the user: CLAUDE.md wording for unit 23's parity check, drafted and not applied.** In the
    `test <preset> [filter]` row, after the picture check: 'Then the parity check: `skeleton_solver_parity` compares
    every single-loop case of the corpus and the families with upstream by bits, sound or not, and counts the holed
    cases as awaiting node 8. A difference fails the operation, and none of it enters a suite's figure.'
28. **`get_shown_graph` has no production caller since unit 18** and is now read by two tests alone (CT.R13): remove it
    and rewrite those reads. `solve_deadline` is also spelled in both the interaction tests and the frame check.
29. **For the user: does `gate` replace `check-full` as the gate before a merge to `main`?** Foundation 36 and
    verification 5 name `gate`; SSC.D359 and CLAUDE.md name `check-full`. Unit 3's draft runs `check-full` inside
    `gate`, so both hold meanwhile. Drafted CLAUDE.md row, not applied: '`python Scripts/dev.py gate` snapshots the tree
    into build/gate/ and runs check-full, the tooling tests, all fifteen presets, viewer check, the lone copy, the
    host-flag, ARM64 and ThreadSanitizer stages and the planted proofs; a node is verified as a body by it.'
30. **Spec text owed after the demo audit fixes:** interactive-demo-decisions.md's `vertex_box` sample now has strong
    corner types, and the canvas spec's `label_kind` roster gains `not_drawn`.
31. **The open items above were carried from session 11 and not rechecked against the code; one was already stale
    (SSC.D527).** Check each before acting on it, and delete what has been done. Known done: the window's look
    (SSC.D485) still needs the user's confirmation; lessons 21 to 25 belong in the manual.
32. **Lessons of session 12 for the manual.** A delegate's worktree is cut before later journal entries: commit first or
    name the main checkout for the lookup. The journal's `Saved/` citations no longer resolve (SSC.D511). Long role
    output arrives as a preview and a saved file. Hooks do not fire here (SSC.F146), so run `dev.py format` and
    `notes_schema.py check` by hand. Reviews under the SOP found real fragmentation at cycle 1, so the SOP is working on
    tooling; it is unproven on C++.

## Decisions

- **539. The port's unfinished verification reruns as a whole `verify all` on b1f3d9b, then `viewer check` and
  `tooling`, as a measuring run: `check`'s known failure of 56 findings does not stop it, and is judged separately under
  SSC.D526.** The picture comparison exists only inside `verify` on the port's `dev.py`, and the first run (SSC.F151)
  stopped inside `linux_clang_sanitised`'s parity stage with no process left running on 2026-12-24. Cached builds make
  the five passed presets cheap to repeat, and one record then covers all six.
- **540. `check`'s 56 findings on b1f3d9b are ruled in three classes, and each class is waived per site with
  `linux_only=True` under SSC.D526 and Linux workspace decision 21; a site whose guard does not hold is a real defect
  and is fixed instead.** Per-site judgement stays, delegated: an implementer opens each site, confirms its guard, and
  writes the waiver whose reason names that guard; the reviewers judge each reason.
  - Class 1, 51 `bugprone-unchecked-optional-access`, all under `tests/`: the access follows a fatal GoogleTest
    assertion on the optional's value, such as `ASSERT_TRUE(x.has_value())`, which returns from the function first; the
    check's dataflow model does not see through `AssertionResult`. A site with no such guard before it on every path is
    a defect.
  - Class 2, 2 `readability-qualified-auto` (`demo/document/src/record_words.cpp:30`,
    `tools/oracle_reader/src/index_entry.cpp:42`): libstdc++'s `std::array` iterator is a raw pointer, while MSVC's is a
    class, so the suggested `auto const*` would not compile on Windows.
  - Class 3, 3 `misc-include-cleaner` (`tests/oracle_reader_boundary_value_tests.cpp` graph.h and loop_map.h,
    `tests/solve_comparison_tests.cpp` wavefront_link_types.h): a waiver holds only where the file uses a name the
    header provides, through member access or aggregate initialisation, that the Linux target attributes elsewhere. A
    header the file truly does not use is removed, if Windows's lint still passes by reading.
  - Rejected: rewriting 51 test assertions into a form the model follows, which changes the project's test idiom on both
    hosts to suit one host's checker; turning the check off for `tests/` on Linux, which hides a real unguarded access.
  - The work is a short branch, `fix/linux-lint-waivers`, cut from b1f3d9b in its own worktree, because a verifier is
    running on the port's worktree.
  - **AMENDED by decision SSC.D543:** class 2's two sites are fixed with an explicit iterator type instead of waived.
- **541. Where two guarded sites in one file share a line's text, the locals of one are renamed so that each site has
  its own waiver; `Waiver` is not extended to name several lines.** Applies SSC.D540 to
  `tests/interactive_demo_mapping_tests.cpp`, whose lines 114 and 135, and 120 and 140, match in pairs in
  `check_worked_zoom` and `check_zoom_keeps_the_pointer_still`, each after a fatal `has_value` assertion;
  `lint.apply_waivers` refuses a waiver that matches more than one finding line.
  - The rename is test-only, changes no behaviour, and adds no tooling; it needs a build, which the branch's
    verification gives.
  - Rejected: a waiver naming several lines, which is new machinery for one file and loosens what a waiver points at.
- **542. The user, 2026-12-24: Node 8's new C++ may start once the port's verification passes on this Linux host; it
  does not wait on the Windows `gate` from the bundle (SSC.D533), whose divergence the user expects to be small if
  any.** This releases the hold of SSC.D537 at the Linux verdict. The Windows run still declares the tooling stable, and
  still precedes any merge to main.
- **543. The two `readability-qualified-auto` sites of SSC.D540's class 2 are fixed, not waived: each names its iterator
  as `std::ranges::iterator_t<...> const`, the form `solver/src/loop_maps.cpp` already uses, which passes on both hosts
  and meets CPS.R41.** The style review of 00d3565 showed the deviation was not forced, since only the `auto const*`
  form fails on Windows. Its other five findings are upheld as reported and revised with it: the rename moves to
  `check_worked_zoom` so that `still` keeps its name, the repeated reason phrases are shared, `after_assertion` agrees
  in number, and long reasons are split as the file's existing ones are. The safety review found nothing.

## Findings

- **F152. `.claude/rules/delegate-sop.md` loads by itself in a fresh delegate: a general-purpose agent told only that it
  was the cpp-safety-correctness-reviewer ran `role.py` first, read the saved long output to its end, and returned the
  current receipt, 7bd3875b157c.** (a delegate told only its role's name, 2026-12-24) This answers SSC.F149's question
  for this host. Briefs may name the role alone from now on; naming `role.py` outright as well stays harmless.
