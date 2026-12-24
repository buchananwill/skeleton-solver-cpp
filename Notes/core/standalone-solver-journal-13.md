---
title: "Standalone Solver: Session 13 Journal"
type: workflow
area: core
status: active
date: 2026-12-24
record_of: [standalone-solver-vision.md, standalone-solver-roadmap.md, standalone-solver-scope-decisions.md]
---

# Standalone Solver: Session 13 Journal

**Superseded as head by [session 14](standalone-solver-journal-14.md),** closed at the user's /clear, with node 8's
second wave to begin on 2026-12-24 with decision 566 and finding F159. Continues [session
12](standalone-solver-journal-12.md). Decisions continue at 539 and findings at F152, cited project-wide as SSC.D539 and
SSC.F152.

## Reading order for a fresh context

1. §2, §4 and §5 below, then §3 for the operational manual.
2. Earlier decisions and findings only where this journal cites them, each with `journal.py show <id>`. **Do not read
   any journal end to end**, this one included.

## 1. The arc's charter

Convert the UE C++ straight-skeleton package into a standalone, MIT-licensed C++20 library with a host-free demo (SSC.D1
to SSC.D4). The vision is standalone-solver-vision.md, the scope is standalone-solver-scope-decisions.md and the route
is standalone-solver-roadmap.md, all beside this journal.

## 2. State as at bootstrap

As at 2026-12-24, closing session 13, on feature/standalone-solver after the merge of node 8's first wave (274881b) and
the notes that follow it, all local: nothing is pushed, as this workspace cannot reach github.com. This is the Linux
workspace (SSC.D513); merges to main need `gate` on the Windows and WSL host (SSC.D523).
- **The Linux port is merged** (efd5fb1, SSC.D548), with Linux-only lint waivers for `check`'s 56 findings (SSC.D540 to
  D545) and SDL's system iconv off so the viewer links (SSC.F153, D546, D547). On Linux, `check`, `verify all`,
  `viewer check` and `tooling` pass (SSC.F155). Its worktrees and the trial toolchain folders are retired (SSC.D550).
- **Node 8's first wave, H1 to H8 and T1, is merged**, reviewed unit by unit and verified as one batch (SSC.D553): on
  Linux, `check` PASS, `verify all` PASS with every preset at 12,049 passed and exactly the manifest's 59 known reds,
  parity 849 equal and 1 excused of 850 with 357 awaiting, pictures PASS, `tooling` PASS with 802 tests and 98 skipped
  (SSC.F159). Measured by the verifier at b48d4ab; the merge adds the journal alone.
- **Windows:** the user's fresh clone from the port's bundle passes `check` (SSC.F158); `gate` is owed. The bundle and
  its instructions are in `build/bundles/`, untracked.
- **Upstream** is cloned read-only at `/home/me/Uploads/procedural-geometry-ideas`, detached at the pin 6ae0121.
- The delegate SOP loads by itself here (SSC.F152): a brief may name the role alone.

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

1. **The Opus audit over 81670de to the head** (SSC.D566), before any further C++ lands. Rule on its findings as on any
   review; an upheld safety or correctness finding is fixed before node 8's second wave merges.
2. **The user's Windows `gate`**, from the newest bundle in `build/bundles/` and `windows-verification.md` beside it
   (SSC.D533). It declares the tooling stable and is node 1's owed fresh-clone run. Expect small MSVC fixes; ask the
   user to try `viewer run` too.
3. **Oracle on Linux (SSC.D528):** provision Node 24.6.0 and TypeScript 5.9.3, export at 6ae0121, compare with
   `tests/oracle`. A difference is a finding about reproducibility. It comes before E1 and E2.
4. **Node 8's second wave: H9, H10 and H11** (`node8-solver-units.md`), written in parallel against the merged first
   wave, reviewed, then integrated and verified as one batch (SSC.D553). Every reviewer brief asks for a search of all
   of `tests/` and `solver/src` for each new helper name (SSC.D565), and the lead checks the probe's pragmas after each
   merge (SSC.F156). H13 rewords `several_rings`' sentence (SSC.D559).
5. **A mechanical check that every source in `tests/probes/numeric_unity.cpp` follows its pragma** (SSC.F156, SSC.D564),
   so a merge cannot drop one unseen. Tooling; small.
6. **Node 1's two guidance texts** (verification 14): `standing-cpp-team` names the tiers, and `cpp-verifier` says it
   never substitutes a narrower one.
7. **Node 11's six questions** to the user, one per turn, when they say "next question". Not urgent.
8. **Before any merge to main:** the Windows `gate`, the audit of item 1, and the user's agreement.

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
33. **Lessons of session 13 for the manual.** Keeping both sides of a shared-list conflict is right for the CMake lists,
    the rows and the manifest, but the probe needs its pragma before each source (SSC.F156), `fp_environment.cpp`'s
    chain needs one semicolon, and a shared test source can lose a closing brace: read each resolved hunk. Lint passes
    file by file, so only a link finds one helper defined twice (SSC.F157); an `nm` scan over the failed build's objects
    lists every clash at once. A verifier's session may be cut off while its `dev.py` runs on: resume the agent, never
    start a second copy, and read the log's verdict lines with `grep`, each cut to about 90 characters, as a passing
    preset's line carries all 59 red names. A revision to a unit whose check fails on a sibling's names lints with those
    headers copied in uncommitted.
34. **Drafted for the user, not applied:** CLAUDE.md's Commands could say that on the Linux host `verify all` runs the
    six Linux presets and `dev.py bundle` writes the branch for a Windows clone. Unverified wording; raise it with the
    Windows gate's result.
35. **The node 8 units file's H1 item 2 and H4 item 2 name tests renamed or split in the wave**
    (`check_only_several_rings_is_a_refusal`, `solve_stages_third_fronts_tests.cpp`). Correct them when the file is next
    touched.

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
  - **AMENDED by decision SSC.D544:** its fix for the two qualified-auto sites is reversed: the spelled iterator type
    draws modernize-use-auto, so the waivers return.
- **544. The two `readability-qualified-auto` sites return to Linux-only waivers on their `auto const` lines, reversing
  SSC.D543's fix for them: the deviation is forced.** Spelled as `std::ranges::iterator_t<...> const`, both lines draw
  `modernize-use-auto`, which the root `.clang-tidy` enables with `MinTypeNameLength: '0'` (check at c2004b5, 2
  findings); `auto const*` does not compile on MSVC, whose `std::array` iterator is a class. A bare `auto const` for a
  found iterator is the project's established form, at 10 sites under `solver`, `demo`, `tools` and `tests`, so style's
  F1 citing CPS.R41 is ruled out for these lines. The waiver's reason names both rejected forms.
  - SSC.D543's other rulings stand: F3 to F6 are fixed at c2004b5.
- **545. The lint waivers' second review cycle is upheld in full and closes the reviews: style's four findings are fixed
  by a fresh implementer, and the branch then builds without a third cycle.** Safety found nothing at 713a285. Style
  found that `worked_camera` and `back_at_pointer` misname what they hold, that the include-cleaner reasons repeat one
  clause, and one missing space; each is a rename or a text edit, and a `fixed` answer is accepted.
- **546. SDL's system iconv is turned off in `demo/third_party/CMakeLists.txt`, by adding `SDL_SYSTEM_ICONV` to the
  options set OFF before SDL is added, so SDL uses its own converter on every host.** This fixes SSC.F153's link failure
  without linking a toolchain library into the window. The viewer needs only SDL's UTF conversions, which its built-in
  converter provides; the MSVC build has no `iconv.h`, so Windows is expected to build as before, which the user's
  Windows `gate` confirms. The fix is a short branch `fix/linux-viewer-iconv` from b1f3d9b, reviewed like any change and
  verified with the waivers in one run on the merged tree.
- **547. The iconv fix's review is upheld in full: the spec lists `SDL_SYSTEM_ICONV` bare in its sketch, and the side
  effect safety found is stated where the option is set and in the spec's decision 6; the verifier builds `linux_viewer`
  from a new build directory.** SDL 3.4.18's `CMakeLists.txt` tests `HAVE_SA_SIGACTION` and `HAVE_ST_MTIM` inside
  `if(SDL_SYSTEM_ICONV)`, so a new configure skips both while an old cache keeps them. The viewer reaches neither
  through SDL, and the solver's bits do not depend on SDL, so this is accepted and stated, not worked around; a new
  build directory makes the verified configuration the one a fresh clone gets.
- **548. The port merges into the arc branch at efd5fb1, after the two fix branches merged into it at 4382c1e, and one
  verifier closes efd5fb1 on `check`, `verify all`, `viewer check` and `tooling` in the main checkout.** `verify all` is
  the tier because the port changes presets and toolchain pins; `tooling` because the waivers and the pinned SDL option
  list are Python under test; `viewer check` from the main checkout's first build directory meets SSC.D547. The record
  at b1f3d9b (SSC.F154) is the baseline, and `check` must now PASS.
- **549. Node 8's first wave is dispatched: H1 to H8 and T1 of `node8-solver-units.md`, one implementer each, each on
  its own branch `feature/node8-<unit>` in its own worktree, cut from the arc branch after SSC.F155.** E1 stays out
  until the Linux oracle export of SSC.D528 has compared with `tests/oracle`. The drafts are written and reviewed
  together; they build one at a time in the units table's order, H1 first, and merge into the arc branch in that order,
  each merge resolving the shared lists' one-line conflicts.
  - **AMENDED by decision SSC.D553:** the wave is verified as one batch on an integration branch, not built one unit at
    a time.
- **550. The port's three worktrees and branches are retired, their `Saved/` copied to `Saved/retired-worktrees/` first
  (38 files, SSC.D265), and the six trial folders under `~/.local/share/skeleton-solver/` are deleted: `trial-gcc15`,
  `trial-clang`, `mamba-root`, `micromamba`, `llvm-wheels` and `wheels`, about 3.4 GB.** `provision.py` reads only
  `Scripts/linux_toolchain.lock`, builds in a temporary folder beside the toolchain, and keeps its wheels inside
  `toolchain/`; after the deletion `provision` still reports the toolchain current.
- **551. `ring_component`'s pair `wavefront_ring outer` and `std::vector<wavefront_ring> inner` is exempt from the pun
  check, by an `is_exempt<wavefront_ring, std::vector<wavefront_ring>>` in `solve_stages_components_pun_checks.cpp`
  citing this decision; §1's type stands.** The check finds that `{outer}` list-initialises the vector through its
  initializer-list constructor, so node 8 42 cannot be met as written. The pun it guards against cannot swap these
  fields: a vector does not convert to a ring, so only a lone ring given where the list belongs compiles, and a
  designated initialiser names that field. Exemptions for a type beside its own wrapper already stand, as `node_id`
  beside `optional<node_id>` under scope 68.
  - Rejected: a strong type for `inner`, which changes §1 for H6 and H10 to satisfy a check whose risk is absent;
    leaving the struct out of the check, which would also drop its other pairs from a later edit.
- **552. The user, 2026-12-24: This session closes once node 8's first wave, H1 to H8 and T1, is integrated and merged
  into the arc branch.** The user's guess at a suitable close; the lead then writes next work and open items for
  session 14.
- **553. Node 8's first wave is verified as one batch, not unit by unit: once every draft has cleared review, the nine
  branches merge in the units table's order into an integration branch `feature/node8-wave1`, and one verifier runs
  `check` and `verify all` on its head; that branch then merges into the arc branch.** Raised by the user's question,
  2026-12-24. Amends SSC.D549's build order and node8-solver-units.md's serial building for this wave.
  - The wave's order is a compile-time dependency only: H2 to H8 are written against node 8 §1's names, which H1
    supplies, so one build tests every unit against H1 and against each other at once, which serial builds would do only
    at the end.
  - `verify all` is the tier any way, since H4 to H7 add probes and change the environment check; nine serial runs at
    that tier would cost about nine times as much for no added coverage.
  - Failures stay attributable: each unit owns its files and its `solve_stages_<feature>` rows. A fix goes to the owning
    unit's branch, is merged again, and the head is verified again.
- **554. T1's first review: safety's F1 is upheld, and the other three findings are ruled out.** Upheld: a planted index
  row exercises `find_family_shape` sending a holed family to `holed_family` and `is_holed` returning true, as the unit
  allows where a reviewer asks.
  - Style F1 ruled out: `case_shape` is what every consumer switches on, and `holed_roster` and `holed_sweep` already
    pair holedness with where a case comes from; `origin` alone does not say a family is holed, and neither existing
    value fits one (the implementer's reasons stand).
  - Style F2 ruled out: `find_case_feature`'s list and `find_family_shape` answer different questions over different
    name sets, corpus suites and families mixed in the first; one table would couple them for one shared word.
  - Safety F2 ruled out: a misspelled or renamed holed family falling to `single_loop` is not silent, because its
    single-loop step and soundness rows are missing from the manifest and the run fails; the manifest is the closed
    set's guard.
- **555. H2's first review: safety's F1 and style's F1 to F3 are upheld, and style's F4 is ruled out.** Upheld: a row
  for a merge with no edges; one append-if-absent helper beside `contains_value` in `membership.h`, which
  `terminal_ladder.cpp`'s `add_parent_once` and `cross_ring_runs.cpp` both use; one named membership predicate in place
  of the three like lambdas, `vertex_event.cpp`'s `flag_members` included; the touched rings held by index or reference,
  not copied.
  - The edits to node 7's `terminal_ladder.cpp` and `vertex_event.cpp` compare ids and move no floating-point bit; no
    other first-wave unit lists either file.
  - Style F4 ruled out: summing by hand is the form every count under `solver/src` takes, and `std::transform_reduce`
    would be the library's first use for no gain in what the code says (LE.R22).
- **556. H8's first review: safety's F1 to F4 and style's F1 to F3 and F5 to F12 are upheld as reported; safety's F5 and
  style's F4, both unconfirmed, are ruled out.** Safety F4 holds under node 8 47: the ring of each edge is read from one
  map built once, as upstream's `ringOf` is. Style F1 is met by H2's `append_if_absent` in `membership.h` (H2 at
  c717ec1), which H8 calls and does not copy; H8's `check` may fail on that name until the wave's integration, as on
  H1's, H2's and H4's.
  - Safety F5 ruled out: a stage row hand-writes the state its stage reads (proof 14), and the pairwise refusal reads
    the events, the rings and `tolerances.floor` alone; the graph's missing bisectors are not an input to it.
  - Style F4 ruled out: `find_whole_events` and the pairwise refusal share two lines, a filter and a call of
    `cluster_merges`; a shared helper would couple event discovery to a refusal for no fewer lines (LE.R7).
- **557. H3's first review: safety's F1 and F2 and style's F1, F2 and F4 to F8 are upheld as reported; style's F3,
  unconfirmed, is ruled out; `wall_cut` by value stands.** The pun checks of `wall_cut` and `link_merge_gap_on_wall`
  move to `tests/solve_stages_layer_links_pun_checks.cpp`, beside `split_strike`'s, although that file is not on H3's
  list: the rule that a feature's pun checks live in its pun-check file outranks the list.
  - `wall_cut` by value is upheld under CPS.R74: it allocates nothing, and a call written against §1's `const&` compiles
    either way; §1's sample is a sketch, not a signature to match.
  - Style F3 ruled out: `layer_links.cpp` at about 365 lines passes CPS.R11's question, since the piece rule serves
    `link_split` and `link_merge_gap_on_wall` alone and both live there; moving it while H9 is yet to edit the layer's
    links would split one concern across files for no reader's gain.
- **558. H4's first review: every finding is upheld as reported, safety's F1 to F3 and style's F1 to F14; safety found
  no arithmetic or ordering difference from upstream.** H4 reuses its siblings' test helpers, not copies: H3's
  `make_hand_merge_gap` (H3 at 25b4673) and H8's `make_split_event` (H8 at 0bfdc43). Its `check` may then fail on those
  two names beside H1's and H3's until the wave's integration, whose head alone is built (SSC.D553).
  - Helpers moved into a shared test header are appended, as every first-wave unit's are; the integration resolves
    neighbouring appends.
- **559. H1's first review is upheld in full, both unconfirmed findings included: the six antiparallel rows take the
  `wall_time.` prefix the unit names, and at least one row fails if `are_walls_antiparallel` were written with
  causality's root-of-squares test.** Decision 43 keeps the two tests apart because their bits differ, so a row that
  cannot tell them apart does not guard it; the implementer finds an input on which they disagree, near the bar if need
  be.
  - Style F1 to F4 and safety F3 are upheld as reported.
  - `several_rings`' sentence is reworded by H13, which narrows that kind; H1 leaves it (units file, H13).
- **560. H7's first review: safety's F1 to F8 and style's F1 to F5, F7 to F10, F12 and F13 are upheld as reported;
  style's F6 is upheld conditionally; style's F11, F14 and F15 are ruled out. Safety found the guard faithful to
  upstream on every input traced, NaN included, and the equal-time reading equivalent to upstream's.** Safety F1 and F2
  disprove the working note's claim that the planarity length filter cannot be tested: rounding decides it below the
  noise, and the reviewer's inputs give a row.
  - Safety F5: decision 40's "reports its largest gap" is reworded in holed-solver-decisions.md to say the guard reports
    the node where some ordered pair's gap exceeds the floor, with no number, citing this decision; the implementer
    makes that edit.
  - Style F6: `guard_arc::lowest_edge` stays only if upstream reads its counterpart for an order or a finding, in which
    case H7 reads it too; if upstream records it and never reads it, it is dropped and the spec's mention of it is
    reworded likewise.
  - Style F11 ruled out: `holed_guard.cpp` at 462 lines is one concern, the guard, as the unit's one pair of files
    states; as for SSC.D557.
  - Style F14 ruled out: §1 fixes `wall_reading`'s shape. Style F15 ruled out: the `guard_` prefix keeps these names
    apart from the test-side arcs of `solve_arcs.h`, which the unit says are not a model.
- **561. A first-wave unit's deliberate deviations go into `Scripts/lint_waivers.py` although no unit lists that file,
  and H6's row for `non_finite_node` from a node may hand-write an infinite floor.** CLAUDE.md makes `lint_waivers.py`
  the one place for a deviation; H4, H6 and H7 each add waivers there for loops kept under node 7 47 and for pun-check
  includes, and the reviewers judge each reason. A stage row calls its stage with an exact hand-written state (proof
  14), so a branch that valid inputs do not reach is still shown by one; the row's name or comment says the state is
  hand-made, and no issue note is needed for a branch upstream also carries.
- **562. H5's first review: safety's F1 and F2 and style's F1 to F4 and F6 to F8 are upheld; style's F5 is ruled out.
  Node 8 §1's `ring_area` is renamed `measured_ring`, because in `skeleton_solver::detail` it hid the public
  `skeleton_solver::ring_area`, a signed-area strong double, giving one name to two types.** The struct holds a ring's
  polygon, area and degeneracy, so the new name says what it is. §1 in holed-solver-decisions.md and the units file
  follow; `measure_ring_area` keeps its name. H6 does not spell the type, so only H5 changes.
  - Safety F2: the default member initialisers on the struct are kept and declared in the working note and the commit as
    an adaptation under SF.R5.
  - Style F5 ruled out: `layer_time`, `newborn_ids` and `layer_reading` stay in `ring_components.h` as §1 places them;
    H6 and H10 include that header, which costs nothing, and a separate header for three small types would serve no
    reader.
- **563. H6's first review: safety's F1 to F7 and all 22 of style's findings are upheld, both unconfirmed ones included;
  safety found no divergence from upstream in the production code.** Style's file split is upheld against §1's one
  source: `close_flat_rings`, which changes the state, moves to its own source beside the read-only plan, at the unit's
  own cut; `flat_rings.h` keeps both declarations as §1 states them. The new source follows the shared-list rules, a
  probe included if its own code computes on doubles.
  - Style's reuse of `collision_handling.cpp`'s `end_edge_at_position` declares it in `collision_handling.h`; the folds
    of repeated geometry keep each operation's order, and the bits do not move.
  - Safety F5 and F6 hold within the rule for every unit: the row asserts what `close_flat_rings`' own call changed
    before its failure and that nothing changed after it; what callers changed stays the caller's row.
  - Safety F1 is a row that would be red when built: the revision replaces it with a ring that reaches the bar, as the
    reviewer shows.
- **564. The integration restores the pragma before every source in the probe, `vector_finiteness.cpp`'s included, in
  feature/node8-wave1, and the wave was merged H1 to H5, H7, H8, T1, then H6, which was still in revision.** The
  pre-existing gap is fixed here, not on its own branch, because it lies in the shared list this wave edits, is one
  line, and the wave's verification covers it; no solver bit can move, as the pragma changes only the probe's object.
  Merge order changes nothing built, since only the head is verified (SSC.D553).
  - Open for later: a mechanical check that each source of the probe follows its pragma, so the next merge cannot drop
    one unseen (SSC.F156).
- **565. H7's helper is renamed on feature/node8-h7 and merged again, and the same verifier run repeats on the new
  integration head; the repair goes straight to the rebuild without review, as a build blip after satisfied reviews.** A
  reviewer brief for a unit written in parallel says from now on to search all of `tests/` and `solver/src` for every
  new helper name, not only the sibling branches.
- **566. The Opus audit that node 8's first wave triggers runs first in session 14, over 81670de to the arc branch's
  head, as the cpp-safety-correctness-reviewer with the audit mandate, on the model this harness gives, because no model
  can be chosen here; its record says the Opus requirement was not met, and the user decides whether a run on Opus is
  owed before a merge to main.** The last audit covered 2715295..81670de (SSC.D503). Since then the gate, the audit's
  fixes, the Linux port with its two fixes and nine node 8 units have landed, well past the three-unit trigger. The
  range is large, so the audit may be split by area, the tooling and the solver, each with the full mandate.

## Findings

- **F152. `.claude/rules/delegate-sop.md` loads by itself in a fresh delegate: a general-purpose agent told only that it
  was the cpp-safety-correctness-reviewer ran `role.py` first, read the saved long output to its end, and returned the
  current receipt, 7bd3875b157c.** (a delegate told only its role's name, 2026-12-24) This answers SSC.F149's question
  for this host. Briefs may name the role alone from now on; naming `role.py` outright as well stays harmless.
- **F153. The port's `verify all` at b1f3d9b reproduces SSC.F151 and completes it: all six presets,
  `linux_clang_sanitised` included, PASS with 11,854 passed and the manifest's 59 reds, parity 849 equal and 1 excused
  of 850 with 357 awaiting, and `pictures: PASS`; `verify` ends FAIL on `check`'s 56 findings alone. `viewer check`
  FAILS: `skeleton_viewer` does not link, for undefined `libiconv`, `libiconv_open` and `libiconv_close` from SDL3's
  `SDL_iconv.c`.** (the verifier's viewer-check.log at b1f3d9b, Saved/verify/linux-verify-2/ in the port's worktree,
  read by the lead, 2026-12-24) SDL 3.4.22's configure found the conda toolchain's `iconv.h`, which renames the calls to
  `libiconv*` (`HAVE_ICONV 1`, `SDL_SYSTEM_ICONV ON`, `SDL_LIBICONV OFF` in build/linux_viewer), but nothing links that
  library. `tooling` had not finished when this was read.
  - **AMENDED by decision SSC.D547:** the Linux preset builds the toolchain's SDL 3.4.18, not 3.4.22
    (FETCHCONTENT_SOURCE_DIR_SDL3, a substitution recorded in linux-workspace-decisions.md); the diagnosis stands.
- **F154. The port's first full verification on Linux is complete at b1f3d9b: `verify all` FAILS on `check`'s 56
  findings alone, with every preset at 11,854 passed and exactly the manifest's 59 reds, parity 849 equal and 1 excused
  of 850 with 357 awaiting, and `pictures: PASS`; `viewer check` FAILS at the link of SSC.F153; `tooling` PASSES, 802
  tests with 98 skipped.** (the verifier's record at b1f3d9b, Saved/verify/linux-verify-2/ in the port's worktree,
  2026-12-24) These are the Linux baselines for `linux_clang_sanitised`, the picture comparison and `tooling`, which had
  none.
  - The 98 skips come from `test_support.py`'s two host gates, `skipUnless(hosts.IS_WINDOWS)` and
    `skipIf(hosts.IS_WINDOWS)`: tests for the other host's API, by design, and not the C++ suites' forbidden skip. The
    Windows run owes the complementary count.
  - `tooling` took 10 min 22 s here, against about 14 on Windows (SSC.F97). Its log carries ResourceWarnings for
    unclosed subprocess pipes, none failing.
- **F155. The arc branch at d1720cb, the port merged with its two fixes, passes everything on Linux: `check` PASS with 0
  findings; `verify all` PASS with all six Linux presets at 11,854 passed and exactly the manifest's 59 reds, parity 849
  equal and 1 excused of 850 with 357 awaiting, and `pictures: PASS`; `viewer check` PASS, the viewer linking and its
  frame check holding; `tooling` PASS, 802 tests with 98 skipped by host gates.** (the verifier's record at d1720cb,
  Saved/verify/arc-after-port/, checked by the lead, 2026-12-24) This is the Linux verdict SSC.D542 waits on, so node
  8's first wave may start. Builds from nothing took 40 min 56 s for `verify all`.
- **F156. Keeping both sides of a conflict in `tests/probes/numeric_unity.cpp` drops the
  `#pragma GCC optimize("fp-contract=fast")` each source needs before it, so a source joins the ARM64 probe unloosened
  and the probe proves nothing about it; nothing checks the pattern mechanically. The wave's H4, H5 and H8 merges had
  left `ring_components.cpp` and `third_fronts.cpp` unguarded, and node 10's unit G1 (acab5ba) had left
  `vector_finiteness.cpp` so on the arc branch.** (the lead, resolving H6's merge into feature/node8-wave1, 2026-12-24)
  Each source's `fp_guard.h` restores the mode it found, which is why the file repeats the pragma before every include
  (its own header comment). Found by reading the H6 conflict; an awk scan for two adjacent source includes finds every
  case.
- **F157. The wave's first batch build fails on every preset at one link error and nothing else: H7's
  `tests/solve_stages_holed_guard_tests.cpp` defines `skeleton_solver_tests::detail::make_crossing_state()`, which
  `tests/solve_stages_pricing_states.cpp:44` already defines.** (the verifier's verify-all.log at a055520,
  Saved/verify/node8-wave1/ in the wave's worktree, read by the lead, 2026-12-24) `check` passed at a055520 with 0
  findings, since lint compiles file by file; the reviewers searched the sibling branches for colliding helpers, not
  every test file already on the arc branch. This is the hazard of lesson 23 (SSC.D472): CPS.R72 gives every helper
  external linkage in `detail`. The verifier's session was interrupted, but `verify all` ran to its end: `verify: FAIL`,
  pictures INCOMPLETE, no preset reached its tests.
- **F158. On a fresh Windows clone at d3e8c6c, made from the bundle by the steps in
  build/bundles/windows-verification.md, `python Scripts/dev.py check` ends `check: PASS`: the port's Linux-only waivers
  leave Windows's lint unchanged.** (the user, running the bundle on a fresh Windows clone, 2026-12-24) The clone, the
  bundle's verification, the fetch and the fast-forward passed first. `gate` follows; it is the run that declares the
  tooling stable (SSC.D533).
- **F159. Node 8's first wave, H1 to H8 and T1 integrated at b48d4ab, passes on Linux: `check` PASS with 0 findings;
  `verify all` PASS with all six Linux presets at 12,049 passed and exactly the manifest's 59 known reds, compared by
  name, parity 849 equal and 1 excused of 850 with 357 awaiting, and `pictures: PASS`; `tooling` PASS, 802 tests with 98
  skipped.** (the verifier's record at b48d4ab, Saved/verify/node8-wave1-r2/ in the wave's worktree, checked by the
  lead, 2026-12-24) The wave adds 195 rows net and no known red. Parity and pictures do not move, as no solve reaches
  the new code before H13. `linux_clang_sanitised`'s parity binary ran about 15 minutes silent at full CPU before
  finishing.
