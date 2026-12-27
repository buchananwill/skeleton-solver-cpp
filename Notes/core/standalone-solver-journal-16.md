---
title: "Standalone Solver: Session 16 Journal"
type: workflow
area: core
status: active
date: 2026-12-27
record_of: [standalone-solver-vision.md, standalone-solver-roadmap.md, standalone-solver-scope-decisions.md]
---

# Standalone Solver: Session 16 Journal

**This is the head of the thread**, continuing [session 15](standalone-solver-journal-15.md). Decisions continue at 630
and findings at F200, cited project-wide as SSC.D630 and SSC.F200.

## Reading order for a fresh context

1. §2, §4 and §5 below, then §3 for the operational manual.
2. Earlier decisions and findings only where this journal cites them, each with `journal.py show <id>`. **Do not read
   any journal end to end**, this one included.

## 1. The arc's charter

Convert the UE C++ straight-skeleton package into a standalone, MIT-licensed C++20 library with a host-free demo (SSC.D1
to SSC.D4). The vision is standalone-solver-vision.md, the scope is standalone-solver-scope-decisions.md and the route
is standalone-solver-roadmap.md, all beside this journal.

## 2. State as at bootstrap

As found on 2026-12-27 at the opening of session 16. Code is unfrozen (SSC.D630).
- **Branch:** `docs/session-15-consolidation` at 98c67e8, cut from e34e6f7, Notes alone; this journal is written on it.
  `feature/standalone-solver` is unmoved at e34e6f7. The last fetch of origin still shows the arc branch 168 commits
  ahead, so the user's push of SSC.D597 is not seen from here; this workspace cannot fetch to check.
- **No tracked file outside `Notes/` differs between e34e6f7 and 98c67e8**, checked by `git diff --stat`. So session
  15's Linux figures at e34e6f7 still vouch for the code, and they are inherited, not re-run: `check` 0 findings;
  `verify all` PASS, six presets at 12,140 passed and exactly the manifest's 59 known reds by name; parity 849 equal and
  1 excused of 850, 357 awaiting; pictures, `viewer check`, `tooling` (826, 92 skipped) and `agent-check` PASS. Records
  in `Saved/evidence/session-15/verify/`.
- **Not run:** `gate`, Windows, ARM64, `oracle check`, any Opus audit (SSC.F180).
- **Green does not mean right:** the defects of SSC.F173, SSC.F176, SSC.F177, SSC.F183, SSC.F184, SSC.F186 and SSC.F196
  stand, and 26 green rows are ruled wrong (SSC.D612).
- **Open worktrees** under `Saved/worktrees/`: contact-door-spec, node8-h9, node8-h10, node8-h11, node8-wave2,
  audit-s14-fix-solver, audit-s14-fix-tooling, spent and awaiting retirement after their `Saved/` is copied out
  (SSC.D265).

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
- **Closing a node:** a Linux `verify all` on its final commit, with `gate` and Opus for main (SSC.D616, SSC.D617).
  CLAUDE.md and arc-lead say otherwise until §5's guidance is applied.

## 4. Next work

Rewritten at the close of session 16, 2026-12-27, with every delegate wound down (SSC.D707). Session 17 opens with
`journal.py open`, measures §2, and takes the units below. Each names its branch and worktree; reports are under
`Saved/Reviews/<branch-slug>/` and working notes under each worktree's `Saved/`. A delegate with no report may still be
running a long operation: check its processes before handing its unit on (SSC.F210).
1. **Node 10's stack** (SSC.D699): review G0 (`feature/node10-g0` at e307f9c, SSC.D712) with both reviewers; then stack
   G4 8569a2b, G6 b74511b, G7 41708e4 and G8 4d24689 on it in that order, with one integration unit for what review
   deferred (G7 adopts `make_same_value_zero_key`, SSC.D693; G8 adopts G6's `measure_direction` and target read,
   SSC.D694; the units doc drops G7's two unreachable rows, SSC.D691, and reconciles the raise wording G6 and G8 both
   corrected). Then `check` and `verify all`, and merge.
2. **The porch correction** (SSC.D601, SSC.D602), next on the frontier: by the collinear reading (SSC.D603, its cost in
   SSC.F186), the corpus's containment test (SSC.D604), failing tests per cause of SSC.F183, a spec of the correction
   for the user, the fix as DIFF-75 with excusals named case by case, and the write-up for upstream with SSC.F202's
   comment.
3. **Node 10's rest:** G5 and G10, then G11 to G13 once the porch's excusals are known (SSC.D683).
4. **The self-contact check's unit** (SSC.D611), before node 12 for its own worth (SSC.D706).
5. **The accepted extent, 2^-256 to 2^256** (SSC.D613), with §5's weight item.
6. **Node 12, the parity milestone:** nodes 1 to 10 (SSC.D706); its spec disposes of the register candidates.
7. **Yielding tracks, building only between the frontier's sweeps:**
  - Godot: review N1 (`feature/node16-godot-core` at ce6933b, SSC.D709), its revision adding `non_finite_vertex`'s
    input; then N2 (godot-cpp's lock line, landed between sweeps, `verify all`), N3, N4 (SSC.D703).
  - Bevy: criterion 70 to the user first (SSC.D713); then review B1 (`feature/node19-bevy-core` at 7d08700); then B2
    (`dev.py bevy`, the Rust manifest rows and the judging change, SSC.D705, the switch error flag, SSC.D711) and B3
    (the oracle package and blank project) (SSC.D702).
8. **After node 12:** node 14, then node 13 (SSC.D652); node 11 after node 14, on its own invariants (SSC.D706,
   SSC.D708); node 15 from the user's low-pass design (SSC.D645); node 18 (SSC.D624).
9. **Before any merge to main:** the Windows `gate`, Opus over every commit since 81670de (SSC.D616, SSC.D655), and the
   user's agreement. Nodes 16 and 19 are verified on the user's Windows host at node 17 (SSC.D676).

## 5. Open items

Rewritten whole at the close of session 15, after the user's answers (SSC.D613 to SSC.D629). A label such as "was B11"
is the group and number the item had at commit cbf72a0, which is how the user's answers cite it. Closed and not repeated
here: A2, A3, A4, B8, B9, C16, C17, C19 and C20, and the ruled parts of the others. Where the user's answer did not
close an item, their text is copied under it. Items 1 to 12 hold what is still open, each saying what was ruled beside
it.

**A. For the user, before or early in the code work**

1. **What is left of A1, not answered.** Is a causality violation still "informational" in the demo, and does it become
   blocking after parity? Recommend no to both: blocking would refuse right skeletons (SSC.F188), and what blocks is a
   proved error (SSC.F186). The collinear reading of SSC.D603 is confirmed in the correction's spec, which the user
   approves. The weighted defect's rate (the audit: 90 of 7,823 stars) goes in its note.
2. **The audit's trigger at a node's completion (was A5).** The user's text: "A5: C: or earlier as my schedule allows
   (can't promise anything though)." That waived the three-unit trigger until main (SSC.D616). The arc-lead skill also
   triggers Opus when a node completes, which would hold node 8's close. Recommend that it waits until main too.
3. **Node 1's own exit (was A6).** The user's text: "A6: B, same reason as A5." A Linux sweep now closes a node
   (SSC.D617), and node 1's roadmap exit is itself a gate from a fresh clone. Recommend node 1 completes with the gate
   before main, and blocks nothing until then.
4. **The rider on node 8's 43rd cell (was A7).** The user's text: "A7: a". Option (a) is applied (SSC.D618). Not
   answered: node 8's two promised notes and its literal-input reds need not wait for the export (recommend so), and
   whether retirement 22's "no input on record" for the holed guard's blind spot is corrected to cite this cell
   (recommend so, once H13 shows it).

**B. Before the node named starts**

5. **Nodes 16 and 19: the user's intent (was B10).** The user's text: "B10: REC", applied as SSC.D621. Still needed
   before their specs: engine and Rust versions, platforms, names, where each is published and whether Godot carries
   Parcels.
6. **Node 12, the parity milestone.** Eleven register candidates and DIFF-11 expire with no node to rule them: recommend
   node 12's spec disposes of each. CAP-19's waiver ends at node 12 though node 17 needs every capability: recommend
   extend it through the release. CAP-04 is marked delivered and is partly private: recommend add node 13. DIFF-20 and
   21 say "as upstream" for what the library does not have: recommend "not offered, held". Scope 21's list omits four
   deviations: recommend the register is the list and each new or wider deviation is the user's. Nothing holds a
   known-wrong case's bits after parity: recommend goldens that are no tests. The milestone's evidence and host need the
   user's word.
  - The item was B11, and the user's text is: "B11: 'Nothing holds a known-wrong case's bits after parity: recommend
    goldens that are no tests.' what does this mean?"
  - The answer: a golden is a saved output that a run is compared with bit for bit. A known defect's test asserts the
    correct result, so it is red whatever wrong answer comes back. Today the parity check is what notices when that
    wrong answer changes. From node 12 parity is a report and gates nothing (scope 50), so a change could make a wrong
    answer worse and the test would be just as red.
  - "Goldens that are no tests" saves those known-wrong outputs and compares them in a check of its own, as parity is
    kept today: it says "this changed, review it", it never says "this is correct", and it never counts as a passing
    test (SSC.D76).
7. **Node 15, parcel patents (was B12): the search, and how far the exit hatch reaches.** The user's text: "B12: can
   attempt (a) outside this workspace, but otherwise (c) would be the exit hatch. From memory, the parcels were derived
   from a published white-paper's ideas. Not sure how that affects "patent risk"." Ruled as SSC.D622.
  - The answer: publication does not remove patent risk. A paper licenses no patent on its method, and is prior art
    against later filings alone. The search starts from Vanegas et al., Procedural Generation of Parcels in Urban
    Modeling (Eurographics 2012), its authors and their institutions, around and before that date (SSC.F199). This is no
    legal advice.
  - New, and the user's to weigh: upstream calls strip decomposition step one of that method, and node 10 ports it.
    Removing Parcels alone may not be the whole exit, so the search should cover strips. The licence and source of log,
    sin and cos are checked with it.
8. **Nodes 13, 14 and 17: intent and order (was B13).** The user's text: "B13: this has several questions. 'whether
   canonicalisation may turn a flat slot's end under the floor into a point' - should be a no, because the
   investigations this session showed that cause non-trivial distortion to the topology. Agree? Propose mechanism to
   guard? The rest of it doesn't need an answer today."
  - Agreed, and the no is recorded (SSC.D623). The proposed guard (SSC.F198): canonicalisation keeps a vertex where it
    and a neighbour are both reflex and their turns together exceed 45 degrees, since removing it would merge two inward
    corners into a sharper one. As tried, it restores the flat and bevelled slot and leaves the porch and
    collinear-noise shapes unchanged. It changes 77 of 850 corpus cases, unjudged, so it needs a spec that settles the
    bar, finer rounded ends, and whether it lands before parity as a registered deviation.
  - Node 13, still open: the composed sanitise-and-solve call (SSC.D608), the fill rule's default, and the shape of the
    opt-in two-lobe policy.
  - Node 14, still open: the ten questions of sweep-suite-decisions.md §5, the fuzz budget among them (SSC.D604), which
    reds must be cured, and that it waits on 13 and fuzzes Parcels.
  - Node 17, still open: where it publishes, what "solved" means for Geometry, trees and Parcels under the versioning
    promise, and a pre-release constant, as `version.h`'s numbers alone read 0.1.0-dev as 0.1.0. Recommend each is asked
    before its spec writer starts.
9. **Node 18.** The self-contact check's pair scan is a candidate kernel, to price beside culling by bounding box and
   beside the solve it precedes (SSC.D611, SSC.F195). Its harness predates Linux: recommend build and bound here, and
   cite figures from Windows. The boundary "may be timed now" though the self-contact check will change it: recommend
   after the check. `docs/benchmark-spec` holds kernel definitions and query settings that the approved specs lost:
   recommend amend them in, then retire the branch.
  - The item was B14, and the user's text is: "B14: Take no action before node 12 exits." Nothing above is done or asked
    again until then (SSC.D624).

**C. Blocking nothing yet**

10. **Work the user ordered that fell out of the handovers** (SSC.F179). Recommended for each: the long-solve warning
    goes to the UI clean-up session, on node 18's table; that session returns to next work after node 8; the roster
    sweep runs as a read-only listing, which the freeze allows; provisional solve timing parks until H15; the lint cache
    is the user's to schedule or withdraw; serial presets are accepted until someone measures. The item was C15 and was
    not answered. What it puts on node 18's table now waits on node 12 (SSC.D624).
11. **The vision's pillars, drafted for the user's word (was C18).** The user's text: "C18: REC" (SSC.D627). Proposed,
    the tagline first and the rest under "Where this should arrive":
  - "A Straight Skeleton solver that holds the universe measured in Planck-lengths."
  - "**It is robust enough for real-time use.** It serves games and architectural drafting, over every size such work
    can have, and states the range it accepts."
  - "**It solves, or says why it won't, as lightly as possible.** A caller may accept a refusal, adopt the sanitiser
    offered beside the solve, or clean the input their own way."
  - "**It balances three pillars: performance, maintainability and reliability.** Reliability includes determinism: the
    same version, input and options give the same bits on every supported platform."
  - The tagline is a claim about range, which is true once SSC.D613 is built. It is none about resolution, which stays
    relative to a shape's size. Whether README carries it too is the user's word.
12. **Guidance that this session's rulings make stale, drafted and not yet approved.** Recommend each is applied with
    the approved wording of C19.
  - CLAUDE.md's `gate` row, for "a node is verified as a body by it, and": "a node closes on a Linux `verify all`
    (SSC.D617), and `gate` guards `main` alone:"
  - arc-lead's Opus triggers, for "when three work units have completed since the last audit": waived until main for
    this arc (SSC.D616), and item 2's answer for a node's completion.
  - standing-cpp-team's tier text of verification 14 takes SSC.D617's wording.

**For the user to do, with no decision in it**

13. **Push from this session's bundle** (SSC.D597). It carries the arc and this session's notes. The side-branch backup
    beside it holds `feature/bevy-spike` (node 19's start), `feature/viewer-spike` and `docs/benchmark-spec`, and need
    not be pushed.
14. **Keep what no bundle carries:** `Saved/evidence/`, the session 14 reports and logs under `Saved/worktrees/*/Saved/`
    and `Saved/retired-worktrees/`, the log of the owed gate, as the last one's was deleted (SSC.D511), and the original
    paper, which is not in this workspace: confirm that the Windows checkout still has it.
15. **Later:** the host build tool's ISPC behaviour in the user's own words (SSC.D435); libpfm in WSL (SSC.D433); Godot
    of known provenance near release (SSC.D594). Housekeeping on the Windows machine: SSC.D65's LLVM backup and winget
    pin, and SSC.D511's fresh-proof clone.
16. **As their schedule allows:** Opus over 81670de to the head, and the Windows gate. Both are required before main and
    neither blocks work here (SSC.D616, SSC.D617).

**For the lead when the freeze lifts**

17. **Apply the guidance approved in SSC.D628,** as drafted:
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
18. **Failing tests before feature work:** the 26 rows of SSC.F196 turned to the correct result (SSC.D612), the three
    issue notes of this session, and the rows at both limits of SSC.D613, holed input and Geometry included.
19. **Build SSC.D613's limit** with its changelog line, its register rows' `diff_68` tests and the boundary rows that
    become refusals. A comment in geometry_measures.h says an empty span's scale is +infinity and goes with that row's
    cure.
20. **Reopened by SSC.D626:** safety F3, F7 and F12 of SSC.D537. The four silent cells that lose area come first among
    SSC.D491's reds.
21. **From SSC.D629:** node 9's exit 13 by its three typed commands in the gate's clone, the two switch-to-table
    candidates with the next unit in either file, and the split-spellings note deleted with the two test comments that
    cite it.
22. **sweep-suite-decisions.md decision 25 is stale:** its `within_floor` row predates SSC.D610 and SSC.D613, under
    which only a shared point is a contact and an extent outside the limit is a named refusal. Fix it before the spec
    goes to the user.
23. H13's four promises: the frame check's class and its wording (SSC.D534), `several_rings`' sentence (SSC.D559), scan
    2072's `complete` false, the guard-order row. H12's row of SSC.D573.
24. Changelog lines owed with their units: the self-contact check's, SSC.D372's on `malformed_result`, each geometry
    header's, and the removal of "Holes are not yet solved".
25. The `atan2` vectors miss the band 2^-29 to 2^-27 that SSC.D268 asked for: add it at the next export.
26. The public pun check exempts every pair of doubles, wider than scope 68's three exemptions: narrow it or record the
    limit.
27. The smoke's includes-every-source rule exists twice (SSC.F78). Lint catches a duplicate type and not a duplicate
    function (SSC.F157). `tooling` is unprofiled (SSC.F97).
28. Demo: `get_shown_graph` has no production caller; `solve_deadline` is spelled twice; the `replace_session` pun check
    is partly empty (SSC.D475); rings still use `AddCircle`; the six buttons are unclicked and the double-click row uses
    real time; the known-defect label row can now be closed.
29. Node 16's list: a `dev.py` operation, a preset, a lock entry, hidden exports, no RPATH and the licence notice. Node
    17's guide: the notices a binary owes, which the Godot and Bevy packages owe too, a new thread's rounding mode
    (SSC.F96), the cost at the bound and the replay for a version bump (SSC.D49).
30. The source-of-logic wording in the standing texts is node 12's (SSC.F34). Node 11 writes the root-floor note and
    node 10's G12 the medoid note.
31. Spec tidying that this session proposed and did not apply, as none misleads an implementer: lint's roster of the two
    checks of SSC.D473, the amendments interactive-demo 54 promised to scope, lint and foundation, verification's Linux
    closing presets, DIFF-16's corrected figures, the pin in the single-loop and geometry specs' headers, scope 5's
    `atan2` notice, and the register's and recursion's wording of SSC.D588, which follows SSC.D611.
32. Session 8's lint candidates (SSC.D173) left the lists with no ruling and are optional.
33. Retire the ten spent worktrees only after their `Saved/` is copied out (SSC.D265).
34. **Scope's public roster lists `ambivalent_winding_order` (SSC.D583) without marking it unbuilt**, though the
    self-contact check's unit, which delivers it, is not yet written and `input_refusal.h` lacks it; its neighbour
    `other` (SSC.D611) is marked. Found by the Godot spec writer, 2026-12-27. Mark it unbuilt in the next notes pass.
35. **Geometry's entries on a hand-built result with a weight of 0** (SSC.D689): `check_graph_shape` accepts any finite
    weight, so `compute_node_offsets` can return a NaN node time, against scope 47. Decide whether the shape check
    refuses a non-positive weight or the entry refuses otherwise, and give that a row.
36. **Widened by SSC.D693:** the open item on weights covers any weight the solve would refuse, a subnormal one among
    them, which gives an infinite node time through a hand-built result.
37. **At the close of session 16, what the items above now stand at.** Closed: 1 to 4 by SSC.D631 (the lead's reading of
    "all approved", open to the user's correction); 5 by SSC.D653, SSC.D654, SSC.D656 and SSC.D676; 7 by SSC.D639 (no
    patent search, Parcels stay); 13 by the merge of session 15's branch (SSC.D631; the push remains the user's); 17's
    README, CLAUDE.md frontier, `verify` and `gate` lines by SSC.D635. Item 9 waits on node 12 as before; item 6 goes to
    node 12's spec.
38. **For the user:** criterion 70 of node 19 (SSC.D713), with the lead's recommendation. CLAUDE.md's rows still to
    draft for approval: `provision` and `oracle` for the Linux oracle runtime (SSC.D649), and `test`'s parity sentence,
    which still says holed cases are awaited and that parity runs on every unfiltered `test` (SSC.D651, H14).
39. **Guidance approved by SSC.D628 and not yet applied:** verification 14's two skill texts, `verified_by` by suite
    family, file-local types allowed, an agreement test for `agent-check`'s two parsers, `/utf-8` for MSVC.
40. **Open by this session:** node 11's six restart questions in its proof's §5 (SSC.D708); the weight a hand-built
    result can carry that the solve would refuse (SSC.D689, SSC.D693); the sweep spec's concurrency, now required
    (SSC.D652); the two package specs' length warnings, accepted as they stand.
41. **Housekeeping:** the spent worktrees of this session under `Saved/worktrees/` (node8-h12 to h15, node8-e1,
    node8-e2-h16, oracle-linux-runtime, parity-speed, the docs worktrees, viewer-milestone) are retired only after their
    `Saved/` is copied out (SSC.D265). The tooling flake of SSC.D649 recurs under load.

## Decisions

- **630. The user, 2026-12-27: The user, 2026-12-27: the code freeze of SSC.D596 is lifted, and session 16 moves forward
  on the project audit's findings and on node 8's next wave.** The user's words: "The code freeze active in the last
  session is now lifted as the project audit has turned up many useful findings and we can begin moving forward on
  those, as well as the next wave for Node 8."
  - It answers the confirmation that journal 15's §4 asked for. Every ruling of SSC.D601 to SSC.D629 that needs code is
    now buildable, in the order of §4.
  - The merge of `docs/session-15-consolidation` into the arc branch still waits on the user's word (SSC.D597): the
    freeze's lifting does not give it.
- **631. The user, 2026-12-27: The user, 2026-12-27: "All approved": the merge of `docs/session-15-consolidation` into
  `feature/standalone-solver`, the order of work the lead gave at the opening, and the recommendations of §5's items 1
  to 4; and the session's aim is to land the rest of node 8.** The user's words: "All approved. Use delegates
  judiciously. It would be ideal if we can at least land the rest of Node 8 inside this session's context window."
  - The lead reads "all" as including the four recommendations of items A1 to A4, which the opening named as still open:
    a causality violation stays informational in the demo and after parity; the Opus audit at a node's completion waits
    until main, as the three-unit trigger does (SSC.D616); node 1 completes with the gate before main and blocks nothing
    until then; node 8's two promised notes and its literal-input reds do not wait on the export, and retirement 22 is
    corrected to cite the 43rd cell once H13 shows it. The user may correct this reading.
  - Node 8's remaining units (H12 to H15) therefore close on a Linux `verify all` (SSC.D617) with no Opus audit before
    main.
  - "Judiciously": a unit gets the team's full loop, and the lead batches builds and keeps its own reading to count
    lines and rebuttals.
- **632. Node 8's third wave starts with H12, and the Linux oracle runtime of SSC.D528 runs beside it, each by one
  implementer on its own branch and worktree cut from the arc at fc58ec5.** `feature/node8-h12` in
  `Saved/worktrees/node8-h12`, and `feature/oracle-linux-runtime` in `Saved/worktrees/oracle-linux-runtime`.
  - The runtime is on node 8's path: E1 stays out until the Linux comparison (SSC.D567), E2 follows E1, and H16 reads
    E2's data. So landing node 8 whole needs it this session.
  - The runtime's unit: `provision` gains Node 24.6.0 and TypeScript 5.9.3, the second checked against the pin's hash,
    and an export at upstream 6ae0121 is compared with `tests/oracle`. If no package mirror offers Node 24.6.0, the
    implementer stops and reports rather than pick a source. The local Node is 22.24.0, which is no pin.
  - The harness offers no team agent types, so each member is a general-purpose agent named by role (SSC.F146,
    SSC.D517). H13 is written only after H12 merges, as it calls the layer H12 changes.
- **633. The user, 2026-12-27: The user, 2026-12-27: `provision` takes Node 24.6.0 from npm's `node-linux-x64@24.6.0`
  repack, locked by the hashes of SSC.F200, and TypeScript 5.9.3 from npm against the pin's hash.** The user chose
  "Accept repack" over hashing the WSL install first or keeping the export on Windows.
  - An export here that matches `tests/oracle` byte for byte, but for the runtime line, is the evidence that the binary
    behaves as the pin (SSC.D528).
  - The user's hash of the official `bin/node` in WSL confirms it later, and blocks nothing. A mismatch reopens this
    ruling.
- **634. The oracle runtime unit measures before it changes `tools/oracle`, and admits Linux only on a match: the
  platform guard, the runtime line and `check`'s comparison are this unit's once the measurement holds.** The
  implementer's two questions, ruled.
  - First, measure as SSC.F111 did: a scratch copy of `tools/oracle` outside the repository with the platform comparison
    alone relaxed, against a scratch tree of upstream at 6ae0121 whose `packages/core/node_modules/typescript` is the
    provisioned, hash-checked TypeScript.
  - SSC.D528 already admits Linux on a byte-for-byte match apart from the runtime line, so on that match the unit
    changes `RUNTIME`'s platform to a list of win32 and linux, writes the live platform into the runtime line, and has
    `check` set aside exactly that line. No version or hash in `pins.mjs` moves. On a mismatch nothing in `tools/oracle`
    changes and the difference is reported.
  - The upstream checkout stays read-only, git metadata included: no `git worktree` is added to it. On Linux,
    `dev.py oracle` builds its own tree of the pinned commit under `build/` (by `git archive` or an equivalent read) and
    places the provisioned TypeScript there. The measurement may use that same mechanism.
- **635. The guidance approved in SSC.D628 is applied on the arc branch: README's status and package lines, and
  CLAUDE.md's frontier paragraph and its `verify` and `gate` rows, the `gate` row also taking SSC.D617's wording from
  journal 15's §5 item 12.** `agent-check` and `tooling` PASS on the edit. Verification 14's skill texts, `verified_by`,
  file-local types, the parsers' agreement test and `/utf-8` are still owed.
- **636. H12's draft, 9751a55 on `feature/node8-h12`, is accepted for review with the implementer's five readings
  upheld.** Unbuilt; receipt 1f86160fca45 matches.
  - `find_layer_children` goes, and `handle_layer` branches on the rings as upstream's `handleInteriorNGon` does:
    keeping the function would take five parameters against node 8 42's four.
  - `plant_merge` moves into `tests/solve_stages_builders.{h,cpp}`, outside the roster, as a helper two files share
    (CPS.R72).
  - All of node 8 7's layer rows, the flat and component rows included, sit in
    `solve_stages_layer_refusals_step_tests.cpp` under `layer_refusals.step`, the units doc's `ring_children` feature
    name not being used.
  - Two rows read a three-member state as rings {4,5} and {6}: the layer asks only how many rings there are, and
    refusing a ring under three is H13's.
  - The flat and component rows use built states with a third ring collapsing whole at time 1 to give the layer its one
    event. The hand-worked geometry of the join, divide, flat and component rows is the draft's build risk.
- **637. H13 is written now, on `feature/node8-h13` cut from H12's draft at 9751a55, while H12 is under review.** Its
  roster shares no file with H12's but the shared lists, and H12's revision merges into it before H13 builds. It carries
  the four promises of journal 15's §5 item 23: the frame check's class and wording (SSC.D534), `several_rings`'
  sentence (SSC.D559), scan 2072's `complete` false, and the guard-order row.
- **638. H12's first review cycle is accepted whole, 13 findings and none unconfirmed, and goes to a fresh reviser; the
  one-ring test in `refuse_unsettled_layer` is kept and proved, not removed.**
  - The safety review shows a one-ring layer can reach `split_meets_third_front` without the test: the square with
    merges 4-5 and 5-6 at one moment and 4 splitting wall 2 on segment (6,7). So the test matters for single-loop bits
    and gets a row that fails without it, with its comment corrected from "nothing here can fire".
  - The style review's placement finding is compatible: the test may stand at the call in `handle_layer` so long as that
    row holds it.
  - The style review's shared ring-count predicate lands in H12 in a new header and source pair, kept out of
    `wavefront_member.h`. Its fifth site, `step_driver.cpp`, is H13's file and adopts the predicate when H12's revision
    merges into `feature/node8-h13`.
  - The safety review traced every hand-built state by hand and found each as its comment says.
- **639. The user, 2026-12-27: The user, 2026-12-27: the arc requires no patent search; Parcels stay on the roadmap as
  planned, and nodes 10, 11 and 15 proceed with no patent condition.** The user's words: "Amend it." It amends SSC.D622
  on the lead's recommendation.
  - The reasons: clean-room derivation settles copyright and not patents, so only a patent could bear on the paper's
    layer, and that risk is weak. Algorithm claims are hard to hold, the straight skeleton and CGAL's implementation are
    long prior art, and the paper itself is prior art against any later filing. A recorded search would create knowledge
    of any patent it found. MIT grants no patent licence, so downstream users weigh their own exposure.
  - SSC.F201's map of what the paper's method reaches stands as a fact about the code, not as a hazard. If the library
    ships commercially where it matters, the question goes to a patent attorney, not a search by the user.
- **640. H13's draft, 7cb65f3 on `feature/node8-h13`, goes to review with its readings upheld, and its revision also
  removes the changelog's "Holes are not yet solved" entry.** Unbuilt; receipt 1f86160fca45 matches.
  - `has_ring_under_three` stands: it reads ring sizes, not the ring count that SSC.D638's shared predicate names.
  - Its edits outside the roster stand, each forced by the driver's change: the spent waiver in
    `Scripts/lint_waivers.py`, and H11's guard row moved onto scan 2072, since the holed square now solves soundly.
  - The scan 2072 row asserts kinds and upstream's edge ends, as C++ findings carry a fixed sentence; the pun-check file
    checks the new path's three calls.
  - The API entry "a holed input's result is incomplete" becomes false here, so it goes in H13's revision (journal 15's
    §5 item 24). README's status keeps "Holes are not yet solved" until node 8 closes.
  - The 357 holed invariants rows now run real solves; their outcome is H13's build risk, and no red is guessed for
    them.
- **641. H12's revision 1, cf6725b, answers all 13 findings as fixed with no rebuttal, and H12 and H13 build as one
  batch on H13's revised head rather than one at a time.** Receipt 1f86160fca45 matches and the tree is clean.
  - The batch: once H13's reviews return, the lead merges `feature/node8-h12` at cf6725b into `feature/node8-h13`, and
    H13's reviser adopts `has_several_rings` at `step_driver.cpp` with its own findings. One verifier then runs `check`
    and `verify all` on that head, as node 8's first wave did (SSC.D553), since H12 adds a source to the shared lists.
  - The merge waits for H13's reviewers, who read `feature/node8-h13`'s worktree at 7cb65f3.
  - A fixed answer is accepted (arc-lead); the next review cycle, on H13's revision, sees H12's fixes through the merge.
- **642. H13's first review cycle is accepted whole, 14 findings and none unconfirmed, and goes to a fresh reviser on
  `feature/node8-h13` after H12's revision merged into it cleanly.**
  - The safety review ran upstream's solver on every inferred row and each matches but for the exactness findings: the
    square with a hole is complete with 3 snapshots, scan 2072 is incomplete with two `holed_time_order_violation` and
    edges 27 and 29 ending at node 19, the diamond's child is `[12, 13, 14, 8, 9, 10, 11, 16, 17]` with node 8 at
    0.8284271247461903, and the three-ring row is refused as `simultaneous_across_rings`. The rows take upstream's
    literals and exact bits.
  - The driver's branch matches upstream's `handleAlgorithmStepInput` step for step, and single-loop output is
    unchanged.
  - Where the style review calls `two_rings_reach_the_layer` redundant and the safety review strengthens
    `layer_takes_the_rings_the_driver_read`, one row holding upstream's literal child is what stands.
  - The changelog's new line stops saying "only": H12's layer refuses several-ring steps by other kinds. The older
    "Holes are not yet solved" entry goes (SSC.D640).
  - The reviser adopts `has_several_rings` in `step_driver.cpp` (SSC.D638, SSC.D641).
- **643. H13's revision 1, fa11b16, answers all 14 findings as fixed with no rebuttal, and the batch of H12 and H13 goes
  to one verifier on that head: `check`, then `verify all` (SSC.D641).** Receipt 1f86160fca45 matches and the tree is
  clean. The baseline is journal 16's §2: 12,140 passed and the manifest's 59 reds at e34e6f7, parity 849 equal and 1
  excused of 850 with 357 awaiting. H12's row `split_across_rings_joins_them` keeps its 1e-12 tolerance, and H13's exact
  row of the same node is the stricter test.
- **644. H14 is written now, on `feature/node8-h14` cut from H13's revision at fa11b16, while the batch builds; H15
  waits for that build, as its reds depend on what the holed cases now return.** H14's roster is `tests/parity/main.cpp`
  and `parity_verdict.h`, the deletion of `ISSUE-holed-guard-order-unshown.md` with its references, and the fake parity
  line at `Scripts/test_builds.py:105`, which the tooling only passes through. CLAUDE.md's "counts the holed cases as
  awaiting node 8" is the user's, drafted by the lead when H14 lands.
- **645. The user, 2026-12-27: The user, 2026-12-27: node 10's corner correction moves to Parcels (node 15), and node
  15's slicing is an original design starting from the user's low-pass framing, not a port of upstream's `sliceStrip`.**
  The user's words: "Yes move corner correction and update node 10 and 15 as suggested."
  - Node 10 keeps strips as skeleton faces clipped at a depth and a neutral grouping predicate, which node 11's merge
    groups use. It no longer ports offsets-faces 38 to 41, `corner_transfer`, `apply_corner_correction` or the corner
    policy of `strip_options`. Node 11 is unaffected: upstream's recursion passes no corner policy
    (recursive-subdivision 404's list).
  - Node 10's parity covers what it ships. Upstream's corner correction is not ported, and no register row is needed for
    what the library does not offer before Parcels.
  - The reasons: a street-length rule is land-use policy, which scope already places in Parcels so that a host not
    wanting it does not link it; and it drops the paper's β-strip rule from Geometry, which SSC.D639 no longer requires
    but which the user prefers.
  - Node 15's spec starts from the user's design: cuts placed along the frontage by arc length at target widths, run
    along a low-pass filtered frontage normal, the filter's window setting how far frontage wobble reaches the back.
    Scope 51 already holds Parcels to no upstream bits. Corner handling, if any, is that spec's.
- **646. H14's first review cycle is accepted whole, 6 findings with the style review's one unconfirmed upheld, and goes
  to a fresh reviser: a deviation mark on a holed case fails parity rather than excusing it, with a row that shows so.**
  - Proof 21 holds today only because the index's one mark is single-loop; the holed families of E2 could carry one.
    `judge_case` stays as it is (H14's spec), so the refusal stands where the mark is read for a holed case, in
    `check_case` or a helper beside it, and a row holds it.
  - The units doc's H14 files item is stale on `test_builds.py` (both reviews): the reviser amends it. The parity
    header's citation and the unnamed compared figure are fixed as reported.
  - An unread case still fails the operation, and the summary's counts add up (safety review).
- **647. The specs' amendment for SSC.D645, 39893dd on `docs/node10-corner-to-parcels`, is approved and merges into the
  arc; the merged code and oracle data that carry the corner correction go in one node 10 unit, G0, ahead of G4.**
  - Approved: offsets-faces 38 to 41 and G9 withdrawn where they stand, decisions 1, 13, 42, 45, 51 and 53 and the
    proof's 1 to 11 narrowed, node 10's and 15's roadmap rows, and `ISSUE-slicer-origin-cap.md` kept open as a
    requirement on node 15's design.
  - `wall_length` and `interior_angle` leave the public `strip_options.h` for the private `street_runs.h`: with the
    corner context gone no public declaration uses them, and a public type no caller needs is surface with no reader.
  - Scope 51's "ported after parity" is read as timing, not as a requirement to port.
  - reference-retirement's CAP-13 row (mitre tolerance and corner policy), DIFF-60 (the corner cut's crossing test) and
    DIFF-13, DIFF-62 and DIFF-63 (which assume the slicer is ported) are held for node 15's spec to dispose, as journal
    15's §5 item 6 already sends the expiring register rows to node 12's. Decision 1's qualified reference stands
    meanwhile.
  - G0 removes the artefacts the amendment lists (`strip_options.h`'s corner types, `invalid_mitre_tolerance` and its
    sentences, their pun checks and changelog line, the exporter's corner and mitre queries) and regenerates the
    geometry vectors without the corner queries. Its export needs the Linux oracle runtime (SSC.D634), so it follows
    that unit.
- **648. H14's revision 1, a18fafc, answers all six findings as fixed with no rebuttal, and builds in one batch with H15
  rather than alone.** Upheld readings: a mark on a holed case fails parity even where the case is equal, as
  `holed_mark` from `judge_listed_case` beside an unchanged `judge_case`; its two rows sit under
  `skeleton.single_loop.parity` with the verdict rows. H15 is cut from a18fafc once the H12 and H13 batch's figures name
  the holed reds.
- **649. The Linux oracle runtime unit, 366a39b and f1bfa86 on `feature/oracle-linux-runtime`, goes to both reviewers,
  and E1 is written now on `feature/node8-e1` cut from f1bfa86.** Receipt 1f86160fca45.
  - Upheld readings: the pinned tree is a local clone of upstream under `build/oracle-upstream`, not `git archive`, as
    the exporter reads upstream through git; `check` sets aside line 3 of an index alone when it is the runtime line;
    the C++ readers' samples keep `win32` as a plain word.
  - The tooling flake `test_a_killed_provision_leaves_no_micromamba_running_in_the_toolchain` (micromamba outliving a 20
    s window under load) is noted, not fixed: its code is unchanged by this unit.
  - CLAUDE.md's `provision` and `oracle` rows and `linux-workspace-decisions.md` need the runtime's lock, root and
    clone: the lead drafts those when the unit merges.
  - E1 (node8-solver-units.md's exporter work) follows the comparison, as SSC.D567 set. E2, the run and its data, needs
    the user's agreement on the data's size (proof 6, SSC.D535) and T1, which is merged.
- **650. The oracle runtime's first review cycle goes to a fresh reviser: 20 findings, of which the style review's three
  unconfirmed are ruled one declined and two upheld, and safety's F1 is upheld against the toolchain's stamp-only
  precedent.**
  - Safety F1 upheld: `dev.py oracle` re-hashes `node/bin/node` against the lock before each run. The stamp-only rule of
    the toolchain's decisions 10 and 11 is not followed here, because the repack's authenticity rests on its hash alone
    (SSC.F200) and one hash of one file costs a fraction of a second.
  - Declined: TypeScript's hash in both the lock and `pins.mjs`. The two serve a Python reader and a JavaScript reader,
    the exporter checks the pin at use, and a test holds them equal; one source would need either language to parse the
    other's file.
  - Upheld: each npm archive is pinned by SHA-256 alone, as the toolchain's lock does; npm's SHA-512 integrity stays on
    record in SSC.F200. Upheld: the installers receive each download with its lock entry rather than pairing them again.
  - Safety F2 upheld: `Notes/core/oracle-decisions.md` decision 6 and its platform line are amended with
    `linux-workspace-decisions.md`, in this unit. CLAUDE.md's `provision` and `oracle` rows stay the lead's at merge.
- **651. The user, 2026-12-27: The user, 2026-12-27: both cuts to the sweep's cost: the parity check no longer runs on
  the sanitised preset, and it spreads its cases across cores.** The user's words: "#3: both." (SSC.F204.)
  - Parity compares bits with upstream, which the two plain clang presets and the GCC presets already do; the sanitised
    preset keeps every suite, so undefined behaviour is still caught there.
  - Spreading the cases keeps three properties: each worker sets and checks the floating-point environment as the main
    thread does (SSC.F96); the per-case lines and the summary print in case order, byte for byte as a serial run; a case
    a worker cannot read still fails the run.
  - From now on the lead asks for `verify all` only where CLAUDE.md requires it (SSC.F204).
  - It is one tooling unit on `feature/parity-speed`, cut from H14's revision a18fafc since H14 owns
    `tests/parity/main.cpp`, and it builds in the batch with H14 and H15.
- **652. The user, 2026-12-27: The user, 2026-12-27: after node 12, node 14 (hardening) comes before node 13 (input
  sanitisation), and the sweep suite takes concurrent testing as a given.** The user's words: "After n12, the work
  should start with n14 and also take multi-thread testing as a given for the sweep suite that is proposed. Given what
  I've learned across nodes 1-9, hardening makes sense before input sanitizing, because it will help us flush out
  defects or limitations, before we try to refuse the wrong things, or worse: accept inputs that are believed right but
  not, and also beyond reasonable effort to fix."
  - The reason: hardening finds the defects and limits first, so that the sanitiser is built to the solve's measured
    failures, and neither refuses what the solve handles nor passes what it only appears to handle.
  - Node 14 depends on node 12 alone, and node 13 on 12 and 14. Journal 15's §5 item 8 had node 14 waiting on 13 and
    fuzzing Parcels: reversed here. Node 14's fuzzing of Parcels moves to node 15's exit.
  - The sweep spec's decision 30 already runs cases in parallel, as processes over index ranges, each with its own
    floating-point environment (SSC.F96). Concurrency is now a requirement of the spec, not an option, and threads or
    processes stay the spec's choice, settled with its budget question.
  - Parity's spreading across cores (SSC.D651) serves node 8's rest and nodes 10 to 12 meanwhile.
- **653. The user, 2026-12-27: The user, 2026-12-27: node 16 delivers the Godot package for Godot 4.4.1 on Linux, the
  engine and platform this workspace has; publishing it is downstream and outside this workspace, and whether downstream
  widens that scope is no concern of the arc's.** The user's words: "the job of this workspace will be to deliver for
  the 4.4.1 it has access to, on the linux platform it uses. Publishing it will be downstream and outside this
  workspace. Whether downstream widens that scope prior to publishing is not a going concern."
  - It answers the engine version, platforms and place of publication in journal 15's §5 item 5 for node 16. Still open
    there: the package's names and whether it carries Parcels.
  - It amends SSC.D594: node 16's exit closes here on `/opt/godot` 4.4.1 and Linux, not on the user's confirmation
    against pinned Godot versions near release. Windows and other Godot versions are downstream's.
  - Node 19 (Bevy) is not ruled by these words; the lead reads the same principle as its likely form and asks.
  - **AMENDED by decision SSC.D676:** Windows verification of the Godot package is required for the release, on the
    user's host, not downstream's
- **654. The user, 2026-12-27: The user, 2026-12-27: node 19 delivers the Bevy package for this host's Rust (1.97.1) and
  the Bevy version the cargo mirror resolves when its spec is written, on Linux; publication is downstream. As a
  standing rule, this workspace delivers what it can see and is held to nothing it cannot.** The user's words: "Yes,
  same applies to Bevy. This workspace delivers what it can see, as is held to nothing it can't."
  - It extends SSC.D653 to node 19, and answers journal 15's §5 item 5 for both packages but for their names and whether
    Godot carries Parcels.
  - The standing rule binds every node's exit: an exit names only engines, compilers, platforms and runtimes present in
    this workspace. What only another host can show (Windows, MSVC, other engine versions) is downstream's, unless a
    ruling already places it here, as the Windows `gate` before `main` does (SSC.D617).
  - **AMENDED by decision SSC.D676:** the user rules that the release verifies both packages on Windows at the user's
    host; nodes still close here on Linux
- **655. The user, 2026-12-27: The user, 2026-12-27: a merge to `main` stays a top-level rule that needs the Windows
  `gate`, which this workspace cannot meet; it is the one standing exception to SSC.D654.** The user's words: "Yes,
  merge to main stays a top-level rule that `gate` is required, i.e. cannot be met in this workspace." Nodes close here
  on a Linux sweep (SSC.D617); `main` waits on the user's Windows host.
- **656. The user, 2026-12-27: The user, 2026-12-27: the last of SSC.D621's intent is settled: each package's spec
  proposes its names for the user's approval, and both packages ship Core and Geometry first, with Parcels joining each
  as an optional part once node 15 exists.** The user chose the recommendation on both questions.
  - Names follow the library's: `skeleton_solver_godot` under `bindings/godot` and the spike's `skeleton_solver_bevy`
    under `bindings/bevy`, with Godot classes named for the solver, fixed when the user approves each spec.
  - Parcels mirrors the library, where it is a separate optional target (scope 12).
  - With SSC.D653 and SSC.D654, nothing of the user's intent is outstanding for nodes 16 and 19: each needs only its
    narrow spec, which for node 19 states the test of "simple and workable" and returns to the user (SSC.D621). Both
    remain yielding tracks (SSC.D592).
- **657. The batch's one red is repaired on `feature/node8-h13` by a fresh implementer who decides it against upstream,
  and the repair builds in the next batch rather than alone: H12, H13, the repair, H14, the parity speed unit and H15
  merge up one stack and close on one sweep.**
  - The implementer runs upstream's layer on the row's exact state, as H13's safety review ran the diamond, and fixes
    whichever side is wrong. A wrong expectation is a repair that goes straight to the build; a wrong line of solver
    code goes to both reviewers first.
  - The stack: `feature/node8-h13` with the repair, merged into `feature/node8-h14`, then `feature/parity-speed`, then
    H15 cut from its head. One verifier then runs `verify` on the top, and `verify all` only if a unit of it changes
    what CLAUDE.md names (SSC.F204). The arc branch takes the stack only on that sweep's pass.
- **658. The batch's red was the row, not the solver: 434014d corrects `split_across_rings_joins_them` to upstream's
  births (edge 16's parents 0 and 6, edge 17's 7 and 0) and node 8's exact bits, and merges into `feature/node8-h14` at
  916b1aa; H15 is cut from there.** Upstream's `stepAlgorithm` on the row's exact state, run from a scratch copy
  byte-identical to 6ae0121, gives those values, and the C++ already did; the filtered
  `test linux_gcc skeleton.solve_stages.layer` passes 22 of 22. No solver line changed, so the repair goes straight to
  the batch's sweep. Receipt 1f86160fca45.
  - H15 is written now on `feature/node8-h15`. Its expected figures from proof 10 and 11 are inferences, and its reds
    are settled by the sweep, not guessed; the 43rd cell gets its own note and red (SSC.D618), and the two promised
    notes of proof 11 (SSC.D328) are drafted with it for the lead to see before the build, as H15's dependency says.
- **659. The user, 2026-12-27: The user, 2026-12-27: the Godot and Bevy spec writers are dispatched now, and author into
  the main checkout on `feature/standalone-solver`, where the user reads and approves the specs directly.** The user's
  words: "Yes dispatch the spec writers. Can you have them author into the main `feature/standalone-solver` worktree? I
  have availability to read and approve them myself now."
  - Each writes one file, `Notes/core/godot-package-decisions.md` and `Notes/core/bevy-package-decisions.md`, and leaves
    it uncommitted: the lead commits there too, so a writer's commit could collide with the lead's on the one index. The
    lead commits each spec when the user has read it.
  - Both work to `planning-session`, from the vision, SSC.D592, SSC.D621, SSC.D653, SSC.D654, SSC.D656 and the probes
    (SSC.F169 for Godot; the spike on `feature/bevy-spike`, SSC.D386 and SSC.D389, for Bevy). Each covers Core first and
    names Geometry, trees and Parcels as later parts, and node 19's states the test of "simple and workable".
- **660. The parity speed unit's first review cycle is accepted whole, 14 findings with both unconfirmed upheld, and
  goes to a fresh reviser.**
  - No sanitizer runs the threaded code once parity leaves the sanitised presets (safety F1): `skeleton_solver_parity`
    joins the gate's ThreadSanitizer stage in `Scripts/gate_runs.py`, which is where races are meant to be caught. The
    sanitised presets keep sanitizer coverage of the solve path through the invariant rows, which solve every listed
    case (safety review).
  - One reader, not two (safety F2 and F3, style's read-failure and copy findings): a worker keeps its case's read
    failure in its slot and the main thread reports it in case order, through a single read whose reporting wrapper and
    non-reporting core share one implementation. An unfilled slot fails the run loudly, so a broken claiming loop cannot
    silently go serial. `find_case_differences` calls the existing helpers rather than inlining them.
  - `skeleton_solver_parity` links `Threads::Threads`, as the demo's worker does (safety F4, upheld though unconfirmed:
    glibc 2.34 makes it optional here, not on every sysroot).
  - The work is borrowed by reference, the spreading gets its own file pair, the sanitised presets are named in one
    place that `DEBUG_PRESETS`, `is_sanitised` and the table test all read, and the stale test name is corrected
    (style's unconfirmed finding, upheld).
  - The safety review confirms the implementer's claim: each solve on a worker checks the floating-point environment on
    that thread first, and nothing outside a solve depends on it.
- **661. H15's 29 failing step rows are ruled (a): W3's clause that every live bisector stands in some step input is not
  checked at the boundary that follows a named refusal, and every other check of W1 to W4 still is; proof 12 is amended
  to say so.**
  - The 29 are exactly the cells upstream refuses by name, with bits equal to the record and the trace at every step.
    Their one failure is W3 at the last boundary, right after the refused step, which drops its input by design (node 8
    6: a refusal pushes nothing). Upstream runs `checkWavefront` only on fixtures that complete.
  - Proof 10 counts these cells as green step rows and proof 12 asks W1 to W4 at every boundary, which a named refusal
    cannot meet both ways. W3 states an invariant of a running solve, and after a refusal there is no next step to hold
    the bisectors. So the exemption is that boundary's alone, and only after a refusal of a named kind, never after a
    `step_failure` the solver did not name.
  - Not (b): dropping these cells' step rows would lose the bit comparison of every step before the refusal, which is
    the row's point.
  - It is not a porting bug and needs no note: the bits agree with upstream.
- **662. SSC.D656's "Core and Geometry first" reads as: each package ships Core now and adds Geometry's and the trees'
  surface as nodes 10 and 11 make them public, Parcels after node 15.** The Bevy spec writer found the two readings; the
  spec's decision 67 takes this one. The roadmap's node 16 and 19 exits now say "run headless in this workspace" for "in
  the local gate", as `gate` is Windows-only (SSC.D653, SSC.D654, SSC.D655).
- **663. The parity speed revision, 5f3e018, answers all 14 findings as fixed with no rebuttal, and joins the stack by
  merging into `feature/node8-h15` once H15's revision is done.** Receipt 1f86160fca45. Upheld readings: the gate's
  ThreadSanitizer row requires parity to exit 0, so a parity difference fails it too; an empty slot is a test failure
  ending `unread_input`; `read_listed_case` and `find_listed_trace_differences` gain non-reporting cores beside
  `read_parsed`'s. Parity's time under ThreadSanitizer is unmeasured and is watched on the first gate.
- **664. H15's first review cycle is accepted whole, 14 findings with both unconfirmed upheld, and it narrows SSC.D661:
  the W3 coverage clause is exempt only for the bisectors of the input that was refused by name, and for those from that
  refusal on, never for any other live bisector.**
  - The safety review shows SSC.D661 as built skips W3 for every live bisector at the boundary, while the driver runs a
    layer's inputs together, so a second input that lost a bisector beside a refused one would pass unseen. The ruling's
    reason covers only the refused input's own bisectors, which no input will ever hold again.
  - From that refusal on, not at that boundary alone: a case refused by name while other inputs still run would
    otherwise report W3 at each later boundary. The 29 cells passed only because each refusal is their last. Proof 12 is
    amended again to say this exactly, and a row shows a second input's lost bisector still reported beside a named
    refusal.
  - The exemption takes the refused inputs' members straight from what the step reports, so the `step_boundary` enum and
    `find_step_boundary` go, as the style review asks.
  - Holed demo rows take corpus cases only, as the single-loop demo rows do, unless proof 12 names families for them;
    the reviser cites which. The far-translation note's sentence about clean cells is corrected: A′ at 1e10 is refused
    by name.
- **665. The oracle runtime revision, b00b252, answers the 20 findings with 19 fixed and the one declined by SSC.D650,
  closing its review cycle; a verifier runs `check` and `tooling` on it, and on their pass it merges into the arc, E1
  rebasing onto it by merge.** No C++ changed, so no preset is built. The implementer's own `oracle check` passed at
  b00b252 (192 of 192 self-tests, 1,071 cases) and stands as the unit's oracle evidence. The lock lost its integrity
  column, so `provision` rebuilt the runtime once; the toolchain stayed current. Receipt 1f86160fca45.
- **666. The W3 exemption of SSC.D664 is made exact by a private solver change, not inferred by the test: the step
  observer learns which input each failure came from.** H15's reviser found that the step reports bare failure kinds, so
  the refused input cannot be picked out from the report, and a test-side attribution would rest on an assumption (a
  successful input always retires a member) that could hide exactly the lost bisector SSC.D664 exists to catch.
  - The change is additive and private: `step_output`'s upstream-mirroring `failures` stays as it is, and the observer
    also receives, per failure, the input it came from, in `solver/src/step_driver.{h,cpp}`. No public header and no
    output bit changes.
  - It lifts H15's "no solver file changes" for that alone, and the revision goes to both reviewers, who check the bits
    are untouched.
- **667. SSC.D664's exemption also covers the bisectors a refused step bore before it refused: a failure's source names
  the failing input's members and every interior edge its step added before failing, and W3's coverage clause exempts
  both, from the refusal on.** H15's reviser measured, at 40ae4cb, that the 29 refused cells' steps bear bisectors and
  then refuse (e16 to e21 in `a_the_concentric_square_jitter1x_s0`), which upstream does too, as their bits match.
  - Those births stand where SSC.D661's reason puts the refused input's members: live, and held by no input now or
    later. Limiting the exemption to members would turn 29 rows red that proof 10 counts green and whose bits are
    upstream's.
  - It stays exact and private: `take_step` notes the interior edge count before dispatch, and the failure's source
    takes the ids added from there. Any other input's lost bisector is still reported, and the row showing so stands.
  - Not: marking the 29 red, which would call upstream's behaviour a defect with no evidence of one.
- **668. `feature/oracle-linux-runtime` merged into the arc on the verifier's GREEN record at b00b252:** `check` PASS
  with 0 findings, `tooling` 852 run with 92 skipped and none failed, checked by the lead in
  `Saved/worktrees/oracle-linux-runtime/Saved/verify/oracle-linux-runtime/`. E1, cut from f1bfa86, takes the revision by
  a merge of the arc when its draft returns. CLAUDE.md's `provision` and `oracle` rows are drafted for the user with
  H14's parity wording, together.
- **669. E1's draft, d1b7c71 on `feature/node8-e1`, goes to both reviewers; its measured data, about 0.40 MB, is within
  SSC.D535's agreement, which sends only an export over 3 MB back to the user, so E2 needs no further word.**
  - Measured on a scratch export at the pin: `solve/` grows by 402,470 bytes (exhibits 123,970, specimens 174,003,
    branches 102,931); every other file equals `tests/oracle` byte for byte; the proof covers 1,071 cases with no gap;
    no complete holed solve of 395 breaches `checkWavefront` (E1 item 4's risk, closed).
  - Upheld readings: the specimen and branch names; the rectangles written by `clockwiseBox` and `widdershinsBox`; node
    7's `branches` family kept though holed cases now reach its blocks.
  - The guard's `?? 1` weight and `continue` on an absent edge are excused as not ported under node 7 decisions 13 and
    14, since the C++ guard has no such branch. Every cited stage row exists on `feature/node8-h15`, so `cited_rows`
    passes once E1 stacks on node 8's solver units.
  - Receipt 1f86160fca45.
- **670. H15's revision, 0a9ae18..940729a, answers all 14 findings as fixed with no rebuttal and carries SSC.D666's and
  SSC.D667's private solver change, so it goes to a second review cycle by both reviewers before the stacked sweep.**
  The solver change: `step_output` gains `failure_sources` beside an unchanged `failures`, `step_observer` a fourth
  parameter, and `solve_skeleton_stepped.cpp` ignores it, outside the two files SSC.D666 named but needed to compile
  (upheld). Filtered `linux_gcc` runs show every touched suite green but the 43 named reds, the 29 refused cells green.
  Receipt 1f86160fca45.
- **671. H15's second review cycle: the safety review finds the solver change sound in bits and order and one defect,
  and the style review ten; all go to a fresh reviser, with style's unconfirmed F2 declined and F3 upheld.**
  - Safety F1, upheld: a `one_bisector_child` failure's source omits the births of the parent's step, the dropped
    child's bisector among them, against `step_driver.h`'s definition and SSC.D667; its row locks the omission in. The
    source becomes the parent's members and its step's births, as for any failure. It reaches no W3 exemption today, as
    that kind is no named refusal. Style's F3 is the same point.
  - Style F2, declined: `failures` and `failure_sources` stay parallel, as `add_failure` is their only writer in the
    solver and writes both, which the safety review confirmed; merging them would break the field that mirrors
    upstream's `AlgorithmStepOutput`. The invariant is stated where the fields are declared.
  - The safety review confirms: no output bit or order changes in `drive_steps`; a source holds its own step's births
    and never a sibling's, as `interior_edges` only grows; the hot path pays one `size()` per step; the exemption is
    exactly SSC.D667's; amended proof 12 matches the code; all four cycle-1 answers hold.
  - After this revision H15 joins the stacked sweep.
- **672. E1's first review cycle is accepted whole, 11 findings with style's one unconfirmed upheld, and goes to a fresh
  reviser on `feature/node8-e1`, which now holds the reviewed runtime by merge.**
  - Safety F1: holed proof 5 is amended, not the entries: an unreached block may also be `not_ported` where a node 8
    decision rules its branch out, as decisions 2 and 8 do for `thirdFrontResolved`'s probe call and `describe`. Writing
    rows for branches the port rules out would test nothing that exists.
  - Safety F2: the moved-specimen test checks every moved vertex and the holes, so a wrong rotation term or unmoved
    holes fail it.
  - Style: the hole options built through `withHoles` and `holeOf`, one `casesOf` beside `caseOf`, one `named`, one
    `reachedBy`, the corpus read once with its two readers as views of it (F7, keeping the separate holed reader proof
    asks for), `gridCase`'s comment, and the gathering moved out of the data file as the single-loop split has it (F9,
    upheld).
  - The safety review confirmed every number digit for digit against the notes and upstream at the pin, the appended
    index order, a deterministic gather, and that each cited stage row exercises its block.
- **673. The stack for node 8's solver half is assembled at a777aa1 on `feature/node8-h15` (H12, H13 with its repaired
  row, H14, H15 after two review cycles, and the parity speed unit, merged cleanly), and one verifier runs `check` then
  `verify all` on it.** H15's cycle-2 revision a060594 answers all 11 findings, style F2 by SSC.D671's rebuttal.
  - `verify all`, not `verify`: parity now links `Threads::Threads`, which is a link flag on a target, and this sweep
    closes node 8's solver half, so every Linux preset is worth its cost once. It also shows what the parity speed unit
    saves.
  - Expected: H14 makes parity compare the 357 holed cases, so its summary is `parity <compared> equal <n> excused <n>`,
    with no `awaiting`; a holed difference is a porting bug (proof 21). Parity skips `linux_clang_sanitised`. The
    manifest's known reds grow by H15's 43.
  - On the sweep's pass the stack merges into the arc; E1, E2 and H16 follow on top.
- **674. E1's revision f5918e8 answers all 11 findings and closes its review; E2 and H16 are written now as one unit on
  `feature/node8-e2-h16`, cut from the stack at a777aa1 with E1 merged, while the stack's sweep runs.**
  - E1 needs no C++ build: its scratch re-export is byte-identical to the first, the proof covers 1,071 cases, and the
    oracle's self-tests pass 196 of 196. Its `check` runs inside the next sweep.
  - One unit, not two: E2's data registers the holed families' invariant, step and soundness rows in the manifest, and
    H16 is those rows' expectations and reds; splitting them would give a unit whose build fails by design. E2 runs
    `dev.py oracle export`, which replaces `tests/oracle`; the export must equal E1's scratch export, as SSC.D669's
    data.
  - Writing it on an unswept stack risks a rebase if the sweep finds a solver defect. E2 and H16 change no solver file,
    so that rebase would be a merge.
  - Known from E1: `NODE_OPTIONS` must be unset for a hand-run `main.mjs`; `dev.py oracle` handles its own environment.
- **675. Node 8's solver stack merges into the arc on SSC.F206's pass: H12 to H15, H13's repaired row and the parity
  speed unit.** Node 8 remains open for E2 and H16 alone, on `feature/node8-e2-h16`, which stands on this same stack.
- **676. The user, 2026-12-27: The user, 2026-12-27: the first release ships both engine packages verified on Windows
  and Linux; what this workspace cannot see is verified where it can be, on the user's Windows host, as `gate` is.** The
  user's words: "Yes, amend both specs. My intention was that release would ship verified on Godot/Bevy/Windows/Linux,
  with anything invisible to this workspace verified where it can be."
  - It refines SSC.D653 and SSC.D654: nodes 16 and 19 still close in this workspace on Linux, and this workspace is held
    to nothing it cannot see; but Windows is not downstream's for the release. Node 17 requires each package verified on
    the user's Windows host, with a Godot and Rust and Bevy there of the same versions, as `main` requires the Windows
    `gate` (SSC.D655).
  - Both specs are amended: each package ships a statement of the platforms and versions it was verified on, and each
    spec names the pathway that verifies Windows: the same operation, its tests and its blank project, run on the
    Windows host against the same goldens. So the package's `dev.py` operation is written to run on Windows, not refused
    there, and it is verified there only at the release.
- **677. The user, 2026-12-27: The user, 2026-12-27: node 19's spec, `bevy-package-decisions.md` with its 80 decisions,
  is approved, and all six of its questions are ruled as recommended.** The user's words: "The Bevy spec is approved. I
  accept all the rec's in the open q's."
  - The rulings: the names as written, with the C prefix `skeleton_solver_`; the plugin with one input and one outcome
    component; newtypes for ids and indices alone; the spike's 20,261 numeric rows retired; the 1,200-line bound
    measured once Core's surface is complete; and on Windows `bevy` checks the `rustc` on `PATH`, installs none, and the
    user installs 1.97.1.
  - Node 19 can now be worked as a yielding track (SSC.D592). Its exit closes here on Linux, and node 17 verifies it on
    the user's Windows host (SSC.D676).
- **678. E2 and H16 at 993bb46: the export equals E1's byte for byte, the families match upstream by parity
  (`1245 equal 1244 excused 1`), and the implementer's three questions are ruled.**
  - The six branch cases refused by name (`multi_ring_step_refused` or `simultaneous_across_rings`) join `refused_cases`
    and take `skeleton.holed.refused` rows, not sound rows, as proof 12 gives a sound row only to a case not refused by
    name. They were chosen to reach the refusals' code, and a refusal that matches upstream is the correct result.
  - `arc_of_two_wall_pairs`, blocked by the guard, is a known red like the corpus's seven guard-blocked cells: its sound
    row asserts the correct result, and a note names it. If its input is a jitter, it joins
    `ISSUE-holed-jitter-unsound.md`; otherwise a short note of its own.
  - The committed indexes' runtime line moves from `win32 x64` to `linux x64`: accepted under SSC.D528, as `check` sets
    that line aside.
  - Receipt 1f86160fca45. Then both reviewers, then the last sweep of node 8.
- **679. The user, 2026-12-27: The user, 2026-12-27: node 16's spec, `godot-package-decisions.md` with its 65 decisions
  and the lead's precision wording, is approved.** The user's words: "Godot spec also approved."
  - The lead reads the approval as taking the nine questions as recommended, as the user did for node 19's (SSC.D677)
    and as the lead recommended each: the `StraightSkeleton` class prefix; `PackedFloat64Array` with `Vector2`
    converters; a malformed call as a Godot argument error; the API dump generated; the 93 roster cases and one input
    per refusal kind; `godot check` outside `verify`; Windows Godot as the official 4.4.1-stable win64 release checked
    against its SHA-512 at a path the user names; the MSVC runtime linked statically with `APPDATA` and `LOCALAPPDATA`
    kept in the build folder; one addon holding both platforms. The user may correct this reading.
  - The precision wording (decisions 20 and 23): Godot's default build is single-precision in its vector types only; the
    boundary carries doubles; `to_coordinates` widens exactly and `to_points` is the caller's one rounding.
  - Node 16 can now be worked as a yielding track (SSC.D592); it closes here on Linux and node 17 verifies it on the
    user's Windows host (SSC.D676).
- **680. E2 and H16's first review cycle: seven findings, ruled; safety's F1 and the style review's four are upheld, and
  safety's two unconfirmed are settled by amending proof 12, not by new rows.**
  - Safety F1, upheld: the straight-bisector five's rows also run `find_crossing_arcs`, as `exhibits_seed_795`'s does,
    since their note's correct result includes no crossing or overlapping arc and `find_unsoundness` does not check
    that.
  - Safety F2, ruled: `holed_exhibits_fuzz_139`, refused by name in upstream's record, keeps its known-red sound row and
    takes no `skeleton.holed.refused` row. Its note records that refusal as upstream's defect, so a refused row would
    pin wrong output, which CLAUDE.md forbids. Proof 12's rule is amended: a case refused by name takes a refused row
    instead of a sound row unless an issue note records the refusal as a defect, in which case its sound row asserts the
    correct result and is red. The six branch cases and `grid_523` and `grid_1977` have no such note.
  - Safety F3, ruled: holed demo rows stay corpus-only (SSC.D664), matching the single-loop demo rows; proof 12 is
    amended to say "the corpus's holed green step rows".
  - Style: `committed_solve_count` derived from the family roster rather than written twice, and the three notes'
    duplicated or stale sentences made one.
- **681. E2 and H16's revision e758bb3 closes their review, and node 8's last sweep runs on it: `check`, `verify` on the
  three closing presets, and `tooling`.**
  - `verify`, not `verify all`: E1, E2 and H16 change no guard, environment check, flag, preset or toolchain pin, and
    the stack under them passed `verify all` at a777aa1 (SSC.F206). `tooling` runs because the branch joins E1's oracle
    changes to the stack for the first time.
  - The baseline is SSC.F206: 13,445 passed and 102 known reds; the branch adds 182 rows less the six sound rows moved
    to refused rows, and known reds for the straight-bisector five, the weighted three and `arc_of_two_wall_pairs`.
    Parity is expected at `1245 equal 1244 excused 1`.
  - On its pass the branch merges into the arc and node 8 is complete, its exit closing on this Linux sweep (SSC.D617).
- **682. The user, 2026-12-27: The user, 2026-12-27: node 10 starts now (the probe of SSC.F126 and G6 to G8), and node
  10's and node 11's language is set aside from urban planning: no name in their specs, code or data couples the problem
  to streets.** The user's words: "Yes, though give the earlier discussion we want to set aside language that directly
  couples the problem space to urban planning."
  - Geometry and the tree speak of walls, faces, strips, runs, groups and depths. `street_runs`,
    `same_street_predicate`, `same_logical_street`, `strip_frontage` and `frontage` take neutral geometric names, which
    a spec amendment proposes and the lead approves; decision 1's ownership table keeps upstream's names beside them so
    the port stays traceable.
  - Parcels, node 15, keeps its domain by scope, as the optional land-use target (scope 12, SSC.D645); the ruling binds
    Core and Geometry. The user may widen it.
  - The renames in merged code (`strip.h`, `strip_options.h`, the pun checks) and in the geometry data's format words
    ride with G0, which already rewrites `strip_options.h` and regenerates the geometry vectors. G8 is written after the
    amendment, with its new name; the probe, G6 and G7 use none of these words and start now.
- **683. Node 10's first wave after G3 is dispatched: the SSC.F126 probe (read-only), G6 and G7 (one implementer each,
  on `feature/node10-g6` and `feature/node10-g7` cut from the arc at 4896107), and the neutral-names amendment of
  SSC.D682 on `docs/geometry-neutral-names`.**
  - G6 and G7 depend on G1 and G2 alone, both merged, and may be written alongside each other (node10-offsets-units.md).
    They use no word that SSC.D682 renames, and take no urban word in any new name or comment.
  - G8 waits for the names amendment; G4 waits for the probe (SSC.D619); G0 follows node 8's merge, since both rewrite
    `tests/oracle`'s indexes.
  - These drafts are yielding to node 8's last sweep: no node 10 build runs before node 8 closes. G12 and G13 are
    written after the porch correction's excusals are known.
- **684. G4, node times, is dispatched on `feature/node10-g4` cut from the arc at 107113a, SSC.F207 having settled the
  probe SSC.D619 placed before it: G4 adds nothing for SSC.F126.** It is written alongside G6 and G7 and yields to node
  8's last sweep as they do (SSC.D683); it uses no word that SSC.D682 renames.
- **685. The neutral names of SSC.D682 are approved as proposed, 12192b2 on `docs/geometry-neutral-names`, and merge
  into the arc; and `strip_index` stays public, moving from `strip_options.h` to `strip.h`, against SSC.D647's
  withdrawal of it with the corner types.**
  - The mapping: `street_runs` to `wall_runs` (G8 "Wall runs"), `street_run` to `wall_run`, `same_street_predicate` to
    `same_run_predicate`, `same_logical_street` to `same_run`, `strip_frontage` and `frontage` to `strip_wall_path` and
    `wall_path`, the data words `street_calls` and `strip_frontage` to `same_run_calls` and `strip_wall_path`, "the
    strips of a block" to "of a region". Upstream's names stand beside them in offsets-faces decision 1.
  - `strip_index`: node 11's `segment_region` names it (recursive-subdivision §1), so it is no corner type; withdrawing
    it with them was the spec amendment's error, found by the names editor. G0 moves it rather than deleting it.
  - G0 also carries the renames in merged code and data the amendment lists, `tests/geometry_measure_tests.cpp` among
    them, and every geometry digest changes with the record words; G11 is written with the new words.
- **686. G8 is written to the roster, with `group_runs` taking `same_run_predicate`, and so depends on G0: it builds
  only once G0 has merged into its branch.** (b), spelling the `std::function` in `wall_runs.h`, would depart from the
  approved declaration to dodge an order of merges; G0 comes straight after node 8's merge, so the wait is short. The
  private `wall_length` and `interior_angle` of `wall_runs.h` stand beside the public ones until G0 deletes those.
- **687. The user, 2026-12-27: The user, 2026-12-27: once node 8 merges, the viewer is built and checked from the arc's
  head as the session's milestone: holed input solving in the window.** The user's words: "Leave node 8 to merge, then
  update the viewer demo build. That will be a good milestone." The lead queues `viewer check` on the merged head in a
  worktree of its own, after node 8's last sweep, and hands the user the `viewer run` line for a holed case.
- **688. G6's draft, 072eeae on `feature/node10-g6`, goes to review, and the units doc is amended to drop its two
  unreachable fallback rows.** Receipt 1f86160fca45.
  - "A node with no neighbour" and "an arrival missing from the neighbour list" cannot happen on a graph that passes
    `check_graph_shape`, which `trace_face` assumes: every link is added both ways, and upstream throws them only for a
    node id out of range, which that check refuses. A test seam to reach them would test a state the public path cannot
    make.
  - The one branch that handles both, `find_next_neighbour` returning nothing, stays as upstream's defence, with no row;
    the units doc says why.
  - Upheld readings: the far end taken from the arrival when the walk turns back (SF.R5, a declared sample adaptation: a
    walked edge is never a self-loop); upstream's out-of-range guard not ported; the turn raised up to twice, with the
    units doc's "at most once" corrected, since −pi and pi reach a difference of −2 pi.
- **689. G4's draft, 8d4fa05 on `feature/node10-g4`, goes to review with its readings upheld but for the two `_nan`
  rows, which are dropped, and the NaN path becomes an open item.**
  - Upheld: the shape check's 31 corruption rows shared through `tests/geometry_shape_rows.h`; the two extra
    public-entry rows; the extent refusal of SSC.D613 left to its own unit; the environment check changed by G4's probe,
    so its build closes on `verify all`.
  - The `_nan` rows pin upstream's NaN outcome, reachable only through a hand-built result with a weight of 0, which the
    shape check accepts. A NaN node time would reach a public double, against scope 47, so pinning it would pin output
    that may be wrong. Whether `check_graph_shape` should refuse a non-positive weight, or the entry refuse otherwise,
    is put to the next notes pass, with no row meanwhile.
  - Receipt 1f86160fca45.
- **690. G8's draft, 960b581 on `feature/node10-g8`, goes to review with its readings upheld; it will not compile until
  G0 lands (SSC.D686), at the nine lines it names.** Receipt 1f86160fca45.
  - Upheld: the `> 0` floor guard inside `merge_short_runs`, shown by a NaN floor, so G10 calls it whenever
    `min_edge_length` is present and never repeats the test; a loop count `<= 0` giving no run, as the tiling check
    refuses a negative count first; one pun-check file per feature, as G2 has.
  - G6 and G8 both found the units doc's "the raise runs at most once" false: at a difference of exactly −2 pi, which
    signed zeros reach, it runs twice. The doc is corrected in both places when G6's or G8's revision touches it, and
    upstream's `while` stands.
  - G6's style review proposes one shared helper for the turn wrap that G6 and G7 each write; it is ruled when G7's
    draft returns.
- **691. G7's draft, 3af9f7c on `feature/node10-g7`, goes to review; its two unreachable rows are dropped from the units
  doc, and the turn wraps of G6, G7 and G8 are not consolidated.** Receipt 1f86160fca45.
  - The zero-span crossing and the closed walk of fewer than three vertices cannot be reached: `clip_face` asks for a
    crossing only across the depth, and cancellation never leaves a two-vertex loop. As with G6's (SSC.D688), no test
    seam, and the doc says why.
  - The turn wraps: G6's `raise_turn` ports `nextByAngle`'s raise into (0, 2 pi], G7's `wrap_turn_delta` the stitch's
    raise and lower, and G8's the interior angle's. They are near-twins over different upstream functions with different
    ranges, so consolidating them risks a bit at the edges; each keeps its own upstream's loop, as the units doc's rule
    keeps near-twins apart (seam S23's precedent). G6's style finding F1 is declined for that reason, and G7's note that
    G8 should reuse `wrap_turn_delta` likewise.
  - Upheld: one pun-check file per feature; crossings worked from decision 30's formula with bits chosen to fail from
    the higher node.
- **692. G6's first review cycle: 16 findings, the safety review's four upheld and the style review's twelve upheld but
  F1, declined by SSC.D691; its unconfirmed F11 is upheld; to a fresh reviser.**
  - Safety: `trace_face`'s precondition names `wall` below `num_exterior_nodes`, and the waiver's reason says so (F1);
    rows close at the walk's bound and one step past it (F2); rows for a turn of exactly 0 and of −2 pi (F3); rows for a
    target-less or self-loop edge naming the wall, and in the adjacency (F4), since both can occur on a graph that
    passes `check_graph_shape`.
  - Style F11, upheld: the file-scope types `neighbour` and `adjacency` take specific names, as a type cannot coexist by
    overload in the unity build.
  - The safety review re-derived all 14 expected faces independently and found each walk matching upstream step for
    step.
  - The units doc's "the raise runs at most once" is corrected here (SSC.D690).
- **693. G4's first review cycle: 10 findings; all upheld, the safety review's unconfirmed F1 as an open item beside
  SSC.D689's, not a row; to a fresh reviser.**
  - Safety F1: a finite positive weight down to 2^-1074 passes the shape check and gives an infinite node time. It is
    the same question as SSC.D689's non-positive weight, which the shape check admits for a hand-built result but the
    solve's weight rules would refuse, so the open item widens to "a weight the solve would refuse" and one ruling
    answers both.
  - Safety F2 to F4: rows for the order of `complete` before shape, the set boundary at exactly the tolerance and
    chaining from the set's last value, and exterior nodes kept out of the partition.
  - Style F1, upheld: G4's `make_offset_key` and G7's `make_coordinate_key` encode one rule, a double as a map key with
    +0 and −0 as one and every NaN as one; unlike the turn wraps of SSC.D691 they are identical, so one internal helper
    holds it, written in G4 and adopted by G7 when the two stack. Style F2 to F6 as reported.
  - The safety review found no divergence from upstream in arithmetic or order, and every hand-worked row right.
- **694. G8's first review cycle: 22 findings ruled; all upheld but the turn wrap, declined by SSC.D691, and the two
  that share G6's helpers, which are carried out when G6 and G8 stack; both unconfirmed style findings upheld; to a
  fresh reviser.**
  - Safety F1: a length row whose operands make `compute_hypotenuse` and `compute_hypotenuse_slow` differ by an ulp, so
    decision 33's slow form is pinned. Safety F2: `wall_runs.h` states `merge_short_runs`' precondition, runs as
    `group_runs` returns them.
  - The direction between two nodes and a wall's end node are G6's (`measure_direction`, the exterior target read); G8
    adopts them when node 10's units are stacked, not now, since G6 is under revision. One waiver then covers the target
    read.
  - The rest as reported, the dead tail in `split_loop_runs` and `find_first_run_start` removed, lengths carried with
    their runs, the scenes moved into `tests/geometry_scenes`, and the row that cannot see a call made able to.
- **695. G7's first review cycle: 12 findings, all upheld but the style review's key-helper finding, which G7 meets by
  adopting G4's helper at the stack (SSC.D693); to a fresh reviser.**
  - Safety F1, the units doc's "at most once each way" for the stitch, is the correction already owed by SSC.D690, made
    in G6's revision. Safety F2: the pinch row lists the sharpest target second, so "take the first" fails it. Safety
    F3: a union row with a NaN delta beside a finite one at a branch.
  - Style: one pass over the live segments for sources and targets, a named struct for a segment's ends, the
    empty-optional case split, the cache's member renamed, the long lambda named, `ring_points` and `expected_ring` not
    redeclared, and the restating comment dropped.
  - The safety review re-derived both crossing bits without fused multiply-add and found every operation faithful to
    upstream.
- **696. G4's revision 8569a2b closes its review, and the reviser's rebuttal of style F3 is upheld against SSC.D693: the
  nearest-member search stays a loop, as offsets-faces decision 46 (and single-loop 47) forbids a standard algorithm
  that compares a double; SSC.D693 upheld F3 without that rule in view.** The shared key helper is
  `make_same_value_zero_key` in `solver/src/same_value_zero_key.h`, named for the rule a JavaScript Map keys by, keying
  by bit pattern and comparing no double. Receipt 1f86160fca45.
- **697. Node 8 is complete: E1, E2 and H16 merge into the arc at b7dea8b on SSC.F208, node 8's two specs are marked
  completed, and the roadmap says so.** Its exit closes on this Linux sweep (SSC.D617), with no Opus audit before `main`
  (SSC.D631).
  - Every holed case of the corpus and the families solves and matches upstream by bits; the holed defects upstream
    shares are reds on issue notes, each asserting the correct result.
  - Next, by SSC.D687: the viewer is built and checked on the merged head. Then the porch correction (SSC.D601) and G0,
    with node 10's reviewed units stacked on G0.
- **698. G8's revision 4d24689 closes its review: all 22 findings answered, the three rebuttals by SSC.D691 and
  SSC.D694; the empty-predicate row meets SSC.D694 since any call of the empty `std::function` throws or aborts, which
  the row reports as a failure.** It still compiles only after G0 (SSC.D686). Receipt 1f86160fca45.
- **699. G6's revision b74511b closes its review (15 fixed, style F1 declined by SSC.D691), and G0 is dispatched now
  that node 8 has merged; node 10's four reviewed units then stack on G0 with one integration unit and one
  `verify all`.**
  - G0, on `feature/node10-g0` from the arc's head: the corner correction's merged code and data removed (SSC.D647), the
    neutral renames in code and data (SSC.D685), `strip_index` moved to `strip.h`, and the geometry vectors regenerated
    by `dev.py oracle export` on Linux.
  - The stack, in order on G0: G4, G6, G7, G8. Its integration unit carries what review deferred to it: G7 adopts
    `make_same_value_zero_key` (SSC.D693), G8 adopts G6's `measure_direction` and target read with one waiver
    (SSC.D694), the units doc drops G7's two unreachable rows (SSC.D691) and takes one wording of the raise correction
    where G6 and G8 both made it. `verify all`, as G4 to G8 change the environment check.
  - Receipt 1f86160fca45 for G6.
- **700. G0's first implementer was interrupted before it committed or reported; a second continues from its uncommitted
  work in `Saved/worktrees/node10-g0` and its working note, discarding nothing.** The work on disk: the public header
  and changelog edits, nine exporter files and a regenerated `tests/oracle/geometry/`. The second implementer checks the
  unit's two lists against that diff, finishes what is missing, confirms that only geometry data moved, and commits.
- **701. The user, 2026-12-27: The user, 2026-12-27: the Godot and Bevy packages start now as yielding tracks
  (SSC.D592), written and reviewed in parallel with node 10, each building only when the verifier is free between the
  frontier's sweeps.** The user chose option 1 over waiting for node 10's stack. Each starts with its spec's Core slice
  on its own branch from the arc's head: `feature/node16-godot-core` and `feature/node19-bevy-core`. An implementer that
  finds its slice too large for one draft stops and proposes a split rather than guessing one. Godot's lock entry, which
  re-provisions and so needs `verify all`, lands between sweeps.
- **702. Node 19's Core slice splits into three units as its implementer proposed: B1 the interface (crate, `build.rs`,
  C shim, `ffi.rs`, Rust surface, plugin, lock, changelog; decisions 1–41, 52, 58–60, 64–66), B2 the operation
  (`dev.py bevy` and its tooling; 42–51, 62), B3 the oracle (the oracle package, blank project and their rows; 53–57,
  61, 63, 75).**
  - The spike covers far less than assumed (only `canonicalise_for_solve` and some primitives), so the slice is about
    3,500 to 4,000 new lines.
  - Order: B1 first; then B2 and B3 written in parallel, B3 on B1's branch. Nothing of node 19 builds before B2 lands,
    as decision 43 forbids an agent calling `cargo` itself.
  - `bevy`'s blank-project stage arrives with B3; until then B2's `bevy` has no such stage rather than ending
    `INCOMPLETE`.
- **703. Node 16's Core slice splits into four units as its implementer proposed: N1 the outcome bits and native side
  (hex bytes in `list_outcome_bits`, `skeleton_solver_package_bits`, the refusal inputs), N2 the lock and provisioning
  (the `gomodule` kind and godot-cpp's lock line), N3 the extension and its build, N4 `dev.py godot check`. N1 is
  written now.**
  - N2 re-provisions every operation and asks `verify all`, so it lands as its own commit between the frontier's sweeps,
    when the lead schedules it (decision 46). N3 may be written before N2 lands; it builds after.
  - N1 touches `list_outcome_bits`, a frontier test helper, whose only caller compares two in-memory lists, so no golden
    moves; it builds in the existing presets.
  - Its questions: the implementer may fetch godot-cpp's archive from the Go proxy and run `/opt/godot`'s API dump into
    scratch, with the XDG directories redirected, to copy the notices verbatim; and the API dump is `godot check`'s,
    into `build/<preset>/godot_api/` before configuring, not CMake's at configure time.
- **704. B1's three questions ruled: the enum round trip is a `#[cfg(test)]` unit test inside `src/ffi.rs`, not public
  API; the environment proof's `asm!` stays `unsafe` in its test file; the oracle member and dev-dependency arrive with
  B3.**
  - Q1: neither option offered. A Rust unit test in the private module sees the counts and conversions with no new
    public item, where (a) would add API for a test and (b) would expose `ffi`. The spec is amended: decision 59's enum
    round trip moves from `interface.rs` into `ffi.rs`'s test module, and every Rust test still takes a manifest line.
  - Q2: decision 72 ("`unsafe` only in `src/ffi.rs`") reads as the crate's source, not its tests; Rust has no safe way
    to set MXCSR, and a shim helper for it would be a test seam. Each of the test's two `asm!` blocks carries a SAFETY
    line.
  - Q3: B1's `Cargo.toml` omits the `oracle` member and `skeleton_solver_bevy_oracle`; B3 adds both with its lock
    update.
- **705. B1 adds no manifest line: B2 adds node 19's Rust rows, `skeleton.bevy.lib.every_c_enum_value_converts_and_back`
  among them, with its change to the judging; and decision 40 ("no `#[cfg(test)]` in the library") is amended to name
  `ffi.rs`'s test module as its one exception (SSC.D704).** Today the judging runs every manifest line in the C++ suites
  and fails on a line no executable holds, so a `skeleton.bevy` line before B2 would fail every preset.
- **706. The user, 2026-12-27: The user, 2026-12-27: recursion, node 11, leaves the parity milestone: it is built after
  node 14's hardening, against this repository's own invariants, with upstream's trees compared by report and never as a
  gate; node 12 no longer includes trees.** The user's words: "cut recursion (n11) from the parity at n12. Revisit it
  after the hardening. We've already found new bugs that weren't known in the upstream Typescript, and I'd like to
  prioritize towards clearing node 12, so we have freedom to simpler correct defects and test on the establish intrinsic
  invariants." Then, on the lead's terms: "Yes, agree."
  - The reasons: recursion feeds output back as input, so tree parity would reproduce each upstream defect at every
    level; after node 12 defects are corrected here directly; node 11's C++, its 3.5 MB tree data and parity's tree half
    leave the critical path.
  - Kept: node 10 stays in parity, as its layer is solved one level at a time; the self-contact check stays before node
    12 for its own worth, roots included, no longer as node 11's gate.
  - Deferred: the export of upstream's trees as a reference corpus, not written now; node 11's spec decides it when the
    node is taken up.
  - Node 11's exit becomes this library's invariants over the rosters and depth fractions, with a report against
    upstream; the demos' tree view waits with it. Its approved specs are amended to say so, and the roadmap orders it
    after node 14.
- **707. The user, 2026-12-27: The user, 2026-12-27: session 16 closes only once every running delegate has wound down;
  no new unit is dispatched meanwhile.** The user's words: "No, we need to await all the delegates to wind down."
  Running at the word: G0's second implementer, Bevy B1, Godot N1 and the node 11 spec editor. Each one's return is
  ruled and recorded as it lands, §4 is rewritten to match, and the session closes after the last.
- **708. The node 11 spec amendment for SSC.D706, 998ea60 on `docs/node11-after-parity`, is approved and merged: node
  11's two specs, scope 9, 26 and 48, and the core index now hold recursion to this library's invariants, with
  upstream's trees as a report.**
  - The proof's evidence is its decision 18's invariants, with the added bullet that a child's region equals its
    parent's strip or ring by bits, recursion 35, and 45's byte-identical pictures; its decisions 1 to 11, 14 and 15 are
    deferred, and 21 to 25 describe a report.
  - Six questions are left in the proof's new §5 for when the node is taken up: the report corpus's export,
    cross-platform agreement of whole trees (this library's own reviewed tree goldens, scope 49, being the candidate), a
    containment invariant and its tolerance, the exhibits' inputs without the export, how the report reads DIFF-17's
    unit-space strips, and whether node 11 cures or records the root floor.
  - Offsets-faces' "bit for bit, as recursion needs" stands, as node 10 stays in parity.
- **709. Godot N1, ce6933b on `feature/node16-godot-core`, is drafted and unbuilt, and awaits both reviewers in session
  17 (nothing new launches now, SSC.D707); its three questions are ruled.** Receipt 1f86160fca45.
  - Its edits outside the stated boundary stand: the `skeleton.package_bits` suite of 27 rows, which gives every new
    path a test, and `Scripts/lint_tidy.py`'s new definition with its tooling test, without which lint fails.
  - `non_finite_vertex` gains a refusal input in N1's revision: a `PackedFloat64Array` carries NaN, so a GDScript caller
    can reach that refusal. `input_too_large` and `unsupported_floating_point_environment` stay without one.
  - The transcript shape binds N4: one entry per line then `end` on both sides, with winding `-` read as `normalise`.
  - Its 12 refusal inputs are transcribed from boundary-corpus records held green to their kinds, which decision 55's
    "hand-written" admits.
- **710. G0 is carried by its second implementer, now measuring e307f9c; the first has stopped and takes no further
  part.** Its report is the unit's, and SSC.F210's comparison stands as an independent check of the export. The dropped
  `strip_wall_path` comment is a review point.
- **711. B1's shim lint: option (B). The C ABI stays, the header is written as C++ alone (functions `extern "C"` and
  `noexcept`, plain structs, `enum class ... : std::int32_t` with a `count`, `inline constexpr` for the absent value),
  adapting §1's surface under SF.R4; decision 52's raw-pointer exemption and the like exemption for value parameters of
  the C functions are implemented in lint for `bindings/bevy/shim/`, with about three function-size waivers for the
  spec's own signatures.**
  - No C compiler needs the header: Rust declares the interface itself. Layout and bits seen from Rust are unchanged.
    The suppressing pragmas go.
  - Decision 16's "a missing enumerator is an error" moves to B2: `bevy` passes `-Werror=switch` (`/we4062` on Windows)
    through cc's standard `CXXFLAGS`, which is the operation's flag, not a crate flag (decisions 38, 43).
  - Criterion 70 fails as measured: header 273, shim 671 and `ffi.rs` 615 non-blank lines, 1,559 against 1,200, and (B)
    brings the header to about 230, still over. By decision 76 this goes to the user before node 19 goes further; B1
    commits as a draft meanwhile.
- **712. G0 is committed at e307f9c on `feature/node10-g0` and measured by its implementer: `oracle check` PASS (194 of
  194), `check` PASS, and filtered `linux_gcc` runs of `skeleton.geometry` (150), `skeleton.oracle_reader` (1,819),
  `skeleton.pun_check` (12) and `skeleton.boundary` (1,645), all green. It goes to both reviewers in session 17, then
  heads node 10's stack.**
  - The export moved 1,036 geometry files and nothing else in `tests/oracle`, confirmed by both implementers
    independently (SSC.F210). No removed or renamed name survives outside `Notes/`, the data and the changelog's record
    of the removal, but upstream's own spellings where the exporter reads upstream.
  - These runs are the implementer's; the stack's `verify all` is the unit's verification.
- **713. Bevy B1 is committed at 7d08700 on `feature/node19-bevy-core`, unbuilt, and criterion 70 fails at 1,530
  non-blank lines (header 232, shim 681, `ffi.rs` 617) against 1,200; node 19 stops there for the user's ruling
  (decision 76).** Receipt 1f86160fca45.
  - Upheld readings: the C record types named in UpperCamelCase of their full C names, as no `allow` may stand;
    plain-value foreign functions declared `safe fn`, every other call one per `unsafe` block with a SAFETY line;
    handles freed by a dropping wrapper, so a panic in conversion still frees them; the plugin test comparing outcomes
    by debug text, bit-exact but for NaN payloads.
  - Its lint changes (the shim's exemption, the shared host-call test moved into `lint_scopes.py`, three waivers) and
    their tests stand with SSC.D711; the spec is marked implementing and amended for SSC.D704, SSC.D705 and SSC.D711.
  - The lead's recommendation to the user: a review aimed at what to cut, then raise the bound if nothing real is found.

## Findings

- **F200. No package mirror reachable here serves Node 24.6.0 in a form traceable to nodejs.org; the one candidate is
  npm's `node-linux-x64@24.6.0`, a repack of the official tarball, whose binary reports v24.6.0 but is vouched for by
  the npm registry alone.** (the oracle runtime implementer, read-only probe of the mirrors, 2026-12-27)
  - nodejs.org, npmmirror and unofficial-builds are unreachable; conda-forge and PyPI skip 24.6.0 and build from source.
  - The repack's tarball SHA-256 is `de075dd8665a3cb2565fbd6cb8cdbe42d8402fbe1cdbbd128351e4254a3dc869` and its
    `bin/node` SHA-256 is `e943ee9282bef08233665cb71cc57a9f5794bbe70a4822b38e60e394c15979e2`, matching the registry's
    integrity value.
  - TypeScript 5.9.3 from npm is sound: `lib/typescript.js` hashes to the pin's `COMPILER.sha256` in
    `tools/oracle/pins.mjs`.
  - The official binary could be hashed in WSL at the install of SSC.D260 and compared with the `bin/node` hash above.
    Until the user rules on the source, the runtime unit is held and nothing was committed.
- **F201. The parcel patent question reaches node 10's strips directly and node 11 through them: node 10 ports Vanegas
  et al.'s §4.2 strip decomposition whole, and node 11's segment children are those strips.** (the lead, reading
  upstream's strip-decomposition.ts at its checkout and the node 10 and 11 specs, 2026-12-27)
  - upstream's `strip-decomposition.ts` calls itself step one of the paper's §4.2: the inward offset, α-strips as
    clipped skeleton faces, grouping per logical street, and the β-strip corner rule by street length. Node 10 ports
    `computeStrips` and all it calls, `apply_corner_correction` included (offsets-faces 35 to 41).
  - Upstream injects the street policies, and its defaults merge and move nothing. The finest α-strips, clipped skeleton
    faces, are the core of the method all the same.
  - Node 11 calls `compute_strips` and makes one child per strip (recursive-subdivision 25, 28). Its residue rings come
    from offset rings, which are not the paper's.
  - The offset projection, offset rings, faces and measures of node 10 are not the paper's method, and nor are nodes 1
    to 9. If strips had to leave the MIT release, node 10 would split along that line, and node 11 would lose its
    segment children or move with strips: a design change for the user, not yet needed.
- **F202. Upstream's comment on `refuseUnsettledLayer` says that on one ring nothing there can fire, which is false: a
  one-ring layer with merges 4-5 and 5-6 at one moment and 5 splitting wall 2 on segment (6,7) reaches
  `split_meets_third_front` without the ring-count guard.** (H12's reviser and safety reviewer, reading upstream's
  algorithm-complex-cases.ts at its checkout, 2026-12-27) The port keeps upstream's guard and corrects the comment, and
  H12's row `layer.split_meeting_a_third_front_on_one_ring_is_resolved` holds it. It goes into the write-up for upstream
  beside the porch's (SSC.D602).
- **F203. An oracle export on Linux, with the provisioned Node 24.6.0 repack and TypeScript 5.9.3, equals the committed
  `tests/oracle` in all 4,051 files apart from the runtime line, so SSC.D528's condition is met and SSC.D633's repack
  behaves as the pin.** (the oracle runtime implementer's measurement on the Linux workspace, logs at
  Saved/worktrees/oracle-linux-runtime/Saved/oracle-check-linux.log, 2026-12-27) Measured first with a scratch
  `tools/oracle` relaxed on the platform alone (`diff -rq` exit 0; forward, reverse and `--jitless` determinism passed;
  1,071 cases proved), then by `dev.py oracle check` on f1bfa86 (self-tests 192 of 192, `oracle: PASS`). Upstream's
  checkout stayed at 6ae0121, clean, with no worktree added.
- **F204. A Linux `verify all` takes about 45 minutes, and a third of that is one single-threaded process:
  `skeleton_solver_parity` under `linux_clang_sanitised` runs about 20 minutes on one of 16 cores.** (the lead, reading
  Saved/evidence/session-15/verify/ and the running batch's processes, 2026-12-27) Session 15's check started at 15:17
  and its verify ended at 16:01. The H12 and H13 batch was at 35 minutes on its sixth preset's parity, so it is on pace,
  not stalled.
  - SSC.D641 and SSC.D643 over-asked: CLAUDE.md needs `verify all` only when a unit changes the guard, the environment
    check, a flag, a preset or a toolchain pin. A new source that does no floating-point arithmetic changes none of
    them, so `verify`, on three presets, would have closed the batch.
- **F205. The H12 and H13 batch at fa11b16 has one red outside the manifest, the same on all six Linux presets, and is
  otherwise as expected: H12's hand-built row `skeleton.solve_stages.layer.split_across_rings_joins_them` finds birth
  16's clockwise parent 0 where it expects 7 (tests/solve_stages_layer_tests.cpp:622).** (the verifier's record at
  fa11b16, Saved/worktrees/node8-h13/Saved/verify/node8-h12-h13/, checked by the lead, 2026-12-27)
  - `check` PASS with 0 findings; every preset 12,136 passed with exactly the manifest's 59 known reds and that one red;
    parity `850 equal 849 excused 1 awaiting 357` as the baseline; pictures PASS; `verify all` FAIL on that row alone.
  - The 357 holed rows of `single_loop_invariants_*`, which H13 turned from refusals into real solves, all pass: no NaN,
    no `-0`, no invariant broken.
  - The row's expectations were worked by hand (SSC.D636), while H13's safety review ran upstream on the same diamond
    through the driver and matched its child; so the row's expected parent is the first suspect, and the code the
    second.
- **F206. Node 8's solver stack at a777aa1 passes `verify all` on all six Linux presets: 13,445 passed with exactly the
  manifest's 102 known reds (59 before and H15's 43), parity `1207 equal 1206 excused 1` on the five presets that run
  it, pictures PASS, in 20.4 minutes against the last sweep's 54.** (the verifier's record at a777aa1,
  Saved/worktrees/node8-h15/Saved/verify/node8-stack/, its log's verdict lines read by the lead, 2026-12-27)
  - Every holed case of the corpus now solves and matches upstream bit for bit: parity compares 1,207 cases, the old 850
    and the 357 holed, and no holed case differs (proof 21). The one excusal is still `sort_regular_27 diff_67`.
  - Parity does not run on `linux_clang_sanitised` (SSC.D651), and no sanitizer report appears on that preset's suites.
  - The last batch's red, `split_across_rings_joins_them`, passes; no known red was cured or lost.
- **F207. No solve reaches `arrivalsShareMoment` with an infinite operand, and none can: the comparison sees only
  `layerWindow`'s output, which keeps every non-finite arrival out, in upstream and in the C++ alike.** (the SSC.F126
  probe, an instrumented upstream at 6ae0121 over the 1,071 corpus cases and 136 families, and a reading of the C++,
  2026-12-27; logs in the scratchpad's f126-probe/)
  - Over 1,207 solves, 357 holed, its 37,496 calls had no non-finite operand. `compareArrivals` met one infinite operand
    1,758 times in 46 cases, all from `collideEdges`' out-of-bounds check against a +Inf `maxOffset` bound born of a
    bisector parallel to a wall; each returns "earlier", so nothing is wrongly culled, and the C++
    (`mark_out_of_bounds`, `settle_max_offset`) matches.
  - The window guard: a finite best then ±Inf stops the window; a +Inf, -Inf or NaN first event compares NaN against
    itself and yields an empty window. So a layer whose earliest event is non-finite comes back empty rather than
    failing; no input reaches that, and overflow of `d·w` with finite operands was not proven impossible.
  - Node 10's G4 needs nothing for SSC.F126: it is a property of the function no solve can exercise, with no wrong
    output to test.
- **F208. Node 8's last units at e758bb3 pass `check`, `verify` and `tooling`: each closing preset passes 13,617 with
  exactly the manifest's 111 known reds, parity reads `1245 equal 1244 excused 1` on both presets that run it, pictures
  PASS, and `tooling` runs 858 with 92 skipped.** (the verifier's record at e758bb3,
  Saved/worktrees/node8-e2-h16/Saved/verify/node8-last/, its log's verdict lines read by the lead, 2026-12-27) Every
  holed family of the oracle matches upstream by bits. The sweep took 25.7 minutes, verify 16.0 of it.
- **F209. The viewer milestone of SSC.D687 holds: at 0af9141 `check` and `viewer check` pass, and the frame check draws
  the first holed roster case, `holed_holed_f1_turned_square`, as a complete skeleton around its hole.** (the verifier's
  record at 0af9141, Saved/worktrees/viewer-milestone/Saved/verify/viewer-milestone/, and the frame image read by the
  lead, 2026-12-27) The report panel reads "solved, complete"; the frame check's two headless frames are byte-identical,
  and the window's files lint clean. A user opens it with
  `python Scripts/dev.py viewer run holed_holed_f1_turned_square`.
- **F210. G0's first implementer was not dead when SSC.D700 handed the unit on: its export was still running, and it
  resumed after the second had committed e307f9c, so two implementers worked one worktree. It stopped without committing
  or building, and its independent export equals e307f9c's data byte for byte.** (G0's first implementer's late report
  and the worktree's history, read by the lead, 2026-12-27)
  - e307f9c, by the second implementer, holds the first's source edits and the regenerated data, less one comment on
    `strip_wall_path`.
  - From ba07263 only 1,036 `.geometry` files moved (95 roster and exhibit, 941 sweep), by 544 dropped corner and mitre
    queries, the two renamed words and 3,764 strips digest lines; the solve, boundary and numeric data, `sites.vectors`
    and every index are byte-identical, and no pin moved.
  - The lesson: "no report" from a background agent can mean it is waiting on its own long run, not that it is gone. A
    handover first checks for its live processes; SSC.D700 did not.
