# CLAUDE.md

A standalone, MIT-licensed C++20 straight-skeleton library, ported from its upstream TypeScript design to replace an
Unreal Engine C++ port of the same. Start from the [notes index](./Notes/_index.md).

## Clean-room boundary (applies to every agent)

- **Never read Unreal Engine source, headers, generated files, cached engine API summaries, or copies of engine source
  on the web.** Never use the `ue-reference` skill or an engine-exploring agent. The
  [settings](./.claude/settings.json) deny the known routes; this rule covers the rest.
- **Logic comes from the TypeScript solver, public standards and papers.** Never reconstruct an engine function from
  knowledge of its implementation.
- **`ue-src/` is retired** (SSC.D98) **and stays closed to every agent** (SSC.D51): never open, search, quote, modify or
  commit a copy of it, wherever one is. What was proven in it arrives through node specs and the difference register.
- **Never run `git clean` or `git stash --all` here**: either can destroy untracked work that has no other copy, such as
  the original paper.
- Nothing proprietary enters a tracked file: no host-game code, assets or design notes. Naming the sibling project, Piste
  Perfect, is fine.

## Sources of truth

| Question | Source |
|---|---|
| What the algorithm does | The TypeScript solver, `packages/core/src/straight-skeleton` in the `procedural-geometry-ideas` repo |
| What this project has decided | The arc journal and the approved specs under `Notes/` |

The upstream repository is read-only from here.

**"Upstream" always means that TypeScript repository. Piste Perfect is a sibling** (SSC.D22): nothing here waits on it,
and effects on it carry no weight in this library's decisions.

**The TypeScript is the frontier until the parity milestone, roadmap node 12** (SSC.D29). Until then a bit that differs
from it is a porting bug unless the register lists the deviation. Parity is the minimum bar for correctness: an
objective error of upstream's may be corrected here before parity, as a registered correction (SSC.D602). After it this
repository leads. **Determinism is permanent**: the same version, input and options give the same bits on every
supported platform.

## Layers

- **`solver/` is the library: standard library only, and vendorable by copying that directory alone** (SSC.D25).
- **`demo/` depends on `solver/`, never the reverse.** Nothing in `solver/` includes, links, names or has a build option
  for the demo, the tests, the tools or their dependencies.
- **`bindings/<engine>/` depends on `solver/` alone**, and `solver/` holds nothing for a particular engine. Godot and
  Bevy are the engine packages here (SSC.D389); Bevy's wraps `solver/` through a hand-written C interface.
- **No Unreal code enters this repository, and no agent compiles against Unreal.** The user wraps the plugin downstream
  around a vendored `solver/` (SSC.D31), so every change of API or output must be trackable through the version and the
  changelog inside `solver/`.

## Known defects

- **A known defect keeps a failing test** of the correct result, with an issue note (SSC.D10). It is never omitted,
  skipped, marked as an expected failure or pinned to its wrong output. Upstream's BSA.D472, which left such tests out
  of the C++ port, does not apply in this repository.
- A suite's figure is stated as the count passed plus the named list of red tests. The bar for a merge is that the red
  tests are exactly that list.

## Journals and notes

- `python Scripts/journal.py brief` bootstraps a session and `show <id>` fetches one entry. Follow the
  [journal skill](./.claude/skills/journal/SKILL.md). Never read a journal end to end. In a fresh clone, run
  `python Scripts/journal.py use standalone-solver` first.
- Everything under `Notes/` follows the [schema](./Notes/_schema.md) and the
  [notes-protocol skill](./.claude/skills/notes-protocol/SKILL.md). `python Scripts/notes_schema.py check` validates it
  (needs PyYAML).
- An arc lead loads the [standing-cpp-team skill](./.claude/skills/standing-cpp-team/SKILL.md). Every skill, agent,
  hook and working rule this project uses is under [.claude](./.claude/).

## Branches

- `main` is the trunk. Work happens on `feature/<slug>`, `fix/<slug>` or `docs/<slug>` and merges back with `--no-ff`.
- A merge to `main`, a push or a publication needs the user's agreement.

## Commands

Work on the code and its tooling goes through one script, `python Scripts/dev.py`, run at the repository root: from
PowerShell or Git Bash on Windows, from any shell in the Linux workspace. **No agent types a tool's flags.** It runs the
pinned LLVM 22.1.8's clang-format and clang-tidy by absolute path, under the root [.clang-format](./.clang-format) and
[.clang-tidy](./.clang-tidy).

**Two hosts.** The Linux workspace is the home of core coding and verification (SSC.D513); Windows with WSL keeps every
operation and is the only place `gate` runs. On the Linux workspace:

- `python Scripts/dev.py provision` builds the toolchain at `~/.local/share/skeleton-solver/toolchain` from
  [linux_toolchain.lock](./Scripts/linux_toolchain.lock), with no root and no `github.com`. Every other operation is
  refused by name until its stamp matches the lock, and none provisions as a side effect.
- Six of the fifteen presets run: `linux_gcc`, `linux_gcc_fma`, `linux_gcc_exceptions_rtti`, `linux_clang`,
  `linux_clang_fma` and `linux_clang_sanitised`. Every other is refused by name. `linux_viewer` is the window's preset.
- `verify` closes on `linux_clang_sanitised`, `linux_gcc` and `linux_gcc_fma`, `verify all` is the six, `render` and the
  picture comparison take `linux_gcc` as their reference, and a verifier's loop runs `test linux_clang_sanitised`.
- The stated deviations: clang is 22.1.5, with LLVM's binary tools and lld at 22.1.6 (SSC.D520), while clang-format and
  clang-tidy stay 22.1.8; the window builds SDL 3.4.18 and Dear ImGui `1.93.1 WIP` from crates in place of the pins.
- `gate` is refused by name: it runs on Windows with WSL. Nodes integrate and merge to the feature branch here, and a
  merge to `main` needs the complete verification on that host (SSC.D514).

| Operation | What it does |
|---|---|
| `python Scripts/dev.py provision` | on the Linux workspace, builds or confirms the toolchain from the lock; refused on Windows |
| `python Scripts/dev.py format [path ...]` | applies the formatter |
| `python Scripts/dev.py lint [path ...]` | formatting, text rules and clang-tidy, read-only; the ARM64 scope of `check` (SSC.D360) |
| `python Scripts/dev.py check` | lints everything, and reports the commit and whether the tree is clean; the ARM64 target reads only the files that branch on the architecture (SSC.D360) |
| `python Scripts/dev.py check-full` | `check` with both targets reading every file and no cache; a stage of `gate` (SSC.D523) |
| `python Scripts/dev.py configure <preset>` | configures a preset: one of the fifteen on Windows, one of the six on the Linux workspace |
| `python Scripts/dev.py build <preset>` | builds it, configuring first |
| `python Scripts/dev.py test <preset> [filter]` | builds it, runs the suites and judges them against the manifest; a verifier's loop runs `test windows_clang_sanitised` on Windows and `test linux_clang_sanitised` on the Linux workspace, filtered where the work allows. Without a filter it then runs the picture check: `skeleton_svg` draws the 93 roster cases into `build/<preset>/pictures` and shows each of its exits. Then the parity check: `skeleton_solver_parity` compares every single-loop case of the corpus and the families with upstream by bits, sound or not, and counts the holed cases as awaiting node 8. A difference fails the operation, and none of it enters a suite's figure |
| `python Scripts/dev.py verify` and `verify all` | `check`, then `test` on the host's three closing presets, or on all its presets (fifteen on Windows, six on the Linux workspace) when a unit changes the guard, the environment check, a flag, a preset or a toolchain pin; a unit closes on one of them. It also requires every preset's pictures byte-identical to the host's reference: `windows_msvc`'s on Windows, `linux_gcc`'s on the Linux workspace. It ends `INCOMPLETE` unless the tree was clean at its start and end on one commit |
| `python Scripts/dev.py render [case id]` | builds the host's reference preset, `windows_msvc` or `linux_gcc`, empties `build/render` and draws there the 93 cases of `single`, `weighted` and `holed`, or the one named case, beside an `index.html` that shows them |
| `python Scripts/dev.py viewer check` and `viewer run [case id]` | `check` builds the window (`windows_viewer` or `linux_viewer`), runs its frame check and lints the window's files, which `dev.py check` leaves to it; `run` builds the window and opens it |
| `python Scripts/dev.py oracle export\|check [upstream-root]` | proves a fresh oracle export, then replaces `tests/oracle` or compares with it |
| `python Scripts/dev.py gate` | on Windows alone, snapshots the tree into `build/gate/` and runs `check-full`, the tooling tests, all fifteen presets, `viewer check`, the lone copy, the host-flag, ARM64 and ThreadSanitizer stages and the planted proofs; a node closes on a Linux `verify all` (SSC.D617), and `gate` guards `main` alone: on the Windows and WSL host it is the check before a merge to `main` (SSC.D523). It ends `INCOMPLETE` unless what it judges was clean at its start and end on one commit |
| `python Scripts/dev.py tooling` | the Python tooling tests |
| `python Scripts/dev.py bundle` | on either host, writes the current branch's commits that the last fetched `origin` lacks to `build/bundles/<branch-slug>-<short commit>.bundle`, verifies it, and prints its path and the `git fetch` and `git merge --ff-only` lines that take it in on Windows; a branch made here, with no `origin/<branch>`, carries what everything fetched from `origin` lacks; changes no ref, and refuses a repository with nothing fetched from `origin` or a branch with no new commits |
| `python Scripts/dev.py agent-check` | checks the agent guidance; read-only, part of no gate (foundation decision 96) |
| `python Scripts/dev.py validate-changes` | selects the checks that staged, unstaged and untracked changes call for; read-only, part of no gate (foundation decision 97) |

- Each takes no flag, and its last line is `<operation>: PASS`, `FAIL` or `INCOMPLETE`.
- **Lint at least once per build** (SSC.D307). Review clean, committed drafts and revisions before building.
  The arc lead schedules extra lint when useful. Before each standalone build or rebuild, the verifier runs
  `python Scripts/dev.py check` on the exact clean commit and requires `check: PASS`. This includes builds through
  `test` and `render`. A single `verify` or `verify all` checks once for the whole preset sweep. A failed check
  prevents a passing sweep even when it continues to collect results (SSC.D309).
- Across worktrees and clones under one account, `lint` and `check` take turns running their clang stage.
  The sample proof in `tooling` takes the same lock. A waiter reports the holder when known and ends
  `INCOMPLETE` after 60 minutes (SSC.D310). Formatting stays outside the lock.
- What lint owns is listed in [lint_samples.py](./Scripts/lint_samples.py). A deliberate deviation is an entry in
  [lint_waivers.py](./Scripts/lint_waivers.py), never a suppression in source.
- A test's result is its report: a missing report or test, a skip, a disabled test or a leaked floating-point environment
  fails, known red or not. [`tests/test_manifest.txt`](./tests/test_manifest.txt) is the one list of tests and known
  reds, and the vendored GoogleTest 1.17.0 is the framework. A figure is the count passed and the named reds.
- **Never build with the `clang` on PATH**: on Windows it is an Unreal-oriented fork with no sanitizer runtimes
  (SSC.F21), and on the Linux workspace it is Ubuntu's 18.
- **Never modify the `C:/Program Files/LLVM` install.**
- From Windows, Linux x64 and ARM64 are checked in WSL Ubuntu, which has GCC, CMake, Ninja, the aarch64 cross GCC and `qemu-aarch64`;
  its clang is the pinned install at `/usr/local/lib/llvm-22.1.8`.
