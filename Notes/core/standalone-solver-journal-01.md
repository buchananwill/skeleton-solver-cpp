---
title: "Standalone Solver: Session 1 Journal"
type: workflow
area: core
status: active
date: 2026-12-17
record_of: [standalone-solver-vision.md, standalone-solver-roadmap.md, standalone-solver-scope-decisions.md]
---

# Standalone Solver: Session 1 Journal

**Superseded as head by [session 2](standalone-solver-journal-02.md),** closed at a hand-off at the end of session 1 on
2026-12-17 with decision 54 and finding F35. This was the arc's first session. Decisions start at 1 and findings at F1,
cited project-wide as SSC.D1 and SSC.F1.

## Reading order for a fresh context

1. **§2, §4 and §5 below,** then §3 before running any command.
2. **The approved plan:** standalone-solver-roadmap.md for the node in hand only. From
   standalone-solver-scope-decisions.md read the preamble and the decisions that bear on that node; its §1 rosters only
   when the public API is touched.
3. **standalone-solver-vision.md,** in full, before any planning.
4. **How the user steers this arc,** in one call:
   `python Scripts/journal.py show SSC.D10 SSC.D22 SSC.D25 SSC.D29 SSC.D31 SSC.D35 SSC.D38 SSC.D45 SSC.D50`.
5. **For node 1,** the spec at foundation-decisions.md if it exists, and `show SSC.D52 SSC.F21 SSC.F26 SSC.F34`.
6. **Do not read** this journal end to end, ue-src at all, the paper, upstream's journals, or the audit reports under
   Saved/ (node 2 alone needs those, a section at a time). Fetch any other entry by id.

## 1. The arc's charter

Convert the UE C++ straight-skeleton package into a standalone, MIT-licensed C++20 library with a host-free demo (SSC.D1
to SSC.D4). The vision is standalone-solver-vision.md, the scope is standalone-solver-scope-decisions.md and the route
is standalone-solver-roadmap.md, all beside this journal.

## 2. State as at bootstrap

**As handed off at the end of session 1, 2026-12-17.** A later session re-measures before relying on it.
- **Branch:** feature/standalone-solver, cut from main at d736cb1a25ec2c424a2dd15951fcfed7a25db315. Its head is session
  1's closing commit, which follows 160e249. main has only the bootstrap commit. There is no remote, and nothing is
  pushed or merged.
- **Plan:** the vision is active (SSC.D13), the roadmap approved with seventeen nodes (SSC.D31, node 13 added by SSC.D39
  and SSC.D40), and the scope spec approved with decisions 1 to 78 (SSC.D51).
- **Node 1:** its spec is committed as proposed, unread and unreviewed (SSC.D54, SSC.F35). No delegate is running.
- **Code:** none. There is no C++ build, test or gate, and the known-red list is empty because no suite exists.
- **Tooling:** the 129 Python tests passed at 24e3a77, and no script has changed since.
- **Upstream:** procedural-geometry-ideas at 206b78d9c5604c3f42eea67ad9ea30da7d26be00 on main, unchanged by this
  session. Its core suite measured 6,822 passed, 8 red by design and 10 skipped of 6,840 (SSC.F6).
- **Untracked and irreplaceable here:** ue-src (closed), Notes/Aichholzer_O.pdf, Saved/Audits/bootstrap (the audits and
  probes) and Saved/Audits/foundation-spec (node 1's probes).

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

1. **Bootstrap:** load arc-lead and standing-cpp-team (never standing-ue-team), run `journal.py brief`, check
   `git status`, then `journal.py open` for session 2.
2. **Read and review node 1's spec,** Notes/core/foundation-decisions.md, committed as proposed. Nobody but its writer
   has read it (SSC.D54). Review it against node 1's text and exit, the scope spec, low-entropy-design and SSC.D50
   (simple and readable first). Its probes are under Saved/Audits/foundation-spec.
3. **Rule on the five points in SSC.F35,** none of which session 1 ruled on. Judge whether each stays inside the
   approved scope: one that changes or falls short of an approved scope decision (points 1 to 3 bear on scope decisions
   18 and 28, and point 4 on 38, 46 and CT.R14) may be the user's. Then approve the spec under the roadmap rule as a
   numbered decision.
4. **Implement node 1 through the team:** write, both reviews, revise, then verify. Its suite takes over the all-pairs
   pun check kept at Saved/Audits/bootstrap/strong-types. The first dispatch is also the first real test of the cpp
   agents.
5. **Node 2 next:** from the bootstrap audits alone, then ask the user to move ue-src out of the working directory.
6. **A merge to main** needs the Opus audit, the gate at exactly the known-red list, and the user's agreement.

## 5. Open items

Waiting on the user, none of it blocking node 1:
- **A deny rule for ue-src** in the project settings was offered and is unanswered. Until it is taken up, the closure
  rests on instructions.
- **Further white papers to cite,** if there are any (SSC.D28, SSC.F29), and **further additions to the vision**
  (SSC.D13).
- **Push and publication:** never without the user's word. The repository will be public, so the first push publishes
  this journal and the whole history (SSC.D16).

For the lead:
1. **Reconcile the standing texts listed in SSC.F34,** CSAFE.R18 before node 5.
2. **Upstream's root-floor reconciliation package is recorded open,** and its four exhibits were not run (SSC.F22); node
   11 gives them issue notes and failing tests.
3. **Upstream defects found by the audits have no issue notes yet** (SSC.F11, SSC.F30). Node 2 writes them, from
   audit-parity.md §7 under Saved/.
4. **Node 17's spec** proposes computing a release's version bump by replaying the last tag's corpus and fuzz seeds
   (SSC.D49).
5. **Bit-exact parity is shown for primitives only,** on Windows x64, Linux x64 and emulated Linux ARM64 (SSC.F20),
   never yet for a whole solve in C++.
6. **The self-guard was measured on single-file probes only** (SSC.F26); node 1's spec writer was asked to measure
   headers and unity builds. The canary is not built.
7. **Audit findings are mostly the delegates' measurements:** the lead confirmed D1, D2 and D5 of SSC.F10 in the sources
   and not the rest.
8. **No build of SDL3, Dear ImGui or godot-cpp has been tried here** (SSC.F25, SSC.F28), godot-cpp's licence is
   unconfirmed, and parcel-method patents are unsearched.
9. **The cpp agents have never been test-dispatched** (SSC.D7), and the notes hook has only been seen to run when
   invoked directly.

## Decisions

- **1. The user, 2026-12-17: this repository converts the UE C++ straight-skeleton package into a generic, MIT-licensed
  C++ library, embeddable in UE or any other C++ host,** with the Manifold geometry library as the reference for the
  shape of such a project.
  - The core is self-contained and uses standard library types, behind an API stable enough to wrap in any host.
- **2. The user, 2026-12-17: the TypeScript solver is the upstream design and the safe source for logic; the C++ in
  ue-src is a proven version carrying baggage to eliminate.**
  - The C++ lacks the most recent TypeScript features.
  - **AMENDED by decision SSC.D29:** the TypeScript is upstream and the frontier until the parity milestone; from then
    this repository is the frontier.
- **3. The user, 2026-12-17: the lead and every delegate avoid reading Unreal Engine source as a reference,** to keep
  the package free of engine and licensing dependencies.
  - The gaps left in ue-src are deliberate.
- **4. The user, 2026-12-17: suggested: pin to C++20, and include a minimal rendering package so the algorithm can be
  demoed independently of any host.**
  - Skills and scripts are to be vendored from the PistePerfect project, with the journal script as a day-one tool.
- **5. ue-src stays untracked and is never committed until the user clears it for release.** Every file in it is headed
  "All Rights Reserved", and a commit would put that text in the history of a repository meant to be published under
  MIT.
  - It is ignored by .gitignore, so `git clean -x` would delete it and is never run here.
  - **AMENDED by decision SSC.D33:** no clearance is sought: ue-src is never committed, and the port is from the
    TypeScript.
- **6. the clean-room boundary of SSC.D3 is enforced in .claude/settings.json as well as in briefs.** The engine tree,
  Epic install trees, the ue-source-explorer agent and the ue-reference skill are denied.
  - A deny rule on Read does not govern every possible shell command, so the instruction still stands in CLAUDE.md and
    in each agent definition.
- **7. the arc's team is standing-cpp-team, with three project rulesets (CPS, CSAFE, CT) derived from the UE skills with
  the engine content removed.** The source skills cite engine internals by file and line, so they are unfit to vendor
  verbatim into this repository.
  - `journal.py verify --rules` reports 0 failures; the agents have not been test-dispatched.
  - Before publication the user rules on the machine path in .claude/settings.json and the host project's name in this
    journal.
  - **AMENDED by decision SSC.D8:** both publication items are ruled acceptable, so nothing is held for the user on
    them.
- **8. The user, 2026-12-17: naming Piste Perfect in this repository is fine, and proactively blocking the Epic source
  directory in the project settings is the correct approach.**
  - The machine path that the deny rule needs stays in the tracked .claude/settings.json.
  - The ruling covers the name. It does not clear the host project's code, assets or notes, or ue-src, for publication.
- **9. this repository follows the user's standing ruling for the C++ port (SSC.F8): a known defect gets an issue note
  and no test until it is cured.** CT.R11 as first drafted kept such tests failing, because the lead's brief omitted
  that ruling, and is corrected.
  - The parity suite pins upstream output only for fixtures that upstream holds correct, and for named refusals.
  - Known-defect fixtures are still exported, for an on-demand differential report that is not a test, so a porting
    divergence on them can be seen without enshrining the wrong answer.
  - **SUPERSEDED by decision SSC.D10:** the user keeps known-defect tests failing in this repository, so CT.R11's first
    draft was right in substance. The lead had applied a ruling made for the port inside Piste Perfect to a repository
    with different reasons, without asking.
- **10. The user, 2026-12-17: this repository keeps known-defect tests failing; BSA.D472, which left them out of the C++
  port's suite, does not apply here.**
  - The user's reason: part of the purpose of this project is to shrink the surface area to something that can be
    engineered to a higher standard, without the friction of millions of adjacent lines of code and 10k+ tests.
  - BSA.D266 and BSA.D336 stand here as they do upstream: a test is never green because it asserts a defect.
  - **AMENDED by decision SSC.D76:** The user allows a parity check, outside the tests, to hold bit agreement with
    upstream on answers known to be wrong until the milestone. The tests of those answers stay red.
- **11. known reds are held by name, so a red suite still catches a regression (following SSC.D10).**
  - Upstream's eight red-by-design tests are ported as failing tests. Its pinned defect signatures, including the seven
    known-defect fixtures and the known-failure suites, are restated as failing tests of the correct result or of the
    violated invariant, each with an issue note.
  - The parity suite still takes expected graphs only from fixtures upstream holds correct, and from named refusals,
    because an upstream graph known to be wrong cannot be an expectation. Known-defect fixtures are also exported for a
    differential report that is not a test, beside their failing tests.
  - A run is KNOWN RED when its failures are exactly the listed names. A new failure, and a listed test that passes, is
    skipped or disappears, each stop a merge until ruled on. The merge bar reads this in place of "suite green".
- **12. the lead proposes a port from the TypeScript, with ue-src closed to implementers and reviewers, for the user to
  rule on.** This departs from the user's word "convert" in method, so it is proposed in the scope spec and is not acted
  on until approved.
  - Reasons: the C++ is level with upstream (SSC.F9), so there is no frontier to merge into it; it differs under
    matching names (SSC.F10); and it carries engine material (SSC.F12), which a translation would carry into an MIT
    repository.
  - What is proven in the C++ is kept as decisions in the spec and as a difference register. If approved, ue-src needs
    no release clearance, because none of it is released.
- **13. The user, 2026-12-17: the vision's charter is correct, and the vision is active.**
  - The user has possible additions to it, still to be discussed, and is reading the roadmap next.
  - The ruling covers the vision alone: the scope spec and the roadmap remain proposed, and no first commit is yet
    agreed.
- **14. The user, 2026-12-17: the user has no access to a macOS ARM64 system at present,** and raised it against roadmap
  node 1, which had made that platform a required CI target.
- **15. the lead proposes that Linux ARM64 is the required ARM64 platform and that macOS is unsupported in the first
  release (following SSC.D14), for approval with the roadmap and the scope spec.**
  - A platform nobody on the project can debug is not a gate. A hosted macOS job reports without blocking, and macOS is
    promoted when someone can reproduce a failure on it.
  - The normalisation exponent becomes a table lookup (SSC.F16), so the core calls no platform transcendental function.
  - **AMENDED by decision SSC.D17:** there is no hosted job for now, so macOS is neither built nor tested, and Linux
    ARM64 becomes supported in node 10 under local emulation. The threshold table and macOS being unsupported stand.
- **16. The user, 2026-12-17: the GitHub repository will be public, and verification is local first: hosted CI runners
  are not yet budgeted.**
- **17. the lead proposes one local verification command as the merge gate (following SSC.D16), for approval with the
  roadmap.**
  - From node 1: Windows x64 under MSVC and clang, Linux x64 in WSL, an x64 run with FMA available, MSVC
    AddressSanitizer, and a scan of cross-compiled ARM64 object code for fused instructions.
  - In node 10: Linux ARM64 under QEMU, which is what promotes it to a supported platform.
  - Deferred until the user budgets for it: every hosted job, and with them any macOS build.
  - **AMENDED by decision SSC.D18:** Linux ARM64 and the sanitisers join the gate in node 1, where node 10 had them.
- **18. this repository builds with Visual Studio's clang and never the clang on PATH, and leaves the user's LLVM
  directory untouched (SSC.F21).** The clang on PATH is a host-specific fork without runtimes, and a library meant for
  any host is verified with a stock compiler.
  - Linux ARM64 under QEMU and the Windows and Linux sanitisers are measured working (SSC.F20, SSC.F21), so the proposed
    gate of SSC.D17 has them from node 1.
- **19. The user, 2026-12-17: the rest of the roadmap is mostly good, with two proposals to consider: recursive skeleton
  subdivision, and an open-source engine binding for the interactive demo.**
  - Recursive subdivision has never left the TypeScript. The user values it as a visual showpiece and as something that
    pushes the solver to its limits.
  - Godot, OGRE and O3DE are named as candidates, with the question of whether they are too heavy for a minimal demo.
- **20. the lead proposes recursive subdivision as roadmap node 12, and withdraws the unit-space deviation from the
  scope spec (SSC.F22, SSC.F23), for approval with both documents.**
  - Geometry follows upstream's coordinate space bit for bit. If unit space is better, upstream adopts it first, under
    the spec's own cure-upstream-first rule, which the withdrawn deviation broke.
  - Regions, trees and spines stay out, as the recursion driver does not use them.
  - **AMENDED by decision SSC.D29:** recursion is node 11 of the re-cut roadmap. Geometry follows upstream's space until
    the parity milestone, and unit space may then be adopted here by a recorded decision, without waiting on the
    TypeScript.
- **21. the lead proposes keeping raylib for the viewer and deferring engine bindings, with Godot the first candidate
  (SSC.F24).** A demo should need nothing installed beyond the toolchain.
  - A Godot binding's worth is as a second host: being MIT, it is one that agents may compile against and read, as they
    may not Unreal.
  - **AMENDED by decision SSC.D25:** the viewer uses SDL3 with Dear ImGui instead of raylib. Deferring engine bindings
    stands.
  - **AMENDED by decision SSC.D29:** engine packaging is in scope after parity, Godot first, and no longer deferred.
- **22. The user, 2026-12-17: Piste Perfect is a sibling of this project and not its upstream: this repository never
  waits on it to fix anything or to adopt features it lacks from the TypeScript.**
  - Effects on Piste Perfect are disregarded when this library's behaviour is decided.
- **23. The user, 2026-12-17: the lead's rendering proposals are accepted (SSC.D21 and scope decisions 36 to 38).**
  - The user then asked whether node 4 uses raylib, and whether SDL had been considered.
- **24. the lead recommends SDL3 with Dear ImGui in place of raylib for roadmap node 9 (SSC.F25), and changes nothing
  until the user rules,** because raylib is an accepted proposal (SSC.D23).
  - Node 4 is unaffected: it writes SVG with no rendering library, and its text now says so.
  - **AMENDED by decision SSC.D25:** the user ruled for SDL3 with Dear ImGui.
- **25. The user, 2026-12-17: the viewer uses SDL3 with Dear ImGui, and the repository is two layers: (1) the skeleton
  solver, depending only on the standard library, and (2) a proprietary, minimal renderer that lets the library be
  demoed and user-tested without heavyweight third-party code.**
  - Layer 2 depends strictly on layer 1 and never the reverse, so anyone using the library is free to vendor only layer
    1 without extra complexity.
  - The lead reads "proprietary" as written in-house, under the repository's MIT licence like the rest.
- **26. layer 1 is one directory, solver/, that works when copied alone and needs no compiler flag from its host
  (following SSC.D25 and SSC.F26).**
  - It guards its own floating point, refuses at compile time what it cannot guard and can detect, and refuses at run
    time, by a canary, contraction it could not prevent.
  - The local gate proves it by building a copy of solver/ by itself, with default flags and no network.
- **27. the lead proposes splitting the promise: determinism is permanent, and bit-exact agreement with the TypeScript
  is scaffolding that comes down when the port is proven (SSC.F27), for the user to rule on.** Nothing is edited until
  then, because it would change SSC.D2's standing of the TypeScript as the frontier.
  - Permanent: the same version, input and options give the same bits on every supported platform and compiler.
  - Until the parity milestone (Core, Geometry and recursion matching upstream, the end of node 12): scope decisions 19,
    21, 25 and 26 hold as written.
  - After it: the matching commit is tagged, C++ may lead with a recorded decision per change of output, expected
    results become reviewed goldens under the geometric invariants, and the TypeScript differential becomes a report
    instead of a gate. CT.R4 and scope decisions 19, 21, 25, 26 and 33 would be amended to say so.
  - Hardening (node 10) would move after the milestone, so that what it finds can be cured here.
- **28. The user, 2026-12-17: Shipborn Software Solutions owns the TypeScript, the user owns Shipborn, and the
  TypeScript was always intended to be MIT-licensed.**
  - Provenance, in the user's account: they wrote the core logic from publicly available white papers and have gradually
    expanded on it with AI.
  - The ruling covers the TypeScript. It does not clear ue-src, whose engine-internal comments (SSC.F12) are a question
    ownership does not answer.
- **29. The user, 2026-12-17: the parity promise is split as proposed in SSC.D27, and this repository becomes the
  frontier once it reaches parity with the TypeScript.**
  - The intention is then to replace the UE C++ port via a drop-in Plugin, as well as packaging for other engines such
    as Godot, which is probably the higher priority, being also open source.
  - **AMENDED by decision SSC.D602:** Parity is a minimum bar for correctness: an objective error in upstream may be
    corrected here before parity, as a registered correction that upstream can adopt. Where a difference is ambiguous,
    upstream is still followed.
- **30. the roadmap is re-cut for SSC.D29: parity milestone at node 12, hardening after it, then parcels, a Godot
  package, the first release and an Unreal plugin, for approval with the roadmap.**
  - Godot comes before the release, so that a real host has exercised the API before it is published, and before Unreal,
    as the user's higher priority and the one agents can verify. 1.0 waits for both packages, since it freezes the API.
  - Packages live in bindings/, depend on solver/ alone, and offer 64-bit coordinates where the host's vector type is
    32-bit.
  - "Drop-in Plugin" is read as a plugin installed by copying it into a project's Plugins folder that covers the port's
    capabilities, and not as source compatibility with the port's API. This is put to the user, because source
    compatibility would need the port's API recorded before node 2 retires ue-src.
  - **AMENDED by decision SSC.D31:** the user takes drop-in install and wraps Unreal outside this repository, so node 17
    and bindings/unreal are withdrawn.
- **31. The user, 2026-12-17: the roadmap is approved; "drop-in" means drop-in install (A); and the user will handle the
  UE Plugin wrapping separately, to avoid licensing issues.**
  - This repository only needs to concern itself with the code that will ultimately be vendored, with a clear versioning
    policy so any future updates are trackable downstream.
- **32. The user, 2026-12-17: permission to commit is given, and the original white paper, copied into the notes by the
  user, is cited by name and git-ignored.**
- **33. the plan follows SSC.D31: the Unreal plugin leaves the repository and the versioning policy arrives in node 1,
  in the scope spec for approval.**
  - The approved roadmap loses node 17 and has sixteen nodes. 1.0 is the user's ruling after the first release, and
    waits on no downstream wrapper.
  - The Godot package stays, as the user's higher priority (SSC.D29). The lead reads "only the code that will ultimately
    be vendored" as said of the UE wrapping, and tells the user so.
  - The versioning rule that matters downstream: a patch never changes output or API, and every change of output is
    listed in a changelog that travels inside solver/.
  - Roadmap approval settles the port method of SSC.D12, since node 2 retires ue-src and every later node works from the
    TypeScript.
  - **AMENDED by decision SSC.D42:** a change to solved output is major and not merely minor. A patch still changes
    neither output nor API.
- **34. The user, 2026-12-17: this repository uses snake_case, as is the norm in C++; PascalCase is a UE idiosyncrasy.**
  - It was the user's first change on reading the scope spec, made now to nip it in the bud before any code exists.
- **35. The user, 2026-12-17: the snake_case change to the spec and style rules goes to a Sonnet delegate, so that the
  lead's context is not spent on clerical work.**
- **36. snake_case (SSC.D34) is applied as the standard library applies it.**
  - snake_case: namespaces, types, concepts, functions, variables, parameters, members, enums and their values, files,
    include directories, CMake targets and executables. The root namespace is skeleton_solver, and the implementation
    namespace is detail, since private is a keyword.
  - Exceptions: macros stay prefixed SCREAMING_SNAKE_CASE (SKELETON_SOLVER_); template parameters are PascalCase, as in
    the standard library; names a host dictates, such as Godot class names, follow that host inside its binding only.
  - A private data member takes a trailing underscore, so it cannot collide with its accessor.
  - Two hazards come with lower case and get a rule each: a name must not be a common host's lower-case macro (check,
    verify, ensure, min, max, near, far, small, interface), and a member or variable sharing its type's name spells that
    type qualified.
  - Existing directories (Notes, Scripts), document prose and past journal entries are untouched.
  - **AMENDED by decision SSC.D38:** the trailing underscore marks a member that has earned being private. A collision
    with an accessor is no reason for it: it is a reason to question the design.
- **37. two points the snake_case delegate raised are ruled, completing SSC.D36.**
  - Conventionally upper-case repository documents and tool-dictated files keep their names: LICENSE, README.md,
    CHANGELOG.md, THIRD_PARTY_NOTICES.md, CMakeLists.txt.
  - File-local helpers go in detail::<file_name>_file inside the library's namespace, since in snake_case a namespace
    named for its file collides with the type that file declares.
- **38. The user, 2026-12-17: no OOP cargo culting in this repository: nothing is made private for the sake of
  encapsulation lip-service.**
  - If a data member has good reason to be private, its accessor must also explain itself, or it undermines the reason
    the member is private.
  - The trailing underscore of SSC.D36 is OK, but a member colliding with its accessor is a reason to question the
    design.
- **39. The user, 2026-12-17: scope decision 8 is approved, refusing self-intersection being fine as a boundary
  simplification, and the core module must include a normalization package so that users can sanitize their inputs
  without writing their own.**
  - The user uses "module" and "package" loosely here.
- **40. sanitisation is a separate, explicit call in core, built as a new roadmap node 13 just after parity (following
  SSC.D39); hardening, parcels, Godot and the release become nodes 14 to 17.**
  - It is not called by solve, so it cannot disturb parity. It is new work with no upstream, so it is judged by
    invariants and goldens, and hardening then fuzzes it.
  - It is named sanitise, because normalisation already names the unit-extent transform in the API.
  - The boundary it targets must be honest: the lead proposes adding self-contact and absent area to the solve's
    refusals as a deviation in scope decision 21 (SSC.F30), for the user to rule on with that decision.
  - Its algorithm, types and fill-rule default belong to node 13's spec.
  - **AMENDED by decision SSC.D41:** decision 21 was approved before the stricter door was shown to the user, so that
    door is no part of it and is not written into the spec. It is put to the user as a separate, eighth deviation.
- **41. The user, 2026-12-17: scope decision 21 is approved with its list of deviations.**
  - The list approved is the seven in the spec as committed at 4887d21.
- **42. The user, 2026-12-17: scope decision 57's meaning, by five examples of what a change costs.**
  - An input that caused a crash (an out-of-bounds access, say) now returns an output: minor.
  - A performance optimisation that moves no output: patch.
  - An input that was refused safely is now solved: minor.
  - Any change that results in the API not matching: major.
  - A change to the output of an input that was solved, even wrongly: major, because a user may have depended on the
    wrong output.
- **43. the lead puts the edge cases of SSC.D42 to the user as proposals, and writes none of them into the spec before
  the user rules.**
  - Solved means complete. From solved to refused, incomplete or crashing is major. From any failure to anything else is
    minor.
  - Output is every bit, numbering and order included, of Core, Geometry, Parcels and the sanitiser, and informational
    diagnostics with it. Detail strings are not output.
  - A change of default, a determinism fix that moves one platform's bits, a dropped platform or compiler, and a raised
    language standard are major. An added platform is minor.
  - API: fields, parameters, overloads, variant alternatives and reordering are major (SSC.F31). An appended enum value
    and a deprecation are minor, with callers told to keep a default branch.
  - The version covers solver/ alone. A release's level is computed by replaying the last tag's corpus and fuzz seeds
    against it, since "no output moves" is otherwise a belief.
  - **AMENDED by decision SSC.D49:** every case in the table put to the user is accepted and stands in the scope spec as
    decisions 69 to 78. Computing a release's bump by replay is left to node 17's spec.
- **44. The user, 2026-12-17: an eighth deviation is approved: the solve refuses, by name, an outline that touches
  itself or has no visible area (SSC.F30).**
  - **AMENDED by the user, 2026-12-24:** 2026-12-24, by SSC.D576: only a contact that pinches the inside stays refused,
    until its cure after parity; a contact that separates the outside is solved.
- **45. The user, 2026-12-17: open data structs do not mean blindness to strong-typing protections: accidental type-puns
  are avoided.**
  - The exception is ubiquitous conventions such as struct point {double x; double y;}, where the ordering is a
    mathematical universal.
  - The user agrees an inserted field can never be additive (case 10 of SSC.D43), and calls the lead's use of it against
    open structs something of a strawman. The rest of that table is not thereby ruled.
- **46. strong typing (SSC.D45) has one form: strong_value<Tag, Value>, an open struct with a public value, a defaulted
  default constructor and an explicit converting constructor (SSC.F33).** The constructor is the named need that CPS.R67
  asks for.
  - Within a struct, and within a parameter list, no field's value may brace-initialise another field of a different
    meaning. Where two would, the meanings get their own types: ids and indices by what they index, scalars by quantity,
    and two roles of one kind by role, wrapping that kind.
  - Exempt, as ubiquitous conventions: a point's (x, y), and a directed edge's (source, target), which are both node
    ids. The second is the lead's reading of the user's exception and is told to the user.
  - A field that can name two kinds of element is a std::variant of their ids, never a bare integer read by another
    field's value.
  - The scope spec's public roster is retyped to this, with no field added, dropped, renamed or reordered, and its
    compliance is proved by compile-time checks over every pair of fields.
  - **AMENDED by decision SSC.D48:** roles of a scalar wrap the double directly, and strong_value defaults equality.
- **47. The user, 2026-12-17: strong_value is approved as the strong-typing form ("this is what C++ is for"), and
  (source, target) is a universal convention, exempt like (x, y).**
  - This confirms the lead's reading in SSC.D46. The user asks that both ends be a node_id.
- **48. two amendments to SSC.D46 from reviewing the retyped roster.**
  - Two roles of one scalar quantity each wrap the double directly: perceptual_floor_length{1e-3}, and never
    perceptual_floor_length{unit_length{1e-3}}. The role alone stops the pun, and the inner type bought only a second
    .value. Roles of an id still wrap the id, so a parent yields an edge_id.
  - strong_value defaults operator==, since ids that cannot be compared would send every caller to .value. It gets no
    ordering and no arithmetic.
- **49. The user, 2026-12-17: the other versioning cases (1 to 9 and 11 to 14 of SSC.D43's table as put to the user) and
  scope decision 41, no macOS at first, are accepted.**
  - The table's fourteen cases are now all ruled, case 10 by SSC.D45. The replay that computes a release's bump was
    beside the table and is left to node 17's spec.
- **50. The user, 2026-12-17: code starts out simple and readable: strong typing is the baseline for robustness, and
  convenience or pretty accessors can be added later, as the library hardens.**
  - The .value.value of an id role is cleaned up then, and not now.
- **51. The user, 2026-12-17: the scope spec is approved, as committed at 3f02f49.**
  - With it, scope decision 2 takes effect: ue-src is closed to implementers and reviewers.
- **52. roadmap node 1 (foundation, with versioning) has no spec, so an Opus spec writer is dispatched for it, as
  standing-cpp-team's step 0.**
  - Its spec is returned proposed and unimplemented. The lead approves it under the roadmap rule, or puts to the user
    whatever exceeds the approved scope, a new third-party dependency included.
- **53. The user, 2026-12-17: session 1 wraps up with a hand-off, as its context budget is nearly spent (86%).**
- **54. The user, 2026-12-17: session 1 ends when node 1's spec writer finishes, and the lead neither reads nor approves
  that spec: both are better done in a fresh context.**
  - When the writer reports, session 1 only preserves its probes under Saved/Audits/foundation-spec, commits the spec as
    proposed and unreviewed, and records that it did.

## Findings

- **F1. The machine can build the project, but no CMake or Ninja is on PATH.** (measured by the lead, 2026-12-17)
  - Visual Studio 2022 17.14 supplies MSVC 14.44.35207, CMake 3.31.6 and Ninja under its own install directory.
  - LLVM supplies clang 19.1.7. An Ubuntu WSL2 distribution exists for a Linux check; its compilers are unmeasured.
- **F2. Epic documents C++20 as both Unreal's default and its minimum; the pages read do not show that it is the
  maximum.** (Epic, raylib and Manifold public documentation, read 2026-12-17) So the C++20 pin rests on compatibility
  with the default, not on a ceiling.
  - Epic's coding standard discourages structured bindings in engine-style code; that constrains a UE wrapper, not this
    core.
  - Manifold compiles with floating-point contraction off because contraction changes results. It has no required
    dependencies, a C binding beside the core, and no viewer in the library.
  - raylib is zlib-licensed and states no external dependencies; its latest release reads as 6.2. Its Windows CMake
    build is unverified here.
- **F3. C++ can match the TypeScript bit for bit through arithmetic and sqrt, and cannot through the platform's maths
  library.** (measured by the lead on 200,000 random inputs, node 24.6.0 against MSVC 19.44 and clang 19.1.7 on Windows
  x64, 2026-12-17)
  - sqrt and sqrt(x*x + y*y): 0 of 200,000 differ, under both compilers.
  - hypot: 75,892 differ, by up to 2 ulps. atan2: 35,640, by 1 ulp. sin: 5,102; cos: 5,612; acos: 1,888, each by 1 ulp.
  - Both compilers give identical figures, as both link the same C runtime. Linux and macOS are unmeasured.
- **F4. C++20 compiles and runs here under both MSVC, through the bundled CMake, and clang with exceptions and RTTI
  off.** (a toolchain probe in the scratchpad, 2026-12-17) The probe used std::span and std::bit_cast.
  - WSL Ubuntu has no g++, so GCC and Linux are unverified on this machine.
- **F5. The two inexact maths calls found in the core solver can both be reproduced exactly, so bit-exact parity with
  the TypeScript is a plausible contract for the core.** (measured by the lead, node 24.6.0 against clang 19.1.7 on
  Windows x64, 2026-12-17) It is shown for the primitives only, not for a whole solve.
  - A hypot that scales by the larger operand and sums the squares with Kahan compensation matched Math.hypot on
    1,000,169 of 1,000,169 cases, special values included.
  - floor-based round-half-up of std::log2 matched Math.round(Math.log2(x)) on 69,496 of 69,496 values around every
    power of two and every half-step boundary.
  - A search of the straight-skeleton directory for the inexact Math functions found atan2, sin, cos and log only in
    strip decomposition and parcel slicing, which layer over the solver.
  - Linux, macOS and ARM64 are unmeasured.
- **F6. Upstream at 206b78d measures 6,822 passed, 8 failed and 10 skipped of 6,840 core tests.** (the oracle audit
  delegate, 2026-12-17)
  - The eight red are declared red by design: five in weighted-time-order.test.ts and three in
    straight-bisector.test.ts.
  - The upstream working tree was identical before and after the run.
- **F7. An external exporter can produce a full oracle from upstream without changing it, and nothing committed upstream
  can serve as one.** (the oracle audit delegate, 2026-12-17)
  - Corpus: 60 single-loop fixtures (53 clean, 7 known-defect), 12 weighted, 21 holed, plus 978 generated sweep cells
    (642 single, 336 holed).
  - Only the holed inputs exist as JSON. Solved graphs are pinned only by SHA-256 over 81 fixtures, which needs bit
    identity.
  - A scratchpad export built with esbuild from upstream src reproduced upstream's pins for a single-loop and a holed
    fixture and captured per-step state. Two runs were byte-identical.
  - It must build from src (dist is older than HEAD), refuse a dirty src, capture refusals by kind, and load fixture
    values rather than regenerate those built with sin and cos.
  - The Piste Perfect bridge script compares no solver output: it converts fixture text only.
  - Gaps upstream: middle step snapshots, refusal kinds, weighted single-loop graphs, strip and parcel golden values.
- **F8. The user has already ruled on defects in the C++ port's suite: red-by-design tests are left out, and left out
  means absent, not inverted.** (upstream journal entries BSA.D266, BSA.D336 and BSA.D472, read by the lead, 2026-12-17)
  - Upstream keeps its rule that a test is never green because it asserts a defect (BSA.D266, BSA.D336). The port does
    not carry the red tests (BSA.D472, 2026-11-19), writes no expected failure or pinned wrong answer, and does port the
    named guards with their green tests.
  - **AMENDED by decision SSC.D10:** it remains true of the port inside Piste Perfect and is no longer the rule for this
    repository.
- **F9. The C++ is level with upstream's skeleton algorithm: the premise in SSC.D2 that it lacks recent TypeScript
  solver features does not hold for this extract.** (the parity audit delegate's report, with the upstream history
  re-measured by the lead, 2026-12-17)
  - It carries the holed solver, wavefront links, face-closure acceptance, both tie-break stages, flat rings, the third
    front and the holed guard.
  - The lead measured: upstream's straight-skeleton directory is identical at 6e3ee95, 3e6f296 and HEAD 206b78d, the
    last commit touching it is c903386 of 2026-11-16, and no newer work on it is stashed or uncommitted.
  - Upstream's second hand-off describes a port with none of these features, and is stale about the port.
  - Absent from the C++: self-intersection decomposition and merge, the tree, spine, region and recursion layers,
    nesting grouping, the wavefront checker, debug helpers, legacy entries and an error model upstream marks as not for
    porting.
  - Upstream's recent work is in apps/building-shell, outside the skeleton.
  - The delegate died of context length after writing its report. The report is kept, untracked, at
    Saved/Audits/bootstrap/audit-parity.md.
- **F10. The C++ has defects and undeclared differences under matching names, so it cannot be translated on trust.**
  (the parity audit delegate; the first three read in both sources by the lead, 2026-12-17)
  - D1, a missed fix: segment intersection still uses absolute 1e-10 bars where upstream has had a derived bound and
    exact containment since 26f8b55. A bowed wall can pass as simple, and no existing fixture catches it.
  - D5: two predicates invert on NaN. With noiseFloor 0 and a repeated vertex, the delegate measured 357 of 837 mutated
    inputs changing topology.
  - D2: a shared-source pair is marked culled, and upstream does not mark it.
  - D3: upstream's throw became record-and-continue, so a failed step mutates the graph after its failure. The C++
    comment claiming otherwise is false.
  - H1: the floating-point contraction pin is a Clang-only pragma and is empty on MSVC and GCC.
  - D4: the normalisation exponent differs from upstream within about 16 ulps of a half step.
- **F11. Upstream has defects of its own, so parity is not correctness.** (the parity audit delegate, 2026-12-17; not
  re-measured)
  - Recorded: the weighted time-order family, the straight-bisector family, named refusals, and a cubic solve cost (576
    vertices took 612 s by upstream's note).
  - Found by the audit with no note found: a figure eight returns complete with one lobe lost (U7), the merge drops
    culled flags (U6), zero-area triangles return complete (U8), perceptualFloor is unvalidated (U9), extreme finite
    coordinates read as self-intersecting (U10), repeated vertices can be complete with causality violations (U11), and
    the step loop has no bound (U14).
  - The parcel slicer's area is wrong far from the origin upstream and correct in the C++.
- **F12. ue-src is not clean of engine material: some of its comments describe engine internals, and at least one
  implies that engine source was read when it was written.** (the coupling and provenance audit delegate, 2026-12-17;
  report kept untracked at Saved/Audits/bootstrap/audit-coupling.md)
  - The sites are listed by location in the report's section 4.1. Their content is not repeated in any tracked file.
  - Whether any code body derives from engine source cannot be established within the boundary of SSC.D3.
  - Exposure: the audit delegates read those comments, and the lead saw one line of one of them in a search result
    before the audit named it. No engine source was read by the lead.
  - The audit recommends porting every module afresh from the TypeScript, with the C++ contributing only a short list of
    decisions restated in a spec: refusals as values, token identity, an iteration cap, a probe per solve, unit-space
    consumers, and no references held across mutation.
- **F13. The TypeScript is a safe source with named exceptions, each needing a notice or a rewrite.** (the coupling and
  provenance audit delegate, 2026-12-17; the point-in-polygon body read by the lead)
  - Point-in-polygon has the form of W. R. Franklin's PNPOLY, permissively licensed with a notice, and carries none.
  - The parcel PRNG is mulberry32, whose original is CC0.
  - The hypot the lead measured in SSC.F5 was written from recollection of V8's approach (BSD-3-Clause), so it takes a
    notice and is not described as independent work.
  - Some normalisation comments flowed back upstream from the C++; none holds engine detail.
  - The solver path has one human author and AI co-authorship on most commits. Its only external import is loglevel
    (MIT).
  - **AMENDED by decision SSC.D28:** ownership, the MIT intent and AI-assisted authorship are confirmed by the owner.
    The named third-party notices still stand.
- **F14. A host that compiles the core with fast floating-point silently breaks parity.** (measured by the lead with
  clang 19.1.7, 2026-12-17) The hypot of SSC.F5, rebuilt with -ffast-math and no source change, differed on 115,326 of
  1,000,169 cases, against 0 without it.
  - The audit also showed clang fusing the C++ reference's inline helpers into FMA despite its pragma.
  - Unreal's default FP semantics are not confirmed from public documentation. ModuleRules documents an FPSemantics
    override.
- **F15. A naive standard-library port has undefined behaviour and unvalidated options.** (the coupling and parity audit
  delegates, 2026-12-17; not re-measured)
  - The weighted arrival comparator is not a strict weak ordering, so std::stable_sort on it is undefined.
  - Output depends on map or set insertion order at three sites, and on stable sorting at many.
  - Neither implementation validates perceptualFloor or noiseFloor. An infinite floor returns a complete, wrong answer
    upstream.
- **F16. The core needs no platform maths library at all: upstream's normalisation exponent reduces to a table of 10
  distinct thresholds in 19 runs of binades.** (measured by the lead in node 24.6.0, 2026-12-17)
  - A lookup on the double's bits matched Math.round(Math.log2(x)) on 660,858 of 660,858 values: 128 ulps either side of
    every threshold, both ends of each of the 2,046 normal binades, and random mantissas.
  - With the owned hypot of SSC.F5, what remains is IEEE arithmetic, sqrt, and exact operations, so parity does not hang
    on Apple's, glibc's or Microsoft's libm. The lookup has been run in JavaScript only.
- **F17. The main ARM64 parity hazard can be caught without ARM hardware.** (measured by the lead with clang 19.1.7
  cross-compiling to assembly on Windows, 2026-12-17) A plain cross product at -O2 compiles to fmadd for
  arm64-apple-macos14 and for aarch64-linux-gnu by default, and with -ffp-contract=off to separate fmul and fsub
  (checked for the Apple target).
  - The hazard is the architecture's, and Linux ARM64 shows it as macOS does.
  - No Apple SDK or ARM64 sysroot is needed to inspect the assembly of a file with no includes. The library itself
    includes standard headers and will need a sysroot.
  - **AMENDED by finding SSC.F19:** the library needs no added sysroot for the scan when the target is
    aarch64-pc-windows-msvc, whose headers are already installed.
- **F18. GitHub hosts Linux ARM64 and macOS ARM64 runners, so neither needs owned hardware, but both need a GitHub
  remote.** (GitHub's documentation and changelog through web search, 2026-12-17)
  - Standard runners are free on public repositories. Private ones draw on a plan allowance, then pay per minute: about
    0.005 USD for Linux ARM64 and 0.062 USD for macOS, against 0.006 USD for Linux x64. The prices were not confirmed as
    current.
- **F19. Most of the platform risk to parity can be checked locally.** (measured by the lead on the development machine,
  2026-12-17)
  - FMA fusion can be executed on x64: with -march=x86-64-v3 and contraction on, a vector's cross product with itself
    was non-zero in 1,000,000 of 1,000,000 cases, and with contraction off in 0. The hypot of SSC.F5 was unaffected
    either way, so it is no detector for fusion.
  - ARM64 object code builds here, standard headers included, with clang --target=aarch64-pc-windows-msvc and no extra
    sysroot. Its disassembly held no fused instruction with contraction off, and the assembly held one with contraction
    fast.
  - MSVC AddressSanitizer builds and runs a program here. Clang's sanitizers do not link: clang 19.1.7 looks for
    runtimes in lib/clang/19, and the Windows sanitizer runtimes found are under lib/clang/22.
  - WSL Ubuntu 26.04 has no compiler, CMake, Ninja or QEMU. Its package index offers g++ 15.2, clang 21.1, CMake 4.2,
    qemu-user 10.2 and an aarch64 cross g++. Installing them is the user's to do.
  - The MSVC install has no ARM64 libraries, so Windows ARM64 code can be inspected here and not linked.
  - **AMENDED by finding SSC.F21:** the WSL toolchain is now installed, and clang's sanitizers work through Visual
    Studio's clang; the failure was the fork's.
- **F20. The parity primitives are bit-identical to upstream on Linux x64 and on emulated Linux ARM64, under both GCC 15
  and clang 21.** (measured by the lead in WSL Ubuntu 26.04 after the user installed the toolchain, 2026-12-17)
  - Eight configurations: x64, x64 with FMA available, ARM64 under QEMU 10.2, and x64 with ASan and UBSan, each under
    both compilers. Every one gave 0 differences over 1,000,169 hypot cases and over 660,858 exponent cases by the C++
    table, and 0 fused cross products of 1,000,000, with contraction off.
  - The controls fire: ARM64 GCC with contraction fast, and ARM64 clang at its default, each fused 1,000,000 of
    1,000,000. So clang's default on ARM64 breaks parity, and the flag is required.
  - The table also matched in C++ on Windows x64. The platforms' own log2 matched on every case too, so the table guards
    platforms not measured and is no cure for a fault seen on these.
  - Emulation is no measurement on ARM64 hardware, and these are primitives, never a whole solve.
- **F21. Clang's sanitizers failed to link on Windows because the user's Unreal-oriented RedpointGames clang fork was
  laid over an official LLVM install, and brought no runtime libraries.** (measured by the lead, following the user's
  question, 2026-12-17)
  - C:/Program Files/LLVM holds official LLVM 22.1.1 (installed 2026-03-23, still the registered product) overwritten on
    2026-05-18 by the fork's clang 19.1.7. The fork's lib/clang/19 holds headers only; the runtimes present are 22's.
    Some tools, clang-tidy and clangd among them, are still 22's files.
  - Visual Studio's own clang 19.1.5, at VC/Tools/Llvm/x64/bin, links ASan with UBSan together and caught a deliberate
    signed overflow. Its UBSan alone does not link, and ASan prints a harmless-looking interception_win warning at
    start-up.
- **F22. Recursive subdivision multiplies the corpus and held on every clean fixture measured.** (measured by the lead
  on upstream 206b78d, bundled to the scratchpad, 2026-12-17)
  - At upstream's three-level maximum and no merging, the 53 clean fixtures become 3,368 to 4,778 regions per depth
    fraction, at no more than 38 ms for the slowest tree.
  - With upstream's clamp lifted in a scratch copy, five levels give up to 128,169 regions per depth fraction, at no
    more than 454 ms a tree.
  - No clean region failed at depths 1, 0.6 and 0.25 over levels 1 to 5, or at three levels over merge groups 1 to 4 and
    floors 1e-6, 1e-4 and 1e-3. Some were declined as too thin to see, which is upstream's intended behaviour.
  - The known-defect roster has one failing region at the default floor and none at 1e-4 or 1e-3.
  - The root-floor reconciliation package that upstream's first hand-off says deep recursion waits on is still recorded
    open there. Its four exhibits are outside these rosters and were not run.
  - The driver needs only solve, offset projection and strips. It imports neither region, tree, spine nor parcels, and
    refuses holes.
- **F23. Recursion turns a last-bit difference in the Geometry layer into a difference in every tree, so Geometry must
  match upstream bit for bit.** (measured by the lead by perturbing upstream's maths calls, 2026-12-17)
  - With hypot replaced by sqrt(x*x + y*y) at depth 0.6, the clean trees differing in a bit went from 19 to 42 to 53 of
    53 over one, two and three levels. None changed shape.
  - atan2 is called some 12 million times in the deep sweep and its values changed nothing, even rounded to integers: on
    this path they feed only a fallback face walk that was never taken. Corner correction, which also reads them, was
    not exercised.
  - The unit-space consumers proposed in scope decision 21 would make such a last-bit difference, and recursion at full
    depth asks for exactly the maximum offset, next to which the parity audit measured 51 of 59 fixtures changing ring
    shape under that change.
- **F24. The three engines named are each a host to install, where raylib is a library to link.** (public documentation
  through web search, 2026-12-17)
  - O3DE documents 40 GB for the prebuilt installer and 100 GB or more by configuration.
  - Godot (4.7.1 the newest release seen) takes C++ through GDExtension: a godot-cpp branch matched to the engine, SCons
    as the primary build, and the engine installed to run it.
  - OGRE (14.5.2 or later, MIT) is a rendering engine; its dependency weight was not established.
- **F25. SDL3 with Dear ImGui covers the viewer's hardest requirements, which raylib does not.** (SDL, raylib, raygui
  and Dear ImGui documentation through a web-fetch delegate and search, 2026-12-17)
  - SDL 3.4.22 is zlib-licensed and supports FetchContent. Its own 2D renderer has single-pixel lines and an 8x8 debug
    font, so SDL alone is no viewer.
  - Dear ImGui is MIT, has official SDL3 and SDL_Renderer3 backends and no CMake build of its own. It has thick
    polylines and, since 1.90.5, concave fill for simple polygons without holes.
  - raylib has thick lines and text. No concave fill was found in its API (partly read from a summary), its widgets are
    the separate raygui, and Dear ImGui has only a third-party binding to it.
  - Both SDL and raylib need system development packages on Linux, so the lead's reason for raylib in scope decision 37
    and in SSC.D21, that nothing beyond the toolchain is needed, is false on Linux.
  - Neither has been built here.
- **F26. A source file can protect itself from every default tested, and cannot from every explicit host flag.**
  (measured by the lead with a first-include guard header, 2026-12-17: GCC 15 and clang 21 on Linux x64-v3 and emulated
  ARM64, MSVC 19.44 on Windows) The guard is precise float_control and contraction-off pragmas (GCC: an optimize pragma)
  ahead of everything else in the file.
  - Unguarded, every default tested fused 1,000,000 of 1,000,000 self cross products wherever FMA was available: GCC in
    ISO C++20 as well as GNU mode, and clang on x64-v3 and ARM64. Guarded, each gave 0.
  - MSVC /fp:fast: unguarded, all fused and hypot differed on 115,265 cases; guarded, 0 and 0.
  - The guard fails under an explicit clang -ffp-contract=fast (all fused), clang -ffast-math (all fused, 56 hypot
    differences on x64) and GCC -ffast-math (no fusion, 5 hypot differences).
  - Fast maths announces itself by macro on GCC and clang and can be refused at compile time. Explicit contraction does
    not, but a self cross product detects it at run time.
  - GCC documents its optimize pragma as not meant for production use, so the gate must keep measuring it.
- **F27. The floating-point discipline is nearly free and is needed for determinism by itself; what agreement with the
  TypeScript costs is freedom to change the algorithm.** (measured by the lead on upstream 206b78d under emulated
  last-bit differences, and on x64-v3 clang for cost, 2026-12-17)
  - Inputs: 10,121 solves (53 clean, 7 known-defect, 21 holed, 8,040 recursion regions, 2,000 random integer-grid
    outlines), with a 1e-5 noise control that fired in every set.
  - Fused crossProduct and dotProduct (the two helpers only, emulated): 161 results changed a bit, 0 changed numbering,
    topology or completeness. The lead's statement to the user that fusion sends the skeleton down another branch is
    possible in principle and was not observed.
  - hypot as sqrt(x*x + y*y): 0 of 10,121 changed a bit in Core, so the owned hypot earns its place in Geometry
    (SSC.F23) and not measurably in Core.
  - One-ulp noise in sqrt and hypot: 90 changed numbering, 36 topology and 7 completeness, 88, 35 and 6 of them among
    the 2,000 grid outlines. On tie-heavy input the last bit decides the answer, so without determinism two machines can
    disagree on whether a solve completes.
  - Cost per call: fused and separate cross products 1.42 and 1.41 ns; the owned hypot 4.54 ns, against 2.07 for a plain
    root and 3.39 for std::hypot.
- **F28. A Godot extension fits this library and can be verified here by agents, with one hazard at the boundary:
  Godot's Vector2 is 32-bit by default.** (Godot and godot-cpp documentation through a web-fetch delegate, 2026-12-17)
  - godot-cpp builds with exceptions off by default and C++17, has a CMake build beside SCons, and can target Godot 4.3
    or later. An extension built for an older minor version works in later ones.
  - PackedFloat64Array carries doubles. A Vector2-only API would round every output coordinate, and any input the caller
    held in doubles.
  - Godot runs scripts headless from the command line, and its Windows build needs no installation. An extension ships
    as per-platform binaries with a .gdextension descriptor.
  - The current stable is 4.8, which corrects the 4.7.1 in SSC.F24. godot-cpp's licence was not on the pages read, and
    nothing has been built here.
- **F29. The original paper supplies test invariants that owe nothing to the TypeScript, which the goldens will need
  after parity.** (the paper supplied by the user, read in full by the lead, 2026-12-17) It is O. Aichholzer, F.
  Aurenhammer, D. Alberts and B. Gärtner, "A Novel Type of Skeleton for Polygons", Journal of Universal Computer Science
  1(12), 1995, pp. 752-761.
  - For an unweighted simple n-gon in general position: n connected faces, n-2 nodes and 2n-3 arcs forming a tree (Lemma
    1); reflex arcs start only at reflex polygon vertices (Lemma 2); each face is monotone along its edge (Lemma 4); the
    roof is the skeleton's exactly when each facet drains to its own edge (Theorem 7).
  - It covers neither holes nor weights, and sets degeneracies aside, so those need other invariants.
  - Its discussion names a priority-queue simulation at O(n^2 log n) time and O(n^2) storage, the candidate for the
    cubic cost of SSC.F11 after parity.
- **F30. The boundary repairs winding, repeated and collinear vertices, names bad holes well, and lets invalid single
  outlines through, some of them as complete.** (measured by the lead on upstream 206b78d with 22 hand-made dirty
  inputs, 2026-12-17)
  - complete: two distinct points sent as three vertices, a zero-area triangle, a figure eight, and an outline whose
    vertex touches its own edge (with a causality violation, which does not block).
  - incomplete with a step failure and no named cause: a spike out and back, and a pinch at a vertex.
  - refused by name: non-finite input, holes that touch, cross, overlap, coincide, lie outside, nest or have no area,
    and a weight change with no corner.
  - Refusing crossings (scope decision 8) therefore does not make the boundary clean: contact and absent area are not
    crossings.
  - A door refusing self-contact and absent area at the default floor would refuse 0 of 12,851 corpus inputs (53 clean,
    7 known-defect, 12 weighted, 21 holed outlines, 12,758 recursion regions) and 5 of 5 controls, so it costs no parity
    on that corpus.
- **F31. With open structs, several "additive" API changes break callers, and one corrupts them silently.** (measured by
  the lead with GCC 15 and clang 21, plain and with -Wall -Wextra -Werror, 2026-12-17)
  - Silent: a field inserted ahead of others compiles under positional initialisation, with no warning, and puts each
    value in the wrong field.
  - Hard breaks: an appended field against a structured binding; a defaulted parameter or an overload against a
    function's address; a new variant alternative against a visitor.
  - Breaks only under warnings as errors: an appended enum value against a full switch, and a deprecation.
  - Safe in the cases tested: an appended field against designated or positional initialisation, and an appended enum
    value against a switch with a default.
- **F32. The eighth deviation holds an outline to the rule upstream already holds holes to.** (measured by the lead on
  upstream 206b78d, 2026-12-17) A hole that is pinched, touches its own edge, has a spike, crosses itself or has no area
  is refused by name upstream, so only single outlines had the gap of SSC.F30.
- **F33. An aggregate wrapper is no strong type: brace elision puns straight through it.** (measured by the lead with
  GCC 15 and clang 21, 2026-12-17)
  - struct node_id { int value{}; } accepted s{1, 2}, raw variables, nested braces and .node = 1, and rejected only two
    wrapped values swapped. An alias rejected nothing.
  - An enum class, and a wrapper with an explicit constructor, rejected all five puns and accepted both correctly typed
    forms.
- **F34. Some standing texts will mislead a delegate if they are not reconciled before it works from them.** (the lead's
  read of the rulesets and scope spec against each other at hand-off, 2026-12-17)
  - CSAFE.R18 requires a strict weak order of every comparator and says to escalate an inconsistent upstream one. Scope
    decision 31 has already ruled that case with a library-owned stable sort defined for any comparator. Reconcile
    before node 5.
  - CSAFE.R16 and R19, the four agent definitions and the team skill call the TypeScript the source of logic without a
    time limit. True until parity, and node 12's work to amend.
  - The header comment in .gitignore still calls ue-src a reference awaiting clearance. It is closed and awaiting
    removal (SSC.D51).
  - The stricter outline door (SSC.F30) was measured with an approximation of canonicalisation, at the default floor
    only, and not on the 978 sweep cells. Node 6 must measure the real one against all of the oracle.
  - Scope decision 47 needs owned log, sin and cos for Parcels, and decision 26 an owned atan2 for Geometry. Their
    sources and licences are unexamined.
- **F35. Node 1's spec is written, at foundation-decisions.md (248 lines, proposed), and leaves five points to rule
  on.** (the node 1 spec writer's report, 2026-12-17; the spec unread and the figures unverified by the lead) Spec
  decision numbers below are that spec's own unless marked scope.
  - (1) It calls scope decision 28 insufficient alone: standard templates escape the guard by unity inclusion or link
    order, and the canary still passes. Its decision 9 bans floating-point work through standard templates, which the
    gate cannot enforce; it recommends approving that and having node 5 test it.
  - (2) The guard leaks into later host code in a unity build (its decision 10). It recommends accepting and documenting
    this; push/pop is the unprobed alternative.
  - (3) Its decision 7 adds two compile-time refusals beyond scope decision 28's examples (x87, and single-precision
    constants), both of which pass the canary with wrong bits. It recommends approving.
  - (4) The lone-copy smoke calls a private function, as scope §1 has no public one to call. It recommends accepting
    until node 6.
  - (5) It uses no test framework, and so asks the user for no dependency.
  - Reported measured: the guard holds through headers, unity builds and LTO under default flags with those exceptions,
    and only without an include guard (pragma once lost it in unity builds); a miniature project built on twelve
    presets.
  - Reported interpreted: demo/ waits for node 4, notices arrive with their routines, and refusing fast floating point
    means at run time where no macro exists.
  - Reported not measured: the gate end to end with its source checks and warning plant, the lone copy on Windows clang
    and ARM64, CMake 3.24, ARM hardware, MinGW, builds from /mnt/d, and network isolation on Windows.
  - It says its roadmap read overran into nodes 2 to 11, and that it designed none of them.
  - Its probes are copied, untracked, to Saved/Audits/foundation-spec.
