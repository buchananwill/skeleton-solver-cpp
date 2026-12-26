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

As measured on 2026-12-26, session 15, from e34e6f7, the tip of `feature/standalone-solver`.
- **Branch:** `docs/session-15-consolidation`, cut from e34e6f7. It changes `Notes/` alone and is not merged.
  `feature/standalone-solver` is unmoved. Nothing is pushed: origin's last fetched tip is 12fd808.
- **Code is frozen** (SSC.D596).
- **Verified on Linux at e34e6f7, in a scratch clone, the logs read by the lead:** `check` 0 findings; `verify all`
  PASS, all six presets at 12,140 passed and exactly the manifest's 59 known reds by name; parity 849 equal and 1
  excused of 850, 357 awaiting; pictures PASS; `viewer check` PASS; `tooling` PASS, 826 tests with 92 skipped;
  `agent-check` PASS. The records are copied to `Saved/evidence/session-15/verify/`. The sanitised parity run took about
  20 minutes of its 30-minute limit.
- **Not run:** `gate`, Windows, ARM64, `oracle check`, and any Opus audit (SSC.F180).
- **Green does not mean right:** the figures above hold while the defects of SSC.F173, SSC.F176, SSC.F177, SSC.F183,
  SSC.F184 and SSC.F186 stand.
- **The questions for the user are §5.** They are taken one at a time, and the next is asked only when the user says
  "nq". Item 1's priority and home are ruled (SSC.D601, SSC.D602). Its reading of correct is ruled provisionally
  (SSC.D603, SSC.F186). Node 14's sweep spec is proposed, with ten questions. Item 2 is closed, its spec approved
  (SSC.D606 to SSC.D611). Item 3 is ruled (SSC.D612) with one confirmation left. Item 4 is next, on "nq".

## 3. Operational manual

- **Never run git clean or git stash --all here:** `Saved/`, the bundles under `build/` and the paper, where present,
  exist nowhere else.
- **Never read engine source, and never open a copy of ue-src** (SSC.D51, SSC.F12).
- **Keep repository-wide searches to tracked files** (`git grep`, or explicit paths), off ue-src and `Saved/`. Searches
  that honour .gitignore do not see `Saved/worktrees`: read those by absolute path.
- **Team:** standing-cpp-team. In this workspace each role is a general-purpose agent under `role.py`, with no model
  choice (SSC.D517, SSC.F146). Clerical changes to specs go to a delegate (SSC.D35).
- **Hooks do not fire here** (SSC.F146): run `dev.py format` and `notes_schema.py check` by hand.
- **A general-purpose delegate may be refused a report file** by the harness and return the report as text: the lead
  saves what matters.
- **Every brief names a scratch subfolder**, as delegates share the root and have overwritten each other's scripts. A
  long role output arrives as a preview and a saved file.
- **This Linux workspace:** the toolchain is `dev.py provision`'s, clang 22.1.5 with format and tidy at 22.1.8
  (SSC.D520). Never use PATH clang. Node here is 22.24, and the oracle's pin is 24.6.0 (SSC.D528).
- **On the Windows host:** clang is LLVM 22.1.8 through dev.py. CMake and Ninja are Visual Studio 2022's. WSL Ubuntu has
  GCC, clang, the aarch64 cross GCC and QEMU, which is slow; from Git Bash prefix wsl.exe with MSYS_NO_PATHCONV=1.
- **Upstream** is read-only at `/home/me/Uploads/procedural-geometry-ideas`, pinned at 6ae0121. Bundle it from src,
  never dist, into a scratch folder. A probe with a CLI that writes to its working directory needs a `cd` first.
- **Split an audit over whole sources by module.** A probe that shows no difference needs a control that does. A
  measured rule is measured again by a different route before approval (SSC.F164, SSC.F165, SSC.F171).
- **Complete, no diagnostic, parity and green soundness rows do not show that a skeleton is right** (SSC.F176): judge
  geometry against the input.
- **A lead's reading of a user's ruling is shown to the user as a reading.** A limit that narrows one goes in §5 for the
  user the same session (SSC.F179). When an item leaves §4 or §5, the ruling or commit that closed it is named.
- **Journal pointer:** in a fresh clone, run `journal.py use standalone-solver` first.
- **Never write into a tree while `check` runs there:** it needs a clean committed tree. Delegates work in worktrees
  under `Saved/worktrees`, and a verifier can use a scratch clone. A verifier's brief says to `cd` there first.
- **Merge the arc branch into a delegate's branch before it reads new journal ids,** and commit before cutting its
  worktree. Merging into the arc branch is the lead's, `--no-ff`.
- **A verifier runs `check` first and stops builds on findings. Otherwise it never stops at the first non-PASS** where
  later steps do not depend on it (SSC.F67). Its sessions are cut off here: it runs each operation in the background,
  checks `pgrep` before any start, and is resumed, never duplicated. Allow 60 minutes for the lint lock.
- **Each `test` run deletes old reports.** An unfiltered `test` needs the smoke target. A passing preset's log line
  carries all 59 red names: read verdicts cut to about 120 characters.
- **Parallel branches can merge cleanly and not compile, or define one name twice and crash** (SSC.D472, SSC.F157). Read
  each resolved hunk in a shared list, and scan a failed link's objects with `nm`. The probe needs its pragma before
  each source (SSC.F156).
- **A first MSVC build fails on warnings lint cannot see,** and window files are tidied only by `viewer check`. Use
  `error_code` forms of `std::filesystem` in no-exceptions code (SSC.F139). No test depends on catching a C++ exception
  (SSC.F40).
- **After a revision that reorganises tests, run a safety cycle for weakened rows.** An automated test does not judge
  how the demo looks before the user has seen it (SSC.D485).
- **Spec wording follows a user ruling in the same session:** every spec that states the changed edge is aligned
  (SSC.D161). Every reviewer brief searches all of `tests/` and `solver/src` for each new helper name (SSC.D565).
- **Vocabulary:** a rule at the solver's entrance is a check. "Gate" is `dev.py gate` alone (SSC.D599).
- **Upstream's core tests** run from packages/core with Jest's cache redirected, --coverage=false and --watchman=false,
  and take about 300 s. They have not been run in this workspace.
- **A revision whose check fails on a sibling branch's names** lints with those headers copied in uncommitted.

## 4. Next work

The code freeze of SSC.D596 stands until the user lifts it.

1. **The user's answers to §5, items 1 to 7,** then the notes that follow from them: each answer is a decision, and
   every spec that states the changed rule is aligned in the same session.
2. **The merge of `docs/session-15-consolidation` into the arc branch** on the user's reading, and their push from the
   bundle (SSC.D597).
3. **During the freeze, if the user agrees:** the Windows `gate` on the bundle, the Opus audit over 81670de..e34e6f7 and
   the read-only roster sweep.
4. **When the freeze lifts, the porch correction first (SSC.D601, SSC.D602):** by the collinear reading (SSC.D603, with
   its cost in SSC.F186), the test that no node lies outside its polygon over the whole corpus (SSC.D604), failing tests
   that answer each cause of SSC.F183 separately, judged against that reading and with the band's porches among them, a
   spec of the correction for the user, the fix as DIFF-75 with its excusals named case by case, and the finding written
   up for upstream to adopt. Then the 26 rows of SSC.F196 turned to the correct result as known reds, a red for the
   porch's non-finite route (SSC.D612), and the failing tests of §5's other lead items.
5. **Node 8's third wave: H12, then H13, with H14 straight after,** once the audit of item 5 in §5 is settled.
6. **Oracle on Linux (SSC.D528):** provision Node 24.6.0 and TypeScript 5.9.3, export at 6ae0121 and compare. SSC.F111
   found Node 24.6.0 on Linux byte-identical at the older pin, for fewer data sets. E1, E2 and the self-contact check's
   merge wait on it, and no verifier runs beside it.
7. **The self-contact check's unit,** its spec approved (SSC.D611), when the freeze lifts and behind the porch
   correction. Its merge waits on SSC.D528, and node 11's code follows it.
8. **The rest of node 10, G4 to G13,** once §5 items 4 and 8 are ruled and item 3's confirmation is given.
9. **Node 19, then 16, as yielding tracks** (SSC.D592), each from a narrow spec (§5 item 10).
10. **Before any merge to main:** nodes 1 to 9 complete, the Windows `gate`, the Opus audit and the user's agreement.

## 5. Open items

Rewritten whole in session 15, from five audits over the notes and checks of their main claims against the tree. It
replaces the 43 items carried from session 14. Items 1 to 20 are questions for the user, ranked by when they start to
block. Each gives options and the lead's recommendation, and none is decided. "The audit" marks a figure the lead did
not re-measure. An answer can be as short as "4: as recommended".

**A. Before any code resumes**

1. **What is done about grossly wrong skeletons returned as clean?** An ordinary turned eight-vertex outline gives one
   (SSC.F176), and 21 of the 59 known reds are silent (SSC.F177). **Ruled: SSC.D601 for its priority, and SSC.D602 for
   its cure, which lands here first as DIFF-75 and does not wait for parity.** Its cause is found (SSC.F182 to
   SSC.F184), and the guard of SSC.F181 is withdrawn as a safety net. **Ruled, SSC.D603: the collinear reading within
   the floor, with a result that is neither never complete, held as the user's "I think I agree" until the correction's
   spec.** Its cost, learned afterwards and put to the user: 1,217 of 4,000 measured results change though valid today,
   and 89 of the 186 proved silent failures lie beyond the floor, where it says nothing (SSC.F186). What the backstop
   tests also returns to the user: a proved error, or no nearby input with that skeleton, and never a mismatch with two
   references. The containment test lands with the correction (SSC.D604, SSC.D605). What is left of this item follows.
   With it: is a causality violation still "informational" in the demo, and does it become blocking after parity?
   Recommend no to both: blocking would refuse right skeletons (SSC.F188), and what blocks is a proved error (SSC.F186).
   The weighted defect's rate (the audit: 90 of 7,823 stars) goes in its note.
2. **The self-contact check: ruled whole, and its spec approved** (SSC.D606 to SSC.D608, SSC.D610, SSC.D611). It is
   unbuilt and waits on the freeze and SSC.D528. Two things found on the way moved to their nodes' items:
   canonicalisation's flat slot to item 13, the pair scan as a kernel to item 14. Holed input keeps the floor's contact
   rule until parity, as the approved decision 28 says.
3. **Green tests on defects, and non-finite public values: ruled, SSC.D612.** No test is green on a defect, and the
   user's earlier rulings on non-finite values stand as made. 26 rows turn red when the freeze lifts (SSC.F196). **Left
   of it, one confirmation:** does SSC.D258's "no public output double is NaN or infinite" reach the three measures that
   SSC.D345 lets check nothing, on an overflow or a non-finite argument, and the conversions that check nothing? (a) No:
   scope 47 names them as arithmetic on what they are given, outside it. (b) Yes: each gains a way to refuse.
   **Recommend (a)**, as SSC.D345's reason was the cost of handling a refusal. An empty span's scale is no such case, as
   it can return 1.
4. **What happens at extreme scale?** (SSC.F173) It blocks node 10's G4 and G5. Since found: the porch at 2^1010 is
   complete with a node at infinity and NaN magnitudes, so the solve itself is in the question and not the layers after
   it alone (SSC.F196). (a) Reproduce upstream with notes and reds. (b) Geometry refuses outside a proven extent, as a
   deviation. (c) Compute in unit space now, adopting DIFF-17. (d) Narrow the extent the solve accepts. **Recommend (b)
   for Geometry, (a) for the causality check, and (c) at node 12.**
5. **Which audit is owed, and when?** (SSC.F180) (a) The user runs Opus over 81670de..e34e6f7 during the freeze, as it
   reads only. (b) A range audit of edec000..e34e6f7 here before H12, and Opus before `main`. (c) Waive the three-unit
   trigger until `main`. **Recommend (a).**
6. **When is the Windows gate run, and what closes a node now?** Verification 5 says every node and every merge passes
   `gate`, and SSC.D513 and D514 integrate on Linux. (a) Gate this session's bundle during the freeze. A node merges on
   a Linux sweep and reads `completed` only after a Windows gate. (b) A Linux sweep closes a node and `gate` guards
   `main` alone. **Recommend (a), and verification 5 reworded to say it.** It blocks node 1's exit and node 8's close.
7. **Node 8's bad holed cells are at least 43, not 42** (SSC.F177). (a) The silent cell gets its own note and a red at
   H15. (b) It joins the planned jitter note. **Recommend (a), and that node 8's two promised notes and its
   literal-input reds need not wait for the export.** With it, retirement 22's holed guard blind spot "has no input on
   record": this cell is one.

**B. Before the node named starts**

8. **Node 10: three confirmations.** An unbounded `max_offset` is absent, which was a "lean" whose explanation SSC.F119
   corrected afterwards (SSC.D300): recommend confirm. Quantities stay without opt-in arithmetic, the ruling that
   SSC.D267 deferred until measurements that have since run: recommend bare through node 12. Whether an infinite arrival
   can share a moment with a finite one (SSC.F126) was never settled: recommend a probe before G4.
9. **Node 11: four points outside its six ruled questions.** The 1% excusal can hide false refusals with their subtrees:
   recommend named excusals, expected none. Proof 27 lets the lead shrink the ARM64 exit: recommend any reduction
   returns to the user. `depends_on` makes it wait for node 10's completion where decision 39 lets work start earlier,
   and omits the self-contact check: recommend decision 39 governs. Its demo defers tints, picking and inspection:
   recommend accept. The proof carries upstream's open question of the drift bound's space with no owner: recommend
   node 14.
10. **Nodes 16 and 19.** The scope still forbids Bevy and a C binding, against SSC.D389 and D589: recommend amend §1,
    decision 53 and §3. The C interface was approved "only if it proves simple and workable" and is now stated flatly:
    recommend node 19's spec states the test and returns. The roadmap wants a spec before code and both tracks have
    none: recommend a narrow spec each. The user's intent is needed first on engine and Rust versions, platforms, names,
    where each is published and whether Godot carries Parcels.
11. **Node 12, the parity milestone.** Eleven register candidates and DIFF-11 expire with no node to rule them:
    recommend node 12's spec disposes of each. CAP-19's waiver ends at node 12 though node 17 needs every capability:
    recommend extend it through the release. CAP-04 is marked delivered and is partly private: recommend add node 13.
    DIFF-20 and 21 say "as upstream" for what the library does not have: recommend "not offered, held". Scope 21's list
    omits four deviations: recommend the register is the list and each new or wider deviation is the user's. Nothing
    holds a known-wrong case's bits after parity: recommend goldens that are no tests. The milestone's evidence and host
    need the user's word.
12. **Node 15: parcel-method patents** have been unsearched since session 1, with no owner (SSC.F179). (a) The user
    commissions or does a search before its spec. (b) The user accepts the risk in writing. (c) Parcels leave the MIT
    release. **Recommend (a).** The licence and source of log, sin and cos are checked with it.
13. **Nodes 13, 14 and 17: intent and order.** Node 13: whether canonicalisation may turn a flat slot's end under the
    floor into a point, changing topology with an informational note alone (SSC.F189); the composed sanitise-and-solve
    call (SSC.D608); the fill rule's default, and the shape of the opt-in two-lobe policy. Node 14: the ten questions of
    sweep-suite-decisions.md §5, the fuzz budget among them (SSC.D604), which reds must be cured, and that it waits on
    13 and fuzzes Parcels. Node 17: where it publishes, and what "solved" means for Geometry, trees and Parcels under
    the versioning promise, and a pre-release constant, as `version.h`'s numbers alone read 0.1.0-dev as 0.1.0.
    Recommend each is asked before its spec writer starts.
14. **Node 18.** The self-contact check's pair scan is a candidate kernel, to price beside culling by bounding box and
    beside the solve it precedes (SSC.D611, SSC.F195). Its harness predates Linux: recommend build and bound here, and
    cite figures from Windows. The boundary "may be timed now" though the self-contact check will change it: recommend
    after the check. `docs/benchmark-spec` holds kernel definitions and query settings that the approved specs lost:
    recommend amend them in, then retire the branch.

**C. Rulings that block nothing yet**

15. **Work the user ordered that fell out of the handovers** (SSC.F179). Recommended for each: the long-solve warning
    goes to the UI clean-up session, on node 18's table; that session returns to next work after node 8; the roster
    sweep runs as a read-only listing, which the freeze allows; provisional solve timing parks until H15; the lint cache
    is the user's to schedule or withdraw; serial presets are accepted until someone measures.
16. **The 2^20 bound was kept on a quadratic cost and the solve is cubic** (SSC.F178, SSC.D218). (a) Keep it and
    document the solve's cost. (b) Also offer an estimate function, the question SSC.D221 left open. (c) Lower it.
    **Recommend (a), and (b) decided on node 18's table.**
17. **Lead readings that were made standing without the user's word.** SSC.D535's "path of least resistance" as a test
    for every choice, which ruled out three safety findings in SSC.D537: recommend confine it to the data question it
    answered. SSC.D580's weight on regenerable data: recommend confirm. SSC.D491's admission of 20 silent reds:
    recommend confirm, with the four that lose area given priority. SSC.D505's exception that a gap no test can reach
    needs a note and no red: recommend confirm.
18. **The vision omits the user's pillars** (SSC.D249): performance, maintainability and reliability, with determinism
    and the sanitiser. Recommend the lead drafts lines for the user's word, as in SSC.D402, among them the user's
    message of SSC.D608: the solver solves or says why not, as lightly as possible, with the sanitiser offered beside
    it.
19. **Guidance wording, drafted and held by the freeze.** Recommend approving each to apply when it lifts:
  - README's status, which a push publishes as false today: "**Status: pre-release, 0.1.0-dev.** Single-loop solves
    match the TypeScript and share its known defects: a complete result can be wrong. Holes are not yet solved." Its
    package line: "Godot and Bevy packages are planned under `bindings/`".
  - CLAUDE.md, `verify` row: "It ends `INCOMPLETE` unless the tree was clean at its start and end on one commit." The
    `gate` row: "It ends `INCOMPLETE` unless what it judges was clean at its start and end on one commit."
  - CLAUDE.md's frontier paragraph, owed by SSC.D602, after "unless the register lists the deviation.": "Parity is the
    minimum bar for correctness: an objective error of upstream's may be corrected here before parity, as a registered
    correction."
  - Verification 14's two skill texts: the tiers named in `standing-cpp-team`, and "never substitute a narrower tier" in
    `cpp-verifier`.
  - `verified_by`: the schema says `ctest -R` patterns and `dev.py test` selects whole dotted components, so node 7's
    filters select almost nothing there. Recommend the tool accepts a suite family and the schema follows.
  - SSC.D145 bans file-local types and about 50 exist: recommend allow them, as lint now catches duplicates.
  - No Python style skill, and no linter for the oracle's JavaScript: recommend neither. `agent-check`'s two parsers:
    recommend an agreement test. `/utf-8` for MSVC: recommend add with the gate's repairs.
20. **Small acknowledgements, one word each.**
  - Node 4's 21 holed pictures show refused solves until H13: recommend accept.
  - Node 9's exit 13 was met by a different run than it states: recommend the three typed commands in the gate's clone.
  - Completed specs of nodes 2, 6 and 7 already describe the unbuilt self-contact check: recommend mark them unbuilt.
  - The demo's save can overwrite another writer's file (SSC.D343), and its other limits (Windows 10 1903, the fill cap,
    off-canvas picking, untested panels, a leftover `.saving`) are the lead's: recommend acknowledge, with the save
    added to its note.
  - The split-spellings gap: recommend no test.
  - The fast hypotenuse: recommend SSC.D442 governs and it waits for node 18. The two switch-to-table candidates:
    recommend with the next unit in either file.
  - Node 7's spent plan, which the schema deletes and SSC.D511 tracked: recommend delete. The seam report: recommend
    archive.

**For the user to do, with no decision in it**

21. **Push from this session's bundle** (SSC.D597). It carries the arc and this session's notes. The side-branch backup
    beside it holds `feature/bevy-spike` (node 19's start), `feature/viewer-spike` and `docs/benchmark-spec`, and need
    not be pushed.
22. **Keep what no bundle carries:** `Saved/evidence/`, the session 14 reports and logs under `Saved/worktrees/*/Saved/`
    and `Saved/retired-worktrees/`, the log of the owed gate, as the last one's was deleted (SSC.D511), and the original
    paper, which is not in this workspace: confirm that the Windows checkout still has it.
23. **Later:** the host build tool's ISPC behaviour in the user's own words (SSC.D435); libpfm in WSL (SSC.D433); Godot
    of known provenance near release (SSC.D594). Housekeeping on the Windows machine: SSC.D65's LLVM backup and winget
    pin, and SSC.D511's fresh-proof clone.

**For the lead when the freeze lifts**

24. Failing tests for the three new issue notes and for whatever items 1 to 4 and 7 rule, before feature work.
25. H13's four promises: the frame check's class and its wording (SSC.D534), `several_rings`' sentence (SSC.D559), scan
    2072's `complete` false, the guard-order row. H12's row of SSC.D573.
26. Changelog lines owed with their units: the self-contact check's, SSC.D372's on `malformed_result`, each geometry
    header's, and the removal of "Holes are not yet solved".
27. The `atan2` vectors miss the band 2^-29 to 2^-27 that SSC.D268 asked for: add it at the next export.
28. The public pun check exempts every pair of doubles, wider than scope 68's three exemptions: narrow it or record the
    limit.
29. The smoke's includes-every-source rule exists twice (SSC.F78). Lint catches a duplicate type and not a duplicate
    function (SSC.F157). `tooling` is unprofiled (SSC.F97).
30. Demo: `get_shown_graph` has no production caller; `solve_deadline` is spelled twice; the `replace_session` pun check
    is partly empty (SSC.D475); rings still use `AddCircle`; the six buttons are unclicked and the double-click row uses
    real time; the known-defect label row can now be closed.
31. Node 16's list: a `dev.py` operation, a preset, a lock entry, hidden exports, no RPATH and the licence notice. Node
    17's guide: the notices a binary owes, which the Godot and Bevy packages owe too, a new thread's rounding mode
    (SSC.F96), the cost at the bound and the replay for a version bump (SSC.D49).
32. The source-of-logic wording in the standing texts is node 12's (SSC.F34). Node 11 writes the root-floor note and
    node 10's G12 the medoid note.
33. Spec tidying that this session proposed and did not apply, as none misleads an implementer: lint's roster of the two
    checks of SSC.D473, the amendments interactive-demo 54 promised to scope, lint and foundation, verification's Linux
    closing presets, DIFF-16's corrected figures, the pin in the single-loop and geometry specs' headers, scope 5's
    `atan2` notice, and the register's and recursion's wording of SSC.D588, which follows item 2.
34. Session 8's lint candidates (SSC.D173) left the lists with no ruling and are optional.
35. Retire the ten spent worktrees only after their `Saved/` is copied out (SSC.D265).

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
  - **AMENDED by the user, 2026-12-26:** Asked whether "filter" would be more precise, the lead advised against it, and
    the user ruled: "Fine, stick with check."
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
- **601. The user, 2026-12-26: the turned porch's gross failure (SSC.F176) is the top priority after the freeze lifts.**
  The user reproduced it in the TypeScript solver's web app. The user's words: "I copied your explosive \"porch
  failure\" finding to the web app Typescript solver, and that is indeed a doozy! I agree that it takes top priority
  after the unfreeze."
  - It settles the priority alone. How it is handled is §5 item 1, which stays open. The user takes §5's questions one
    at a time, and the lead moves on only when the user says so.
- **602. The user, 2026-12-26: the porch failure (SSC.F176) is fixed here first and upstream can adopt the findings:
  parity is a minimum bar for correctness, and no reason to wait on an objective error.** The user's words: "B. The
  Typescript team. This bug is serious enough that we found, we should fix it and the TS upstream can adopt our
  findings. If they can't update before we want to clear Node 12, then we document the divergence as unambiguously a
  correction on upstream. To be clear: the parity gate exists as a minimum bar for correctness, and to be pragmatic
  about things that could diverge with some ambiguity. It's not a reason to sit on hands if we find an objective error."
  - B was put as: fix it here as a registered deviation, ahead of parity, losing upstream as the reference on the cases
    the fix touches. It replaces the lead's recommendation of upstream first.
  - If upstream has not adopted the fix when node 12 is to close, the divergence is documented as a correction of
    upstream and does not hold the milestone.
  - It amends SSC.D29: a differing bit is still a porting bug unless registered, and an objective error may be
    registered and corrected before parity. A divergence with some ambiguity still follows upstream.
  - The code waits on the freeze (SSC.D596). What counts as an objective error in any other case is not decided here:
    the lead has made no standing test of these words (SSC.F179).
- **603. The user, 2026-12-26: walls collinear within the perceptual floor are one wall, at every stage of a solve, and
  a result that is right by no reading is never `complete`: the lead's recommendation on SSC.F184's question, which the
  user thinks they agree with.** The user's words: "I think I agree with your recommendation, but let me offer this
  longer reply also".
  - The recommendation was put as: "A. Collinear: within the floor they are one wall, at every stage", with C's "a
    result that is neither can never be `complete`" as the backstop. The porch's correct skeleton is thus the user's
    trace: the node at depth 250, then the centre.
  - "I think" is kept as said. The reading directs the correction's spec, which returns to the user and is where it is
    confirmed in detail.
  - **AMENDED by finding SSC.F186:** The ruling stands as said. The lead's wording of its backstop, "right by no
    reading", was unsafe as the lead had measured it: by two readings it would have refused 371 valid skeletons. What
    the backstop tests, a proved error or no nearby input with that skeleton, is for the correction's spec and the user.
- **604. The user, 2026-12-26: the corpus gains a test that no node lies outside its polygon, and a seeded,
  time-budgeted sweep suite is to be turned into a spec, the sweep's scale falling under node 14.** From the user's
  longer reply, in their words:
  - "The skeleton is obviously, trivially wrong, because it produces a node _outside_ the original polygon." "If we
    don't already, we have to add a test that checks exactly this, against the corpus." "As well as the corpus, we
    clearly don't have robust enough sweeping/fuzzing tests that this was able to slip through."
  - "We test a very large number of such shapes cheaply, even in parallel." "We need a basic measure of how long one
    such solve takes, including the time to check its result doesn't violate any of the suite of _output_ validations
    (i.e. things that a user of the library doesn't have to pay for, because they can take them on trust thanks to the
    test suites)." "We decide a budget for how long we want to test in a normal CI check, and divide that by the time
    per case. We generate that many cases."
  - "The cases tested should be pseudo-randomly sampled, from a seed. Test runs on different days use different seeds.
    CI gradually builds up a list of seeds known to fully validated on solver version X." "Prior to release (and future
    releases), every prior seed is re-run to verify it still passes. This is permitted to take a significantly longer
    time: we're doing due diligence on the shipped product."
  - The generators, in four: transforms applied uniformly to every vertex ("if a semantically identically shape happens
    to have different FP values, does it still solve or fail as expected?"); jittered vertices, especially of simple
    exact rectilinear shapes; transformed features, such as the porch slid round the perimeter without trusting
    symmetry, narrowed towards a zero-area sliver, and moved along its host edge's normal; and combinations of the
    three.
  - "We need to add _much_ richer and exhaustive sweeps, but budget for the time they take realistically. They mustn't
    drag daily CI/CD to a halt. The thoroughness is incremental, but also verifiable en masse at critical points."
    "Finally, the scale of this proposal falls under n14: Hardening."
- **605. the spec writer is dispatched for node 14's sweep suite (SSC.D604), as `sweep-suite-decisions.md`, and the spec
  stays `proposed` for the user to read.** `low-entropy-design` and `planning-session` were read first. The lead does
  not approve it: it is the user's design and it holds questions only the user can rule.
  - The lead reads the corpus's containment test as separate from the sweep's scale: it is owed with the porch
    correction, the first work after the freeze, and only the sweep waits for node 14.
- **606. The user, 2026-12-26: exact contact is exactly zero: an inside pinch is refused where it touches or is past,
  and any gap is attempted, as SSC.D588 said.** The user's words: "'On a 1 km shape, 4 roundoffs is about half a
  picometre, and the perceptual floor is about 1 mm.' good point well made. I agree 'A'."
  - A was put with its cost: a tip meant to touch is refused or solved by how it rounded, and below 1 roundoff some
    results are wrong, which the backstop of SSC.D603 is to keep from being complete (SSC.F187).
  - It removes `exact_contact_bar` and supersedes that part of SSC.D591. The self-contact check's spec goes to
    `iterating` while §5 item 2's other parts are asked: its approval is the last of them.
- **607. The user, 2026-12-26: "no area" refuses only at exact contact: a feature that is open, however thin, is
  attempted, and a spike or slit of zero width stays refused.** The user's words: "Yes your wording made a conflation of
  slit/slot/porch/spike later on. The slit produces exactly the \"cuts to the far wall\" effect. The slot also distorts,
  but like the spike it mostly preserves the \"clean\" roof shape." and "A accepted."
  - A was put with the flat slot's cliff as it is (SSC.F189): canonicalisation turning an end under the floor into a
    point is its own question, for node 13 and the user, and this ruling does not accept or cure it.
- **608. The user, 2026-12-26: an inside pinch's refusal is the solve's contract and no defect: the sanitiser is the
  cure, offered beside the solve and never inside it.** The user's words: "I agree A is the more honest design. My
  message to the user (post release at n17(?)) would be: the solver solves, or explains why it won't, in the most
  lightweight way possible. That is a conservative design, but next to it we offer the sanitizer. The user may accept
  the refusals, adopt the sanitized pipeline (we can certainly expose an API saving them having to wire this
  boilerplate), or sanitize in their own way. Do you agree that aligns with what we're doing?"
  - A was put as: the solve refuses a pinch by name with a green test and no red one, and the two exhibits become exit
    tests of node 13's sanitiser, which amends SSC.D576's second part.
  - The message is the release's, at node 17. The convenience API composes sanitising and solving as a call of its own,
    so scope 66 holds: its declaration is node 13's spec's.
- **609. The user, 2026-12-26: "solved and wrong" breaks the release's promise, and how such results are closed is node
  14's detail, ruled then.** The user's words: "'\"Solved and wrong\" breaks the promise' agree, and it's the devil in
  n14's details. We'll cross that bridge then. The sweep suite will raise the bar for detecting ongoing defects. How we
  close them will be on us..."
  - The general choice of SSC.F192, checking every result or guarding each cause, is left to node 14. The porch's
    correction stays the first work after the freeze (SSC.D601, SSC.D602), and this ruling does not move it.
- **610. The user, 2026-12-26: the self-contact check asks one exact question on the prepared outline: do the two edges
  share a point.** The user's words: "Agree A."
  - A was put as: exact in the numbers the solver solves, so the check and the solver cannot disagree, at the cost that
    an input that missed by a roundoff in the caller's numbers can be told it touches itself, and that the 401 opposite
    cases are attempted.
  - It retires the sector test, the reading "short" and decision 51's claim (SSC.F193). The rewritten spec returns to
    the user for approval and is not approved by this.
- **611. The user, 2026-12-26: the self-contact check's rewritten spec is approved, its three new choices with it:
  refusals say where, the limit that makes it quadratic, and the refusal's sentence.** The user's words: "N2 looks like
  a strong candidate for SIMD, i.e. an ISPC kernel. Quadratic doesn't have to hurt too badly if it's well parallelized,
  no? We're not writing a long-running process to read Xions of data rows or handle an API endpoint: outlandishly large
  (detailed) input data already will give a solve that defies realtime applications." and "Spec is approved."
  - The vectorised pair scan is a candidate for node 18's study. A change there follows node 17 (SSC.D438, SSC.D442),
    and this ruling does not schedule one.
  - The user's remark on outlandish inputs is recorded as said, with no standing test made of it.
- **612. The user, 2026-12-26: Question 3: "no test is green on a defect" (SSC.D76) holds absolutely, and the user's
  earlier rulings on non-finite values stand as they made them.**
  - The user's words: "'"no test is green on a defect"' definitely. '"no public NaN or infinity, without exception"'
    intuition yes, but not against my earlier self. No need to flip-flop on this."
  - The lead's reading, shown to the user as a reading: SSC.D254, SSC.D258, SSC.D300, SSC.D345 and SSC.D577 are neither
    widened nor narrowed. What only a lead ruled (SSC.D148's boundary 45 against SSC.D254, SSC.D404, SSC.D503, the empty
    span's infinity from a review) is no earlier self of the user's and does not keep a row green.
  - By SSC.D258's own clause "Internal values are unchanged", a stage row that expects upstream's non-finite internal
    value is no pin. A row on a public function or on the last public pass is one.
  - DIFF-70's every -0 is SSC.D258's own "no public output carries -0", and DIFF-69's refusal serves SSC.D258: neither
    needs another ratification.
  - Left to the user, as two of their rulings may meet there: whether SSC.D258 reaches the three measures that SSC.D345
    lets check nothing, and the conversions that check nothing.
  - No test changes under the freeze (SSC.D596). The rows turn red when it lifts, with parity held apart (SSC.D76).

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
  - **AMENDED by finding SSC.F196:** nan_source_offset_is_stored_nan is a stage row on an internal value, which SSC.D258
    leaves unchanged, and was wrongly called a pin. The row that pins the public NaN is
    pipeline.public_doubles_of_a_graph. A valid input does reach a NaN magnitude.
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
  - **AMENDED by finding SSC.F196:** vertex_checks_outline_nan_x_middle is one of 19 such rows, each expecting a success
    that holds NaN or infinity.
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
  - **AMENDED by finding SSC.F183:** "The same porch axis-aligned is solved correctly" was measured on a different
    shape, with the porch centred. The true same porch on the axes is also right when exact, and wrong and silent once
    its two collinear walls step by 1.05e-5. So the defect needs no turn and no rounding, and the counts of nodes
    outside the shape understate it greatly.
  - **AMENDED by finding SSC.F184:** On the axes the wrong and silent band is a step of 1e-8 to 2e-8 in unit space, and
    not every step from 1.05e-5 as the last amendment implies.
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
- **F181. the holed guard's arc-crossing test alone catches the porch failure of SSC.F176 on a single loop, and flags
  none of the 782 green soundness cases.** (the lead, on a scratch bundle of upstream's source at 6ae0121 with the holed
  guard forced on for single loops, Node 22.24, 2026-12-26)
  - It flags both silent exhibits. Over 4,000 seeded porches, turned and rounded to three decimals, 117 had a node
    outside the shape, 25 of them with no diagnostic. It flagged all 25 and no other silent result. Over 4,000 on the
    axes it flagged none.
  - It changes one committed case, a known red that is already flagged. It catches none of the 21 silent known reds, so
    it is no test of correctness.
  - The whole guard catches 9 of those 21 and also flags 19 of the 782 green cases, by its topology and equal-time
    rules. Whether those 19 are false alarms or hidden defects is unknown.
  - This library was not run with the guard on. Its C++ port is merged and runs on holed solves alone. A node-by-node
    comparison with the turned axis-aligned answer was tried, found unreliable on these near-degenerate shapes, and no
    figure here rests on it.
  - **AMENDED by finding SSC.F183:** The crossing test sees only the outside-the-shape symptom. It, and the whole guard,
    miss the commoner wrong skeletons whose nodes stay inside, so it is no safety net for this defect and the lead's
    recommendation of it was unsound. The node-by-node comparison set aside here as unreliable was reporting that
    defect: read for missing nodes alone, its nine-decimal control holds.
  - **AMENDED by finding SSC.F184:** The node comparison was rightly set aside: it knew one of two correct readings. The
    guard still misses most silent failures, which are 556 of 4,000 by the exact reference with 24 escaped, so its
    withdrawal stands.
  - **AMENDED by finding SSC.F186:** The rate of silent failures is 186 proved of 4,000. The guard's crossing rule sees
    24 of them, so its withdrawal stands.
- **F182. the user traces the porch failure (SSC.F176) to two distinct bugs at step 3, and the test and fix must answer
  at least both.** (the user's step-through of the porch in the TypeScript web app, 2026-12-26; a theory, not yet
  checked by the lead)
  - Steps 1 and 2 are correct and close the porch: n3 and n4 collide along e11 and e12, then e10, e13 and e16 collide,
    and e1 and e5 are parents of the edge born there.
  - Step 3 is wrong: e8, e14 and e15 collide at the centre, where it should have been the last step.
  - The first bug, the principal cause: the collision between the edge born at step 2 and the bisector from n1 (parents
    e0, e1) was rejected or skipped.
  - The second, downstream, which let the wrong result propagate as complete: the edge born at step 3 points back along
    e15, into a part of the polygon that has fully collapsed, as n6, n7 and n0 have all arrived at n10.
  - **AMENDED by finding SSC.F183:** Confirmed at every step and id, with both causes located and a third hole found
    below them.
- **F183. the user's two-bug account of the porch (SSC.F182) is confirmed at every step and id, and both causes are
  located.** (the lead, testing SSC.F182 on an instrumented scratch copy of upstream's source at 6ae0121 and on this
  library's linux_gcc build at e34e6f7, 2026-12-26)
  - The first bug: e9 and e17 are priced at their true event, t = 250, and discarded as `phantomDivergentOffset` by
    `collideInteriorEdges`. e9 reads its time from wall e1 and e17 from wall e5, collinear to within the rounding: the
    two readings differ by 9.6e-7 in unit space, above the held window of 1e-8 and inside the perceptual floor of 1e-6.
  - The second bug: from t = 250 the live segment of wall e1 has negative length, -100 at t = 350, and nothing asks. The
    layer at 350 resolves, and `addBisectionEdge` takes e18's direction from its parents alone, so it is the edge the
    skipped event owed, born at the wrong node and pointing back along e15.
  - A third hole lets it finish: the terminal triangle over walls 0, 1 and 5 has a determinant of 4.8e-8, above a guard
    that tests only division, and is accepted at 29 times the `maxOffset` of its three edges and 20,339 caller units off
    e17's ray. The generic collision path tests that bound and the triangle's does not.
  - Neither turning nor rounding is needed. With the same porch on the axes, a step between the two collinear walls of
    1e-5 is right and of 1.05e-5 loses the node at 250: the window, 1e-8 in unit space. This library returns the steps
    1.2e-5 and 1e-4 as `solved, complete` with no diagnostic, visibly wrong, every node inside, and no guard rule fires.
  - It is common on such input: of 4,000 seeded porches turned and kept to three decimals, 2,692 silently lack a node of
    the true skeleton, against 85 of the same porches kept to nine decimals, the comparison's control.
  - Two one-line cures were tried and neither is the fix. The pair test at the floor cures both exhibits and takes that
    family from 116 with a node outside to 141. The triangle bounded by `maxOffset` takes the silent ones of those from
    24 to 1, leaves the first bug, and would fire on 7 of the 782 green cases.
  - **AMENDED by finding SSC.F184:** Two bullets are wrong, as they took the collinear reading for the only correct one.
    The step of 1e-4 is exactly right and not "visibly wrong": only steps from 1e-8 to 2e-8 in unit space are wrong by
    both readings. The 2,692 of 4,000 are mostly correct exact skeletons: 556 are silent and right by neither. The
    causes stand, the first bug being a loss under the collinear reading.
  - **AMENDED by finding SSC.F186:** Both earlier rates, 2,692 and 556, are false: 186 of the 4,000 are proved silent
    failures.
- **F184. the porch fails because the solver calls the two walls one at 1e-6 and two at 1e-8, and "correct" has two
  readings there, which the lead's last account missed.** (the lead, on the user's questions: upstream's history and
  source at 6ae0121 in scratch, with an exact 100-digit wavefront reference that agrees with the solver on 800 of 800
  generic stars, 2026-12-26)
  - The two readings: walls collinear within the floor give the node at depth 250 that the user traced. Exact arithmetic
    gives a ridge that leaves for a node at depth 150, on one side or the other by the sign of the step, however small,
    as a straight skeleton is discontinuous there. The user's porch read exactly is nodes at 50, 50, 150 and 350.
  - The contradiction: step 2 merges two events 9.6e-7 apart as one point at the perceptual floor of 1e-6, so e17 is
    born off the locus of its two walls. The solver records that, as budgets of 9.6e-7 and 2.3e-6 on the two readings.
    The phantom test then asks for agreement to 1e-8 and reads no budget.
  - The axis-aligned band is 1e-8 to 2e-8 in unit space, right by neither reading and silent. Below it the collinear
    reading is returned and above it the exact one. It is the band of ISSUE-window-box-gap-band.md (SSC.F167), here with
    no signal at all.
  - Of 4,000 turned porches at three decimals, 3,135 are right by one reading or the other and 556 are silent and right
    by neither, 24 of those with a node outside.
  - The threshold's history: 1e-8 is `FLOATING_POINT_EPSILON` of 2026-02-18, spent on the phantom test by 2026-02-24,
    never derived, and renamed and held on 2026-09-24 after three replacements measured worse.
  - The variants, as silent and right by neither of 4,000, then green cases of 782 whose topology changes, solves lost,
    new flags: as upstream 556; pair test at 1e-10 568 (50, 1, 20); at 0 74 (591, 348, 109); at 1e-6 305 (25, 0, 0),
    with the silent escapes up from 24 to 37; all seven windows at 1e-6 167 (225, 0, 40); the pair's own budgets, capped
    at the floor 437 (48, 0, 0); the shared wall 420 (15, 0, 0); merging at 1e-8 459 (123, 2, 0); the whole floor at
    1e-8 30 (221, 10, 31).
  - The user's shared wall cures the porch, and does it by making the test unable to fail: both readings are then one
    point against one line, 0 apart here, and it accepts 378 of the 466 neighbour pairs the test rejects on green cases.
  - So no single threshold is the fix. A fix holds one reading through the merge, the birth, the pair test and the
    terminal solve. Which reading is the user's to rule.
  - **AMENDED by finding SSC.F186:** 556 is wrong: 186 are proved and 371 are valid skeletons of inputs within rounding.
    The variants' failure counts are replaced, and with them the shared wall and the recorded budgets are much better
    than said and the seven windows at 1e-6 much worse. The history, the contradiction of 1e-6 and 1e-8, and the band
    stand.
- **F185. the containment test is absent and would pass on every complete case of today's corpus, and the collinear
  reading changes results that are exactly right today while covering half of the silent failures measured.** (the lead,
  measured for SSC.D603 and SSC.D604 on upstream's committed records, the exact reference of SSC.F184 and this library's
  test binaries at e34e6f7, 2026-12-26)
  - No test asks whether a node is inside its polygon. By exact rationals over the committed records, 0 of the 1,157
    complete results hold a node outside, known reds included. The one that does is
    `sweep_holed_holed_holed_e_two_holes_jitter1x_s3`, already incomplete.
  - Containment sees 24 of the 556 silent failures of SSC.F184's family. The sweep, and checks beyond containment, are
    what would have found this bug.
  - Under SSC.D603, of the 4,000 porches 1,765 have their two walls within the floor of one line. 336 of those return
    the collinear reading today and 1,043 return the exact one, silently and correctly by exact arithmetic: these become
    changes of output from upstream, of the kind SSC.D602 calls ambiguous.
  - Of the 556 silent failures, 270 are within the floor and 286 beyond it, where the collinear reading says nothing.
    The backstop of SSC.D603, that a result right by neither is never complete, and a cure beyond the floor are needed
    for those.
  - Cost, with file reading and today's soundness checks included: about 0.67 ms a case over the 78 roster rows on
    linux_gcc and about 41 ms sanitised, one thread each on a host of 16 cores. The new validations and the scaling over
    threads are unmeasured.
  - **AMENDED by finding SSC.F186:** Containment sees 24 of 186, not of 556. Within the floor are 97 of the proved
    failures and beyond it 89. 1,217 valid results change under the collinear reading, not 1,043. The corpus's
    containment figures and the timings stand.
- **F186. 186 of the 4,000 turned porches are proved silent failures, and 371 of the 556 that the lead had called
  failures are valid skeletons.** (the lead, on the user's question "how do you know they're failures, if they're
  'silent'?": witnesses from the input's walls, and a search for nearby inputs, over SSC.F184's family, 2026-12-26)
  - A failure is proved from the input and the returned graph alone: a node outside, two arcs crossing, an arc's end at
    two times from its two walls, or an arc between two walls of one direction that is not square to them, each by over
    1e-3 of the side. Controls convicted: 0 of 4,000 exact axis porches, 0 of 800 stars, 0 of 782 green corpus cases, 0
    of the 2,569 judged exact.
  - A skeleton is shown valid by construction, as to its nodes: it is the exact skeleton of an input at most 0.0007 from
    the given one, within the three decimals' rounding. The 371 are so shown and none of them is convicted. The other
    185 of the 556 are convicted, and one more that was judged right.
  - The lead's error: it had two references and called whatever matched neither a failure. Near collinear walls there
    are more than two right answers, and "silent" says only what the solver reported.
  - The stored direction of a bisector is no witness: a rule that trusted it convicted a skeleton that is right by eye.
  - The user's porch and the band of 1e-8 to 2e-8 are proved failures. Containment sees 24 of the 186. Equal time at the
    nodes sees none: only the direction rule sees the rest.
  - Corrected variants, as proved silent failures of 4,000: as upstream 186; pair test at 1e-10 179; at 1e-6 113; all
    seven windows at 1e-6 163; the shared wall 50; the recorded budgets 48; merging at 1e-8 25; the whole floor at 1e-8
    24; the pair test at 0, 3 with 1,060 incomplete. The costs to green cases in SSC.F184 stand.
  - Corrected reach of SSC.D603: 97 of the 186 are within the floor and 89 beyond. Within it, 1,217 valid silent results
    would change, not 1,043.
  - Not a bound: a failure these four rules cannot see is uncounted, the family is one shape, and the audits' rates
    (SSC.F176, SSC.F177) are not re-judged.
- **F187. the waists the 4-roundoff bar refuses are right and not merely clean, and the bar's one merit, an answer that
  holds under rotation, holds only for doubles at the origin.** (the lead, re-judging SSC.F171's evidence by SSC.F186's
  standard before question 2: upstream's source at 6ae0121, the exact reference and turned, translated and rounded
  views, 2026-12-26)
  - Waists, 301 a gap: at 2, 3 and 4 roundoffs 301 are shown right, as to their nodes off the boundary, and none is
    proved wrong. At 1, 288 are right and silent and 9 are proved wrong, flagged and still complete. At half, 122 and
    67, with 101 saying they failed. At zero all 301 say they failed. From 2 roundoffs to past the floor every one
    measured is right.
  - Slits narrower than and about the floor: 500 of 500 shown right, so SSC.F174 stands.
  - Notch tips meant to touch, 300 shapes in 13 turned views: none of 3,900 is proved a silent failure, and 202 silent
    ones are neither proved wrong nor shown right.
  - The answer changes with rotation, of 300 shapes: at exactly zero 300, at 4 roundoffs 0, for doubles at the origin.
    Translated by 1e3 the 4-roundoff bar changes on 294, by 1e6 on 299, in float32 on 299 and at three decimals on 300.
    The floor as a bar changes on 0, 0, 87 and 300 for those four.
  - So a bar buys no stability on real input, which was the reason door 45 and 46 gave for 4.
- **F188. every narrowed feature measured that is open but thinner than the floor is solved rightly upstream, and the
  reading "no area" refuses all of them.** (the lead, before §5 item 2's second part: upstream's source at 6ae0121,
  session 14's script of the check, and every valid reading of SSC.F186's standard, 2026-12-26)
  - Four families of 1,100, from 1 roundoff to 9e-7 wide in unit space: a pointed slit, a flat slot, a flat porch and a
    pointed spike. All 4,400 are shown right as to their nodes by one valid reading, none is proved wrong, and the check
    as written refuses all 4,400.
  - A valid reading is needed for each: the input itself, a flat end narrower than the floor as the point that
    canonicalisation makes it, or the host as one collinear wall (SSC.D603). Exact arithmetic alone would have called
    three of the four families unknown.
  - The cliff is canonicalisation's: a flat slot 2e-6 wide keeps the skeleton of a slot, and at 9e-7 it is a pointed
    slit, whose skeleton cuts the shape through to the far wall at depth 0. Both are right for their reading.
  - At zero width none is proved wrong and most are unknown: 335 of 400 match no reading tried.
  - 1,104 of the 4,400 right results carry a blocking-candidate flag, a causality violation or its like, the narrowest
    of them: making such a flag blocking (§5 item 1) would refuse right skeletons.
  - **AMENDED by finding SSC.F189:** The cut to the far wall is a property of every inward point, at a depth that tends
    to 0 with its width and is never 0. The cliff is the flat slot's alone, and its 1,100 are right only if an end under
    the floor may become a point: 3,300 of the 4,400 are right without that charity.
- **F189. only an inward point sends an arc to the far wall, and it does so at every width: the one cliff at the floor
  is the flat slot whose end canonicalisation turns into a point.** (the lead, on the user's challenge to SSC.F188's
  cliff: visible spikes, slits and slots at five widths, in this library, upstream at 6ae0121, the exact reference and
  by hand, 2026-12-26)
  - A spike pointing out does what the user saw: one extra bisector from its base down to the host's diagonal, (300,500)
    on the 800 square, at every width and with no cliff. A flat porch is the same.
  - A slit pointing in has a reflex tip that moves at 1 over the sine of half its angle, so it meets the far wall's
    front at depth 70.6, 16.1, 1.66 and 0.0017 at widths 100, 20, 2 and 0.002. Depth 0 is the limit alone, and nothing
    jumps at the floor.
  - A flat slot keeps the ring round its end at every width down to the floor. At 0.001 on that square, 9.8e-7 in unit
    space, canonicalisation drops an end vertex and reports only `vertices-canonicalised`: the node at depth 250 below
    the slot is replaced by one at depth 0.001.
  - So SSC.F188's 1,100 flat slots are right only by the reading that its end is a point, which by the input as given is
    a different skeleton. The other 3,300 need no such charity.
  - The exact reference cannot judge exactly collinear walls, which it reads as a step of 1e-40: it differs from the
    correct skeleton on every outward spike here.
- **F190. decision 51's claim that a crossing read within the floor is always a real crossing is false: one open outline
  of 20,000 is refused as `ambivalent_winding_order`.** (the lead, testing the check's last rule that reads within the
  floor after SSC.D607: 20,000 seeded outlines that are open by exact rationals, session 14's script of the check,
  2026-12-26)
  - (18.5939739896126,-13.64546727801352) (16.01632657087287,-19.335603617347616)
    (18.52698611419409,-13.793340214836446) (16.985771160381073,-17.195516485074076)
    (0.5162075226883499,22.602140849323284) (2.440426601475937,19.60324911176652) (35.894713334736984,6.835803615418745)
    has no two walls that touch or cross, prepared or not, and its branches read as alternating at 5.9e-7.
  - The other refusals left by SSC.D606 and SSC.D607: one outline that the 4-roundoff bar refused, and 18 whose gap
    preparation itself closes, of which 17 fail upstream and say so. Where "zero" is computed thus decides a few cases:
    it is owed before approval.
  - For the approval, a candidate the lead has not decided: one exact predicate, do the two edges share a point, says
    touching, past and crossing at once, and could replace decisions 47 to 49's sector test and 51's reading. The sector
    test cannot say "open" for a slit, whose gap is outside.
- **F191. splitting at the contact holds on every pinch measured, and only an explicit repair reaches most tips that
  were meant to touch.** (the lead, re-judging SSC.F163 by SSC.F186's standard before §5 item 2's third part: upstream's
  source at 6ae0121 and the exact reference, 2026-12-26)
  - Cut at the contact, both pieces are shown right and silent, as to their nodes, on 301 of 301 exact waists and on
    3,900 of 3,900 turned notch tips, whether exact, short or past. The wholes say they failed on all 301 and on 2,264
    of the 3,900.
  - Where the whole is shown right, the two pieces' nodes together are the whole's on 1,546 of 1,546, open waists at 2
    roundoffs included. Joining the graphs is still untried.
  - Of the 3,900 tips meant to touch, 658 are exactly on the wall, 1,798 short and 1,444 past. A cure inside the solve
    at exact contact reaches the 658. The 1,444 cross by a hair and need a tolerance to repair, which scope 66 gives to
    the caller's explicit sanitiser.
  - A red test that says "sanitise, then solve" cannot be written before node 13 declares the sanitiser, so the lead's
    earlier recommendation of one was unworkable.
  - Scope 65 keeps a sanitised region's parts a floor apart, stricter than what the solve accepts since SSC.D606 and
    SSC.D607. That stays true and is node 13's to restate.
- **F192. the design fits "solves, or explains why it won't, as lightly as possible", and the API falls short of it in
  three places.** (the lead, checking the user's release message of SSC.D608 against this library's headers, sources and
  binary at e34e6f7, 2026-12-26)
  - The lightness holds: a crossed loop is refused in 0.008 s at 400 vertices and 0.84 s at 8,000, reading and drawing
    included, where solving 400 took 37 s (SSC.F178).
  - A refusal says why and not where: `input_refusal` has a place for an index, and `self_intersecting` and
    `outline_touches_itself` fill in the loop alone, though `find_first_crossing` returns the two edges and they are
    dropped. A caller who sanitises in their own way needs the place.
  - There are four outcomes and not two: solved, refused, attempted and failed (`complete` false), and today a fourth
    that says solved and is wrong (SSC.F186). 2,264 of SSC.F191's 3,900 tips fail once attempted, and their `detail`
    names the solver's internals, as no contract.
  - Never `complete` on a proved error, SSC.D603's backstop, pulls against lightness if every result is checked, which
    SSC.D604 says a user does not pay for. Guards where the causes of SSC.F183 occur would keep both.
- **F193. the check as amended today does not deliver the user's rulings: its sector test, which the lead kept in
  decision 47, refuses 882 outlines for contacts that are open and solves 172 that touch or are past.** (the lead,
  running the check before asking §5 item 2's fourth part: session 14's script with SSC.D606 and SSC.D607 applied,
  against one exact predicate by integer arithmetic, over 39,523 outlines of this session's and session 14's families,
  2026-12-26)
  - The cause: decisions 47 to 49 decide the side from a computed foot and direction, whose rounding is as large as the
    gaps SSC.D606 now asks about, and decision 51 reads crossings within the floor.
  - One question in their place, do the pair's two edges share a point, in exact arithmetic on the prepared ring,
    refuses 0 open outlines and agrees on the other 38,469, the spec's five examples included. It removes the sector
    test, the reading "short" and decision 51's claim.
  - What changes is sound: of the 882 now attempted none is proved wrong, 369 are shown right and 400 say they failed.
    Of the 172 now refused none is silent and right, and 136 would have failed.
  - Where zero is computed: preparation closes the gap of 448 refused outlines, of which 388 would fail if attempted,
    and opens 401 that touched in the caller's numbers, of which 129 are shown right and none is proved wrong. Asking on
    the prepared ring judges what is solved.
  - The walk is still about cubic where many contacts share a point: 4 ms at 52 vertices, 117 at 196 and 823 at 400 in
    the script. The spec owes a quadratic bound.
  - In C++ it needs an exact orientation sign from the standard error-free transforms. Not built and not measured.
- **F194. the rewritten check does what SSC.D606 to SSC.D608 and SSC.D610 ruled on all 39,523 outlines, needs no floor
  to find a contact, and can be quadratic.** (the lead, running the self-contact check's rewritten rule end to end
  before putting its text to the user: a script on upstream's preparation at 6ae0121, 2026-12-26)
  - A contact as "two edges share a point", with no floor filter, gives the same kind as SSC.F193's question on 39,523
    of 39,523, refuses no open ring for contact, and changes no kind under six exact views.
  - Of 35,149 attempted, none is proved a silent failure, 1,230 say they failed and 186 are proved wrong with a flag and
    still complete (SSC.D609).
  - A limit of 4 contacts a vertex was reached by no family: the most on an attempted outline was 0.64. It brings a star
    of rings at 196 vertices from 134 ms to 23, and 400 takes 49.
  - An exact sign in doubles alone is feasible: right on 2,000,000 signs down to 2^-440 by the plain error-free sum, and
    wrong near subnormals, which the spec's vectors must reach.
  - Not built: no C++ ran, the map from a prepared edge to the caller's was read and not run, and holed inputs keep the
    floor (decision 28).
- **F195. the quadratic pair scan is cheap beside a solve and suits a kernel, and the limit of SSC.D611's N2 bounds
  other work, which does not.** (the lead, on SSC.D611's vectorisation remark: refusals timed on this library's
  linux_gcc binary at e34e6f7, five runs each, an early crossing subtracted from a late one, 2026-12-26)
  - One crossing scan over all pairs takes about 2.3 ms at 400 vertices, 56 ms at 2,000 and 0.81 s at 8,000, about 25 ns
    a pair, where a solve at 400 took 37 s with stepping and drawing (SSC.F178).
  - The scan is the same test on every pair. A kernel could decide the certain pairs by an error bound and leave the
    rest to the scalar exact test, so that no lane count changes a bit (performance 56 and 73).
  - What the limit bounds is the reading of contacts, each a walk of the ring with branches: cubic without it, and
    little helped by lanes.
  - The exact test's cost in C++, and a culling of pairs by bounding box as the plain alternative to a kernel, are
    unmeasured: node 18's to price.
- **F196. 26 green rows pin a defect under SSC.D612, and a valid input reaches a public NaN and an infinite position
  from a complete solve.** (run by the lead on upstream's source at 6ae0121 and on linux_gcc of e34e6f7, 2026-12-26)
  - 19 rows skeleton.boundary.for_solve.vertex_checks_* expect a success that holds NaN or infinity, five pair rows
    expect the phantom in-edge, geometry.measures.boundary_scale.empty_span_is_infinite expects infinity, and
    solve_stages.pipeline.public_doubles_of_a_graph expects the last public pass to keep a NaN max_offset. The
    expectation of each was read. This is the count that was found by search and reading, and is no proof that no other
    exists.
  - The porch of SSC.F176 times 2^1010 is solved, complete with three causality magnitudes of NaN on both builds.
    Upstream's node 11 is at (-inf, +inf). The C++ drawing says "not drawn 3", and its coordinate was not printed.
  - 36,830 upstream solves of 5,808 single loops (the corpus, and samples of this session's probe shapes) at 18 scales,
    the samples thinned off scale 1: 361 infinite magnitudes, 3 NaN magnitudes, 2 infinite coordinates, no non-finite
    basis or length, and no NaN max_offset. Degenerate extents were excluded. This is a search and no proof of absence.
  - The phantom in-edge reached none of the 5,802 graphs returned at scale 1, although 4,263 snaps ran and the pair went
    on past a snap to its collision branch 963 times. Holed input was not searched. Its five rows are wrong on their own
    expected values: a node lists an in-edge whose target is another node.
