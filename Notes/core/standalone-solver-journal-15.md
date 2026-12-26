---
title: "Standalone Solver: Session 15 Journal"
type: workflow
area: core
status: active
date: 2026-12-26
record_of: [standalone-solver-vision.md, standalone-solver-roadmap.md, standalone-solver-scope-decisions.md]
---

# Standalone Solver: Session 15 Journal

**This is the head of the thread**, continuing [session 14](standalone-solver-journal-14.md). Decisions continue at 596
and findings at F171, cited project-wide as SSC.D596 and SSC.F171.

## Reading order for a fresh context

1. §2, §4 and §5 below, then §3 for the operational manual.
2. Earlier decisions and findings only where this journal cites them, each with `journal.py show <id>`. **Do not read
   any journal end to end**, this one included.

## 1. The arc's charter

Convert the UE C++ straight-skeleton package into a standalone, MIT-licensed C++20 library with a host-free demo (SSC.D1
to SSC.D4). The vision is standalone-solver-vision.md, the scope is standalone-solver-scope-decisions.md and the route
is standalone-solver-roadmap.md, all beside this journal.

## 2. State as at bootstrap

**Not yet measured.** Session 14's §2 is the last measured state; re-measure, then replace this with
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

1. **Node 8's third wave: H12, then H13,** cut from the arc branch. Every reviewer brief searches all of `tests/` and
   `solver/src` for each new helper name (SSC.D565). H12 owns the row that `attach_third_fronts` runs on several rings
   and not on one (SSC.D573), and H10's function is now `close_rings_into_children`. H13 is what opens holed solving in
   the demo: it changes the frame check's expected class (SSC.D534), rewords `several_rings`' sentence (SSC.D559) and
   gains `complete` false on scan 2072's row. H14 lands straight after it.
2. **Oracle on Linux (SSC.D528):** provision Node 24.6.0 and TypeScript 5.9.3, export at 6ae0121, compare with
   `tests/oracle`. A difference is a finding about reproducibility. E1, E2 and the door's merge wait on it. It changes
   the shared toolchain, so no verifier runs beside it.
3. **The self-contact door's unit** (`self-contact-door-decisions.md`), behind wave 2 and ahead of node 11's code, with
   its known reds (SSC.D10) and two committed oracle rows that change.
4. **Node 19, the Bevy package** (SSC.D592): its own worktree from the arc branch, widening the spike's C interface on
   `feature/bevy-spike` to the solve, matching the oracle's bits. It yields to the solver for the verifier, `Scripts/`,
   the lock, review and the lead's attention.
5. **The rest of node 10, G4 to G13,** then node 11's code, behind the door.
6. **Node 1's two guidance texts** (verification 14): `standing-cpp-team` names the tiers, and `cpp-verifier` says it
   never substitutes a narrower one.
7. **A new bundle for the user's Windows `gate`** (SSC.D533), which also proves: `gate.run`'s tree verdict,
   `check_cited_rows` reading the snapshot, `compile_entry`'s MSVC path, `prove_wrong_hash`'s words on Visual Studio's
   CMake, the snapshot's inner `verify all`, `plant_parity` planting every single-loop known red, and `git ls-files -v`
   in the tree reads (SSC.D578, SSC.D585).
8. **Before any merge to main:** nodes 1 to 9 complete, the Windows `gate`, the user's Opus audit in their other
   workspace, and the user's agreement.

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
36. **For the user: the project has no Python style skill.** The tooling fix's style reviewer held 30 findings on Python
    to `low-entropy-design` alone (SSC.D582). Whether one is wanted is the user's.
37. **For the user: CLAUDE.md wording, drafted and not applied (SSC.D578).** `verify` row, add: "It ends `INCOMPLETE`
    unless the tree was clean at its start and end on one commit." `gate` row, add: "It ends `INCOMPLETE` unless what it
    judges was clean at its start and end on one commit."
38. **Item 15's godot-cpp half is answered (SSC.F169, SSC.D593):** it builds from the Go proxy, and its licence question
    is closed. Parcel-method patents stay unsearched. Node 16 still needs a `dev.py` operation, a preset, a new kind of
    lock entry, hidden exports, no RPATH and a licence notice.
39. **foundation-decisions.md is over its 500-line budget (502):** its next amendment splits it. Item 11 is partly
    stale: boundary-decisions.md was 330 lines at SSC.D586's writing, and the scope spec's versioning decisions have
    moved out.
40. **Spent worktrees to retire,** after copying their ignored `Saved/` out (SSC.D265): `Saved/worktrees/` holds
    node8-h9, node8-h10, node8-h11, node8-wave2, audit-s14-solver, audit-s14-tooling, audit-s14-fix-solver,
    audit-s14-fix-tooling, contact-door-spec and wave2-cycle2. Their reports and verifier records live there alone.
    Scratch scripts of the door's measures (`door.mjs`, `door_table.txt`) are under this session's scratchpad and are
    not tracked.
41. **The node 8 units file's H11 item 1 still says `solve_prepared` calls `find_holed_violations`;** it calls
    `find_violations_if_holed`.
42. **Known limits of the door, accepted by the lead and open to the user's overrule (SSC.D591):** a waist overlapping
    by exactly 1.00 floors turns between two refusing kinds, and notch tips far from the origin have no exact contact to
    read.
43. **Lessons of session 14 for the manual.** Have the verifier run `check` alone first and stop on findings: a lint
    slip otherwise costs a whole sweep. A clean textual merge of parallel branches can still not compile, as when a
    shared helper's signature changes under a sibling's new row. Verifier sessions are cut off about every 30 to 40
    minutes here: brief them to run each operation in the background, check `pgrep` before any start, and resume them.
    After a revision that reorganises tests, run a safety cycle for weakened rows: one caught two. A fix for a measured
    rule should be measured again by a different route: the door's test failed twice before alternation held, and each
    failure was found by scoring against an independent reading. A probe with a CLI that writes to its working directory
    needs a `cd` first: Godot's dumps landed in the repository root.

## Decisions

- **596. The user, 2026-12-26: this session freezes new code and edits to code, and is spent consolidating the notes and
  specs and finding every open question or issue that needs the user's attention and judgement.** The user's words:
  "This arc will have a freeze on new code, and edits to code. We've moved a significant portion of the project forward
  and this arc will be spent consolidating the notes, and specs, and making sure I haven't missed any open questions or
  issues that need my attention and judgement on."
  - The lead reads "this arc" as session 15 of this arc, and claims no new arc code: a claim merges into `main`, which
    needs the user's agreement.
  - The lead reads "code" as every tracked file outside `Notes/`: solver, demo, tests, tools, Scripts, CMake, and the
    guidance (CLAUDE.md, AGENTS.md, README.md, .claude). A change owed there is drafted or listed, not applied.
  - The next work of SSC.D595 (H12, the oracle comparison, the door's unit, node 19) waits on the freeze's lifting.
  - The notes work is on `docs/session-15-consolidation`, cut from e34e6f7, and its merge into the arc branch waits on
    the user's reading.
  - **AMENDED by the user, 2026-12-26:** The user confirmed the lead's first reading: "Yes, I meant session not arc.
    That was my mistake. This session of the arc, in one journal." No arc code is claimed, and this session's questions,
    record and close are all in journal 15: no second journal and no separate register beside it.
- **597. The user, 2026-12-26: an updated bundle, for the user to download and push to origin, is an outcome of this
  session, and does not violate the code freeze of SSC.D596.** The user's words: "An updated bundle for me to download
  and push to origin, would be a good outcome for this session, and not violating the code-freeze."
  - The lead cuts it last, from the head that holds the consolidated notes, and proves it on a scratch clone that starts
    at origin's last fetched tip, 12fd808.
  - The push is the user's. The lead merges and pushes nothing by this ruling, and first checks what the unpushed
    commits would publish.
- **598. The user, 2026-12-26: the anonymous workspace authorship of the unpushed commits is accepted, and history is
  not rewritten for it.** The user's words: "The anonymous workspace credit for commits is fine from my perspective. The
  library targets MIT license, so it would only seem an issue if it were obfuscating a human contributor. Since the
  priors commits list me and Claude already, that isn't the case."
  - The lead checked the premise at this ruling: LICENSE names Shipborn Software Solutions LTD as the holder; all 902
    commits on origin's branch have the user as author, 779 with a Claude trailer; the commits unpushed from it have the
    workspace's one identity, and each without a Claude trailer up to e34e6f7 is a merge commit.
  - None of origin's commits is signed, so the unsigned push follows precedent. Whether GitHub's branch rules have
    changed since is not visible from this workspace.
- **599. The user, 2026-12-26: the self-contact "door" is called the self-contact check in the notes: "check" or "gate"
  is the usual jargon, and a narrowed door reads as a private language.** The user's words: "Yes, \"refused at the
  door\" is ok as a metaphor, but the usual jargon is a \"check\" or a \"gate\". \"Narrowing a gate/check\" sounds like
  common SWE jargon, \"narrowing a door\" sounds like a more arcane DSL getting invented."
  - The lead chooses "check" of the two, as `dev.py gate` already owns "gate". The lead had offered the rename of the
    spec and its references as a notes-only change, and reads the "Yes" as taking it.
  - It covers living notes and the unbuilt names the spec plans. "Refused at the door" stays as a metaphor. The weight
    door stays: it is upstream's name and is in code, which is frozen. Earlier journal entries keep their words, so "the
    door" or "door n" there means the self-contact check or its decision n.
  - The rename changes no rule and confirms no approval: SSC.F171 and SSC.F174 are still the user's to rule.
- **600. the consolidation changes facts alone, and everything that would change a rule, an approval or what a test
  expects is a numbered question in §5.**
  - Applied: stale statuses, names, figures and questions already ruled, each checked against the tree or the ruling.
    The Linux workspace spec becomes `implementing`, as it is built and its fresh-clone exit is unproved. Node 8's and
    node 10's plans now name `compute_hypotenuse_slow`, which SSC.D314 requires.
  - Three issue notes are written for defects that had none (SSC.F172, SSC.F173, SSC.F175, SSC.F176). Their failing
    tests are code and wait on the freeze.
  - Left as they stand for the user: the self-contact check's `approved` status, every spec decision the audits dispute,
    and the deletion of any plan or branch.
  - At-risk evidence is copied, nothing moved, to `Saved/evidence/session-14` and `Saved/evidence/session-15`, which are
    untracked and travel in no bundle.

## Findings

- **F171. the approved self-contact door's 4-roundoff bar refuses inside waists that do not touch and that upstream
  solves correctly, against the user's words recorded in SSC.D588.** (audit B, re-measured by the lead on a fresh bundle
  of upstream's source at 6ae0121, Node 22.24, without session 14's scripts, 2026-12-26)
  - 301 waists (the door's own two-lobe exhibit and 300 seeded), each gap exact in unit space. At 0 roundoffs upstream
    is clean on 0 of 301; at 0.01, 2; at 0.5, 138; at 1, 287; at 2, 300; at 3 and at 4, 301. Door 44 and 45 refuse all
    301 at every one of these gaps; "refused only at exact contact" refuses the first alone.
  - Every clean answer's deepest node is within 2e-15 of the exact inradius of the deeper lobe, read from the caller's
    walls. So they are correct in depth, and not merely complete. Skeletons were not compared node by node, and this
    library was not run.
  - Door 43's row "exact or within the bar, 600, clean 210" merges the exact shapes with ones that do not touch, and
    open item 42 offered the user two limits without this one.
  - The spec is left as approved: which rule holds is the user's. The door's unit is not to start before that ruling.
- **F172. green tests pin two documented defects of upstream, and no ruling of the user permits either, against
  SSC.D76's "no test is green on a defect".** (audits B and C, each row and ruling read by the lead, 2026-12-26)
  - Five rows of `skeleton.solve_stages.pair` expect the phantom in-edge of ISSUE-snap-phantom-in-edge.md, kept by the
    lead in SSC.D404 and SSC.D503. No known red names that issue.
  - `skeleton.solve_stages.bisectors.max_offset.nan_source_offset_is_stored_nan` expects a stored NaN. Scope 47
    (SSC.D258) allows no public NaN without exception, SSC.D263 and SSC.D290 kept two upstream routes to one,
    `settle_public_doubles` clears neither, and no issue note covers them. Whether a valid input reaches either route is
    not known: the row plants its NaN.
- **F173. inside the extent the solve accepts (to 2^1022), scale alone gives a public infinity, silences the causality
  check, and will give node 10 wrong offsets.** (audit A, reproduced by the lead on a fresh linux_gcc build of e34e6f7
  and on upstream's source at 6ae0121, 2026-12-26)
  - The house (0,0) (0,2) (1,3) (2,2) (2,0) times 1e154 is `solved, complete` with a causality violation of
    `magnitude inf`, against scope 47 and SSC.D258.
  - ISSUE-far-translation-causality's rosette reports its violation (magnitude 0.19) at scale 1, and reports nothing,
    still complete, at that shape times 2^600 and times 2^-600: a result known to be wrong is returned as clean.
  - Upstream's `computeMaxOffset`, which offsets-faces 19 ports, gives an 83 by 37 rectangle 18.5 times the scale at 1
    and 2^500, infinity at 2^512, 19.027 times it at 2^-540 and 0 at 2^-700, each from a complete solve.
  - `canonicalise_for_solve` has no finiteness check (boundary 45, following upstream), so a NaN vertex is returned as a
    success, against SSC.D254's "public inputs of NaN are rejected" (read in code).
  - None has an issue note, a known red or a register row. This answers SSC.F172 for the infinity; a NaN `max_offset`
    from a valid input is still unshown.
- **F174. the approved self-contact door has three faults beside SSC.F171's bar: a second refusal of shapes that do not
  touch, a cure that cannot turn its own red tests green, and an approval the lead could not give.** (audit D, each
  point re-checked by the lead, 2026-12-26)
  - The slit (0,0) (0,10) (4.999999,10) (5,5) (5.000001,10) (10,10) (10,0) is 2.5e-7 apart in unit space. Upstream
    solves it complete with no diagnostic and deepest node 2.50000025, and door 5, 10 and 25 refuse it through the
    reading "no area", which they apply at any gap below the floor (session 14's door script, and upstream's source by
    the lead's own bundle).
  - Door 40 and ISSUE-inside-pinch-refused.md require `solve_skeleton` itself to return the correct result, and the cure
    of SSC.D576 is in node 13's sanitiser, which scope 66 says the solve never calls. Built as planned, the two reds
    stay red.
  - `Notes/_schema.md` lets a lead approve a spec that traverses a roadmap node. The door traverses none and amends the
    scope the user approved (SSC.D51), so the approvals of SSC.D587 and SSC.D591 are the user's to confirm or withdraw.
    Its status is left for the user.
- **F175. two more green rows pin a non-finite public output, against scope 47 and SSC.D76.** (audit D, run by the lead
  on a fresh linux_gcc build of e34e6f7, 2026-12-26)
  - `skeleton.boundary.for_solve.vertex_checks_outline_nan_x_middle` passes on `for_solve_vertex 2 nan 0.625`, the NaN
    that SSC.F173 found by reading.
  - `skeleton.geometry.measures.boundary_scale.empty_span_is_infinite` passes on +infinity, which geometry_measures.h
    documents. Node 10's units file says 1 for an empty span, and no ruling changed it.
- **F176. on a simple eight-vertex outline this library returns a grossly wrong skeleton as `solved, complete` with no
  diagnostic, and upstream does the same.** (audit E, reproduced by the lead on a fresh linux_gcc build of e34e6f7, on
  upstream's source at 6ae0121 and by eye, 2026-12-26)
  - The exhibit, a square with a porch turned about a degree, to three decimals: (-631.697,-359.164) (-645.23,-1059.033)
    (-845.192,-1055.167) (-847.126,-1155.148) (-947.107,-1153.215) (-945.174,-1053.233) (-1345.099,-1045.501)
    (-1331.566,-345.631). It has no crossing. One of its four interior nodes is at (-20832.668,19924.448), about 28,000
    units outside a shape 800 across, and the picture's arcs cross and leave the outline.
  - A second, float32, outline of the audit's has a node outside likewise, silent. The same porch axis-aligned is solved
    correctly.
  - The audit's seeded families found 46 gross silent results of 8,000 turned float32 rectangle unions, 12 of 4,000 at
    three decimals and none of 4,000 axis-aligned (its rates, not re-run by the lead). A cause shared with
    ISSUE-straight-bisector-collinear-walls.md is inferred, and that note shows nothing of this severity.
  - It is no porting bug. No note, test or ruling of the user covers it, parity cannot see it, and the soundness rules
    of single-loop proof 9 have no containment, crossing or tiling test.
- **F177. 54 of the 59 known reds return `complete` true, and 21 of them give a caller no signal at all.** (audit E,
  recounted by the lead from the manifest and upstream's committed records, 2026-12-26)
  - 33 carry a causality flag, which does not block and which the demo labels informational, and 5 are incomplete.
  - 20 of the 21 silent ones were admitted by the lead alone in SSC.D491. The audit measured four of them 4.2% to 6.3%
    short of area, which the lead did not re-measure.
  - Node 8's approved count of 42 bad holed cells omits
    `sweep_holed/holed_holed_d_the_courtyard_with_wings_jitter1x_s2`, recorded complete with no diagnostic. The audit
    measured it 4.5% short of area with a wall that no face walks, so 42 is at least 43.
- **F178. the solve's cost grows about as the cube of the vertices, so the basis on which the user kept the 2^20 bound
  (SSC.D218) understated it.** (audit A, the timings repeated by the lead on a fresh linux_gcc build of e34e6f7,
  2026-12-26)
  - `skeleton_svg` on the audit's wobbly loop took 0.28 s at 100 vertices, 3.1 s at 200 and 37 s at 400, stepping and
    drawing included, so each is an upper figure for the solve. The audit had 140 s at 576.
  - The user was told of hours at the bound from quadratic searches in the boundary. From this growth, inferred, hours
    start at a few thousand vertices. The warning of SSC.D221 was never built.
- **F179. work and conditions that the user set have left the handovers without a ruling.** (audits A to D, each absence
  searched again by the lead where it names a tool or a file, 2026-12-26)
  - Ordered and absent from next work: the long-solve warning (SSC.D221), the per-file lint cache (SSC.D359, SSC.D360),
    the roster sweep (SSC.D409), provisional whole-solve timing (SSC.D429) and the UI clean-up session (SSC.D489). The
    gate's parallel presets (SSC.D86) became serial pending a measurement that nobody owns.
  - Narrowed by a lead and not put back to the user: "no test is green on a defect" (SSC.D404, SSC.D503), "without
    exception" (SSC.D263, SSC.D290), "only at exact contact" (SSC.D591), DIFF-69's approved width (SSC.D290, SSC.D294),
    and one sentence of the user's made a standing test that then ruled out safety findings (SSC.D535, SSC.D537).
  - Never given an owner: the parcel-method patent search, open since session 1.
- **F180. the audit and Windows gates are further behind than the handover said.** (audit B, the commit counts and the
  probe read by the lead, 2026-12-26)
  - 81670de..e34e6f7 has had no Opus audit. Of it, edec000..e34e6f7, 15 code commits with wave 2 and both audits' fixes
    among them, has had no range audit of any kind, and the three-unit trigger is met before H12.
  - Nothing but `check` has run on Windows since the gate on 31af37a. At that commit `tests/probes/numeric_unity.cpp`
    included `vector_finiteness.cpp` with no pragma before it, so that gate's ARM64 fusion probe proved nothing for that
    file.
