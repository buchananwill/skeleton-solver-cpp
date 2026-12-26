---
title: "Standalone Solver: Session 12 Journal"
type: workflow
area: core
status: active
date: 2026-12-23
record_of: [standalone-solver-vision.md, standalone-solver-roadmap.md, standalone-solver-scope-decisions.md]
---

# Standalone Solver: Session 12 Journal

**Superseded as head by [session 13](standalone-solver-journal-13.md),** closed at a new session after a clear on
2026-12-24 with decision 538 and finding F151. Continues [session 11](standalone-solver-journal-11.md). Decisions
continue at 512 and findings at F144, cited project-wide as SSC.D512 and SSC.F144.

## Reading order for a fresh context

1. §2, §4 and §5 below, then §3 for the operational manual.
2. Earlier decisions and findings only where this journal cites them, each with `journal.py show <id>`. **Do not read
   any journal end to end**, this one included.

## 1. The arc's charter

Convert the UE C++ straight-skeleton package into a standalone, MIT-licensed C++20 library with a host-free demo (SSC.D1
to SSC.D4). The vision is standalone-solver-vision.md, the scope is standalone-solver-scope-decisions.md and the route
is standalone-solver-roadmap.md, all beside this journal.

## 2. State as at bootstrap

As at 2026-12-23, closing session 12, on feature/standalone-solver at this commit, all local: none of this session's
work is pushed, because this workspace cannot reach github.com. This is the Linux workspace, now home of core coding and
verification (SSC.D513), with merges to main needing `gate` on the Windows and WSL host (SSC.D514, SSC.D523).

Node 9 is complete (SSC.D512). Node 8's specs are approved and its units written (SSC.D536). Node 11's specs are merged
as `proposed`. The hardened agent SOP is merged (SSC.D518, SSC.D524). Upstream is cloned read-only at
`/home/me/Uploads/procedural-geometry-ideas`, detached at the pin 6ae0121.

**The Linux port is not merged.** It is `feature/linux-workspace` at b1f3d9b, in the worktree
`/home/me/Uploads/skeleton-linux-workspace`, after two review cycles. Five of its six presets pass and `check` fails
with 56 findings (SSC.F151). Its provisioned toolchain is at `~/.local/share/skeleton-solver/toolchain`.

The arc branch's own `dev.py` cannot start on this host until that merges. Figures for the arc: inherited from SSC.F143
for Windows, measured through the port for Linux (SSC.F151).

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

- **512. The user, 2026-12-23: Node 9's exit 14 is met by the user's run of the viewer in this Linux workspace, which
  the user treats as effectively a clean clone.** The user chose this from three options (a Windows re-run, a run here,
  a waiver), and said: "#2 is the winner. I've just breezed through the viewer's UI again, and everything checks out."
  - The build was GCC 14.2 on Linux with `maybe-uninitialized` not fatal, SDL 3.4.18 and an ImGui `1.93.1 WIP` snapshot,
    not the pinned MSVC, SDL 3.4.22 and ImGui 1.93.1. The user ruled with those differences stated.
  - This adds to SSC.D509's verdict on the worktree build, and it answers SSC.D509's open point about the fresh clone.
    Decision 13's hidden-window and fresh-clone proof stands from SSC.D511.
- **513. The user, 2026-12-23: This Linux workspace is the home of core coding and verification from now on, and the
  tooling is to support it.** The user's words: "promote any scratch tooling you've just used to the repo's tracked set,
  and/or modify the existing tooling to support this workspace. We will still need to do the full set of verification
  gates elsewhere, but assume that the core coding and verification process will happen in this environment from now on.
  The viewer build and operability by me is the minimum bar for that, and it's amply met."
  - The full gates stay on the Windows machine with WSL. This answers the open question of where node 8's builds run.
- **514. The user, 2026-12-23: The deviations stated in the Linux workspace spec are accepted, and nodes integrate and
  merge to the feature branch in this workspace; a merge to `main` requires the complete toolchain verification on the
  original Windows and WSL host.** The user's words: "The stated deviations are acceptable. I agree that nodes can be
  integrated and merged to the feature branch in this workspace, but merging to main requires the complete toolchain
  verification on the original windows/WSL host."
  - The deviations are clang 22.1.5 as the compiler here, SDL 3.4.18 and ImGui `1.93.1 WIP`.
  - The lead reads "complete toolchain verification" as `dev.py gate` on that host, which runs `check-full` as a stage,
    and puts that reading to the user with the open question of whether `gate` replaces `check-full`.
- **515. The Linux workspace spec is approved under the roadmap rule, as node 1's component spec, with decision 14
  amended for SSC.D514.** It goes to the standing team on `feature/linux-workspace`, cut from the arc branch. It is
  tooling, so the team's reviewers read it against `low-entropy-design` and the spec rather than a TypeScript source.
- **516. In this environment the standing team's defined agents cannot be dispatched, so each role goes to a
  general-purpose agent told to follow that role's definition under `.claude/agents/`, with the clean-room boundary word
  for word in its brief.** The harness offers only Explore, general-purpose and Plan, and takes no model per dispatch,
  so the team table's model assignments do not apply here. Raised to the user at the first dispatch, as `arc-lead`
  requires.
  - A worktree at `/home/me/Uploads/skeleton-linux-workspace` holds `feature/linux-workspace`, cut from 516cf85.
- **517. The user, 2026-12-23: The loss of per-role models and tool limits is accepted as a cost of this workspace, and
  the rest of the agent SOP is to be hardened.** The user's words: "The Model and Tool constraints are accepted as 'cost
  of business in this workspace'. The rest we should try to harden." `low-entropy-design` is named by the user as a
  critical part of the SOP.
- **518. The hardened SOP, on `feature/agent-sop`, has these fixed parts, and no review of `feature/linux-workspace`
  starts until it is merged and its planted proof has passed.**
  - A short always-loaded rule, `.claude/rules/delegate-sop.md`: a delegate given a role runs
    `python Scripts/role.py <role>` before anything else, and treats that output as its definition.
  - `Scripts/role.py`: prints the role's definition and the whole of every skill that role needs, with a receipt hash of
    that text. The skill and agent files stay the one source of the text; nothing is copied.
  - The role-to-skill table follows the definitions' own lists: the style reviewer gets `cpp-style`,
    `low-entropy-design` and `review-format` and not `cpp-safety`.
  - `review.py open` refuses a missing or stale receipt. An implementer's report carries its receipt, which the lead
    checks.
  - Hooks do not fire here, so the SOP tells implementers to run `dev.py format` and `notes_schema.py check` themselves.
  - A planted proof: a diff with known `low-entropy-design` violations, given to a fresh reviewer under the SOP, which
    must catch them. A receipt shows only that the rules were printed.
  - After each read-only role the lead confirms the tree is clean and at the same commit.
  - **AMENDED by decision SSC.D525:** role.py <role> --receipt gives the hash with nothing printed, so a receipt shows
    the role's text was current, not that it was printed. The planted sample is deleted after its one run (SSC.D524).
- **519. The clang presets' binary tools come from the provisioned toolchain: the lock adds conda-forge's `llvm-tools`,
  and `lld` if CMake still finds a host one, at the nearest versions that resolve beside clang 22.1.5. Foundation 44's
  refusal of another LLVM is not narrowed on this host.** That refusal is what keeps Ubuntu's LLVM 18 out of a build,
  and the clang on `PATH` here is exactly the case it was written for.
  - Rejected: narrowing the refusal, which would weaken foundation 44 to match a hand build; linking GNU binutils under
    `llvm-*` names, which are false names; naming every tool by preset variable, which would split the shared
    `linux_llvm` preset by host against decision 5.
  - conda-forge has no `llvm-tools` or `lld` at 22.1.5. The newest listed are 22.1.2 and 22.1.6, and whether they
    resolve beside clang 22.1.5 is untested: if none does, the implementer stops and reports.
  - This is a further stated deviation, in tools that archive and inspect and do not compile. Spec decision 8 records
    it, and the user is told.
  - **AMENDED by decision SSC.D520:** llvm-tools resolves at no version beside clang 22.1.5; the versioned package
    llvm-tools-22 does.
- **520. The lock holds `llvm-tools-22=22.1.6` and `lld=22.1.6` beside clang 22.1.5, with `provision` linking the
  unversioned `llvm-*` names to their `-22` binaries where CMake needs them.** This keeps the clang version the user
  accepted by name (SSC.D514), and the other-LLVM refusal stays whole.
  - Every `llvm-tools` requires its own exact clang, per the implementer's resolver output, so the package first named
    in SSC.D519 cannot be installed. `llvm-tools-22` is conda-forge's own split and resolves. Rejected for now: moving
    clang to a matched set at 22.1.2 or 22.1.0, which would change a version the user accepted.
  - Side effect: `libllvm22` beneath clang moves from 22.1.8 to 22.1.6, so this compiler is not the one SSC.F145
    measured. The verifier's figures on the clang presets, parity among them, are the evidence for it. Until they exist,
    the clang figures are provisional.
- **521. The user, 2026-12-23: The tooling here is judged by outcome, not by matching every version: it must bootstrap
  easily in this workspace, provide clang-tidy and clang-format, and build without false positives with respect to the
  Windows gate, so that this workspace can credibly move development forward and propagate commits back to the full
  Windows verification.** The user's words: "I will accept some moves as long as the result is something that allows
  this workspace to credibly move the code development forward, and propagate commits back to the full Windows
  verification suite."
  - The lead reads a false positive in both directions: a red here that the gate would not raise, and a green here that
    the gate turns red. The second cannot be removed entirely, since MSVC's warnings and the Windows lint targets do not
    run here. It is to be measured and stated.
  - SSC.D520's toolchain stands under this test: clang-format and clang-tidy are on the gate's exact 22.1.8, and GCC on
    its 15.2. The clang compiler's patch level is a move the user accepts; a matched set is not needed.
- **522. The user, 2026-12-23: Commits return to the Windows machine by `git bundle`, which the user downloads by hand,
  accepted as a cost of this workspace; and the SOP gets no recurring planted violations.** The user's words:
  "git-bundle is fine to propagate back. Some manual downloading by me is also a cost of business." and "I wouldn't
  worry about needing to regularly plant l-e-d violations. Agents are entropy-producing machines by nature. I just need
  to stay engaged on whether the codebase is fragmenting in that direction, and re-harden the SOP if it is
  insufficient."
  - The user watches for fragmentation and the SOP is re-hardened if it proves insufficient. SSC.F148's proof is a
    one-off.
  - `dev.py bundle` delivers the first part, as Linux workspace decision 27.
- **523. The user, 2026-12-23: `dev.py gate` on the Windows and WSL host replaces `check-full` as the check required
  before a merge to `main`.** `check-full` stays a stage inside `gate`, and can still be run alone. The user answered
  "Yes" to this question, which confirms the lead's reading of SSC.D514. This settles the disagreement between SSC.D359
  and `CLAUDE.md` on one side and foundation 36 and verification 5 on the other.
- **524. Rulings on the SOP's first reviews: the five unconfirmed safety findings stand except that the planted sample
  and its key are deleted from the repository.** SSC.D522 makes the proof a one-off and SSC.F148 records its result, so
  `Scripts/sop_proof/` is dead code, which also answers the finding that its key is reachable through git.
  - A role's rule applies to the delegate a brief names as that role, and not to a native agent or to an implementer
    whose brief merely mentions another role.
  - The lead compares a report's Receipt line with the current receipt taken in the same checkout.
- **525. The SOP's first review cycle is closed and the branch merges to the arc: all 38 findings fixed or closed, and
  three rebuttals upheld.** Upheld: `AGENTS.md` is outside the range and `review-format` already says how to get a
  receipt; adopting `test_support` and `lint_proof` waits until the Linux port lets them import; and `role.py`'s
  `newline="\n"` write is no copy of journal.py's, since the receipt hashes what it prints.
  - The lead ran `test_role` and `test_review` (50 passing). `test_agent_context`'s `ValidateChangesTest` has not run:
    it cannot import until the Linux port lands, when `dev.py tooling` covers it.
  - No second review cycle: nothing here builds, and the Linux port's reviews exercise the SOP next. The user watches
    for fragmentation (SSC.D522).
- **526. A lint finding only a Linux target raises is waived per site with a Linux-only marker in `lint_waivers.py`,
  after its guard is checked; it changes no C++ and no Windows lint result. If the full tree raises too many to judge
  one by one, the lead rules again.** This applies Linux workspace decision 21 to three
  `bugprone-unchecked-optional-access` findings: `causality_readers.cpp:79`, `collision_handling.cpp:66` and
  `loop_maps.cpp:94`.
  - Each waiver's reason names the guard that makes the access safe, and the reviewers judge that reason, so a real
    defect is fixed and not waived.
  - Rejected: rewriting solver lines to suit a check on one host, which needs a build to prove the bits; turning the
    check off on this host, which would drop a check that can find real defects here that Windows's target does not
    report.
- **527. The weighted-reflex fix is closed and leaves the arc's open items: upstream 6ae0121 is the pin, and node 8's
  agents read the solver there.** SSC.D354 and SSC.D366 are delivered: `is_reflex` in `solver/src/edge_queries.cpp`
  carries the turn rule, `tools/oracle/pins.mjs` and the corpus are at 6ae0121, and holed proof 17 has fuzz 199 green.
  The open item that said otherwise was stale, carried forward from session 9 after the port merged, and the lead
  repeated it to the user before checking.
  - `ISSUE-weighted-split-missed.md` stays open for its other symptoms, which are a known red and no part of this.
  - The one thing left is the user's: merging `fix/weighted-reflex-test` to `main` in their upstream repository, so its
    `main` holds the pin. Nothing here waits on it.
  - **AMENDED by the user, 2026-12-23:** The user merged the fix to upstream's main, a straight merge with no code
    change, so nothing is left of this. The pin stays 6ae0121 and no new bundle is needed.
- **528. The user, 2026-12-23: The oracle export is to run in this workspace too: the runtime pin admits Linux, provided
  an export here matches the committed `tests/oracle` byte for byte, apart from the line that names the runtime.** The
  user's words: "Yes A. Ongoing low-maintenance cross-platform reproducibility is one of the mandates of this project."
  - `provision` gains Node 24.6.0 and TypeScript 5.9.3, the second checked against the pin's hash. The work follows the
    Linux port's merge, and is measured before any pin moves.
  - If the bytes differ, the difference is a finding about reproducibility to be understood, since that is itself the
    mandate, and until it is understood the export runs on Windows and its data returns by bundle.
- **529. Rulings on the Linux port's first reviews: the host difference becomes one design behind `hosts.py`, not
  conditionals across the tooling, and spec decision 1, which licensed the scatter, is corrected.** The style review
  counted 34 host branches in 11 modules with 4 in `hosts.py`. This is the fragmentation the user watches for
  (SSC.D522), and the port is the first large test of the SOP.
  - The two unconfirmed safety findings stand: micromamba runs with the account's real `HOME`, so its package cache lies
    outside the toolchain and could bypass the hashes; and `killpg` on a reaped leader's id could reach a recycled
    group.
  - `programs.NODE` resolves by host, as data. The oracle's runtime pin is untouched here: that is SSC.D528's later
    work.
  - A second review cycle follows this revision, given its size.
- **530. While the Linux port is in revision, two documents go to spec writers: node 8's proof amendment and unit
  breakdown, on `docs/node8-units`, and node 11's spec, on `docs/recursive-subdivision-spec`.** Neither needs a build or
  `dev.py`, and upstream is readable at 6ae0121 (SSC.F150). The user asked what could proceed in the interim. The specs
  remain the lead's or the user's to approve.
- **531. Rulings on the port's first revision: host branches outside `hosts.py` fell from 34 in 11 modules to 1,
  measured by the lead, and the revision goes to a second review cycle.** Settled and not to be raised again: help text
  counting `all 15` is outside decision 5; a leftover aside folder waits for the next provision that builds, under
  decision 10's literal reading; WSL's GCC stays unpinned. Open for cycle 2: whether the process handling in
  `posix_api.py` (a `/proc` walk, pidfd signals and a watcher process, 247 lines) is more than the findings required,
  against LE.R7.
- **532. Rulings on node 8's unit questions: scan 2072 becomes the red row `holed_specimens_scan_2072` on
  `ISSUE-weighted-split-missed.md`, as SSC.D368 and SSC.D369 rule; proof 12's `skeleton.holed.invariants` row is
  dropped, since node 7's invariant rows already walk every listed case; and fuzz 199, `grid_523` and `grid_1977` take
  step rows, since `has_step_row` reads known reds and their bits are what upstream records.** The frame check's
  expected class and the data's size stay with the user, as proof 25, proof 6 and SSC.D328 leave them.
- **533. The user, 2026-12-23: The user downloads the repository after the tooling lands and verifies it on the Windows
  host before it is declared stable.** The lead expects this to be `gate` on a new clone from the bundle, which would
  also give node 1's owed fresh-clone run. Node 8's first wave may be written meanwhile, and its builds wait on that
  verdict only if the lead or the user say so.
- **534. The user, 2026-12-23: Node 8's unit H13 changes the frame check's expected class from `unresolved` to
  `skeleton`, and interactive-demo exit 6's and decision 14's wording follow.** The user's words: "yes agree". This is
  the ruling proof 25 and SSC.D328 left to the user, and it is the one change node 8 makes to node 9's files.
- **535. The user, 2026-12-23: About 0.3 MB of new holed oracle data is agreed, with an export over 3 MB still returning
  to the user.** The user's words: "Yes, because this is the pragmatic path of least resistance to the other side of
  Node 12." The lead takes that as a standing test for choices on the way to parity: prefer what reaches node 12 with
  least resistance.
  - **AMENDED by decision SSC.D626:** The sentence is confined to the data question it answered and is no standing test.
- **536. Node 8's two specs are approved under the roadmap rule, with SSC.D532, SSC.D534 and SSC.D535 applied.** The
  breakdown in `node8-solver-units.md` stands: 19 units, with a first wave of H1 to H8 and T1, and E1 beside them.
  `low-entropy-design` was read before approving. Its questions section is settled by those rulings.
- **537. Rulings on the port's second review cycle: the findings are fixed except three ruled out under SSC.D535, and
  this is the last revision before the first build; a third review cycle does not run unless the build or the Windows
  check shows a need.** The user agrees that node 8's wave holds until the port clears review.
  - Ruled out, safety F3: Ctrl-C during provisioning may wait out a running transfer, and nothing is harmed. Safety F7:
    a process whose leading thread has exited while others run; no program this tooling runs does so. Safety F12: the
    recycled session id needs a wrap of the whole id space between the reap and the walk.
  - Upheld: safety F1, F2, F4, F5, F6, F8, F9, F10, F11 and F13, and style's four unconfirmed simplifications of
    `posix_api.py`, which remove machinery. Safety's reading found no change of Windows behaviour, from reading alone.
  - The reports of cycles 1 and 2 show convergence: 56 findings, then 50, with the branch count at 1 and the second
    cycle's safety findings edge cases.
  - **AMENDED by decision SSC.D626:** Safety F3, F7 and F12 are no longer ruled out by SSC.D535: they are open again for
    the lead.
- **538. The user, 2026-12-23: The `required` member-default idiom is not adopted, and class-over-struct is not applied
  broadly: open structs stay the default, under CPS.R67 and CPS.R68.** The user asked for a cost-benefit and warned
  against adopting it for novelty; the lead withdrew its own recommendation after measuring. Recorded as declined so it
  does not return as a new idea.
  - Measured under the project's flags on GCC 15.2 and clang 22.1.5: a field with no default omitted from a designated
    initialiser is already refused for `int`, `strong_value` and `vector`; only `{}` and `T value;` compile silently,
    and R35's lint covers assignment afterwards.
  - `consteval` was the one form that worked on both compilers. `static_assert` fires on GCC even when the field is
    given, and `std::optional` fields are ambiguous. MSVC is untested.
  - Revisit on a real bug from `{}` on such a type, or if MSVC's side of the gate lets a missed field through. A class
    remains right for one type with a named invariant, under CPS.R68.

## Findings

- **F144. On this Linux workspace at 12fd808, GCC 14.2 with `maybe-uninitialized` not fatal builds everything and
  reproduces the gate's figure: 11,854 passed and exactly the manifest's 59 known reds, parity 849 equal and 1 excused
  of 850, 357 awaiting node 8; the viewer builds, runs and passes its frame check twice with identical images.** (the
  lead, built and run in this workspace, 2026-12-23) Neither compiler builds it as the flags stand.
  - GCC 13.3, the preset's `/usr/bin/g++`: the solver builds; 13 test files fail, mostly rejecting `.field{1}` on a type
    with an explicit constructor, some on `null-dereference`; `kept_selection.cpp:215` and `session_shown.cpp:119` fail
    on `maybe-uninitialized`.
  - GCC 14.2: those same two fail, and `strong_value.h:11` through `wavefront_links.cpp`. That they are false positives
    is unconfirmed.
  - `dev.py` cannot start here: `windows_api.py` loads kernel32 on import. Not run here: lint, sanitisers, ARM64, the
    picture check.
  - `github.com` does not resolve, so the viewer's pinned archives cannot be fetched. crates.io gives SDL 3.4.18
    (`sdl3-src`) and ImGui `1.93.1 WIP` (`dear-imgui-sys` 0.22.0), each matching the crate index's checksum, not the
    pinned hashes. conda-forge carries GCC 15.x and LLVM 22.1.x tools, but not 22.1.8.
- **F145. With conda-forge's GCC 15.2 and clang 22.1.5, the project builds here under its unmodified warnings and gives
  the gate's figure: `linux_gcc` and `linux_clang_sanitised` each 11,854 passed with exactly the manifest's 59 known
  reds.** (the lead, built and run in this workspace, 2026-12-23) This removes the relaxed warning of SSC.F144.
  - `linux_gcc`'s parity is 849 equal and 1 excused of 850, 357 awaiting node 8. Parity under the sanitisers ran past 10
    minutes and had not finished when this was written.
  - The viewer builds on GCC 15.2 with SDL's Wayland, DRM, Thai and io_uring options off and conda-forge's X11 headers
    on `CMAKE_PREFIX_PATH`: conda's sysroot hides the host's. Its frame check passes twice with identical images.
  - clang-format and clang-tidy 22.1.8 run from PyPI's wheels at `<package>/data/bin`, and clang-tidy's wheel holds its
    builtin headers. Lint has not been run on Linux targets.
  - These builds were by hand, in trial folders, with no `dev.py`. There is no `sudo` here.
- **F146. In this harness a delegate inherits `CLAUDE.md` and `.claude/rules/` but not the project's skills, agent
  definitions or hooks.** (the lead's probe delegate and its own checks, 2026-12-23) So `low-entropy-design` reaches a
  delegate only if something makes it read the file, and no rule of the SOP that depends on a skill loading or a
  definition applying holds by itself.
  - Probe delegate: "Shell Command Granularity" and the clean-room boundary were in its context; no `LE` rule text was;
    its skills were the six built-ins; the Skill tool answered `Unknown skill: low-entropy-design`; it could dispatch
    only Explore, general-purpose and Plan; its context names no model.
  - `python Scripts/journal.py show LE.R23` printed the rule for it, so the serials resolve from a delegate.
  - Hooks: a Write of a Notes file with no front matter drew no feedback, and `notes_schema.py check` then reported it
    as an error, so the PostToolUse hooks did not fire. `format-cpp.py` and `check-notes-schema.py` are therefore not
    running here.
  - The session was launched with `--project-config-root /var/lib/claude-code/data/config`, a root-owned folder holding
    no `agents` or `skills`, with `--setting-sources user,project,local`. That this flag is the cause is the lead's
    inference, not tested.
- **F147. SSC.F145's clang figures were measured with Ubuntu's LLVM 18 binary tools likely in the build, since
  `dev.py`'s other-LLVM check did not run on that hand build.** (the implementer's refusal report, read against the hand
  build's method, 2026-12-23) For a Clang compiler CMake looks for `llvm-ar` and its like first, and conda's clang
  package carries none, so `/usr/bin/llvm-*` leading into `/usr/lib/llvm-18` were probably used for archives and the
  symbolizer. That they were used is inferred, not measured. The compile itself was clang 22.1.5's. The figures are to
  be measured again through `dev.py` once the toolchain holds its own tools.
  - The combined conda resolve matches spec decision 8. `libllvm22` resolves to 22.1.8 beneath clang 22.1.5, and
    `gcc_impl_linux-aarch64` is build `_18` where x64 is `_19`, both 15.2.0.
- **F148. A fresh general-purpose reviewer working under the SOP found all six of the planted `low-entropy-design`
  violations: LE.R11, R13, R15, R16, R23 and R25, at the key's locations, with ten further findings.** (the planted
  proof's run under the SOP, report read by the lead, 2026-12-23) Its receipt matched `role.py receipt`, and it left the
  tree clean at the same commit.
  - It had the role's name and one file under an ordinary name, with the answer key absent from its tree.
  - The limits of this result: one run, on one 95-line Python sample with clear violations. It shows the rules reach a
    delegate and get applied on an easy case, not that subtle violations in a C++ range will be caught. The brief named
    `role.py` itself, so the rule file's automatic pickup is untested until it reaches the main checkout.
- **F149. A delegate spawned in the session that merged `.claude/rules/delegate-sop.md` did not have it injected: its
  context held `CLAUDE.md` and `working-style.md` alone, so this session's memory files look fixed at its start.** (the
  lead's probe delegate after the SOP's merge, 2026-12-23) The probe was told only its role's name, and found the rule
  on disk by itself, from a hint in the commit list; it then loaded the role, and its receipt matched. That route is
  luck, so this session's briefs name `role.py` outright. Whether a new session injects the rule is untested, and the
  next session checks it first.
- **F150. The upstream TypeScript is in this workspace: the user's bundle is cloned at
  `/home/me/Uploads/procedural-geometry-ideas`, checked out detached and clean at the oracle's pin, 206b78d.** (the
  lead, from the user's bundle, 2026-12-23) Bundle: `/home/me/Uploads/procedural-geometry-ideas-weighted-reflex.bundle`.
  `main` is at the pin. `origin/fix/weighted-reflex-test` is three commits past it, 531ca56 to 6ae0121: the reflex fix
  in `solver-context.ts`, its tests and an issue note.
  - Node 8's agents read the solver at the pin. Nothing from upstream has been run here, and `oracle check` against it
    waits on the Linux port.
  - The fix's commits lie outside the pin. Whether the reflex fix's port stays held against parity, and what it does to
    fuzz 199's red row, stays open item 17 for node 8.
  - **AMENDED by decision SSC.D527:** The oracle's pin is 6ae0121, not 206b78d (tools/oracle/pins.mjs,
    tests/oracle/index.txt); the checkout is moved there. The reflex fix is inside the pin.
- **F151. The first `dev.py` verification on Linux, part read: `linux_gcc`, `linux_gcc_fma`,
  `linux_gcc_exceptions_rtti`, `linux_clang` and `linux_clang_fma` each PASS with 11,854 passed and 59 reds, parity 849
  equal and 1 excused of 850, 357 awaiting; `check` FAILS with 56 findings on the real tree.** (the verifier's logs at
  b1f3d9b, read by the lead as the session closed, 2026-12-23; the run had not finished) This carries the clang figures
  through `dev.py`, on the toolchain with its own tools, and removes SSC.F147's caveat for those presets.
  - Not yet read when the session closed: `linux_clang_sanitised` was still in parity, then the picture comparison,
    `viewer check` and `tooling`. Their results, if the run finished, are beside the logs in the port's worktree,
    `Saved/verify/linux-first-verify/`. If it did not, run them again.
  - The findings seen include `bugprone-unchecked-optional-access` in tests and `readability-qualified-auto` in
    `tools/oracle_reader`. They were not counted by check or judged. Whether they are real or Linux-header noise is
    SSC.D526's question.
