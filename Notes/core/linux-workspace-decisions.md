---
title: "Linux Workspace: Fixed Design Decisions"
type: decision-spec
area: core
status: implementing
date: 2026-12-23
part_of: [foundation-decisions.md]
---

# Linux Workspace

This spec answers the user's ruling that a Linux workspace is the home of core coding and verification (SSC.D513). It
extends node 1's [foundation](./foundation-decisions.md) ("foundation n") and
[verification](./verification-decisions.md) specs. `python Scripts/dev.py` runs natively on Linux, from a toolchain
that one operation rebuilds from the package mirrors, without root and without `github.com`. Windows with WSL keeps
every operation it has, and stays the only place the full gate runs.

What was measured here is SSC.F144 and the findings after it: GCC 15.2 builds the whole project and the viewer under
the unmodified warnings, and gives the gate's figure.

## Surface

| Item | Kind | What it is |
|---|---|---|
| `python Scripts/dev.py provision` | new operation | Builds or confirms the toolchain and the oracle's runtime |
| [`Scripts/provision.py`](../../Scripts/provision.py) | new module | The operation's work |
| [`Scripts/linux_toolchain.lock`](../../Scripts/linux_toolchain.lock) | new file | Every download, by URL and hash |
| [`Scripts/oracle_runtime.py`](../../Scripts/oracle_runtime.py) | new module | The oracle's Node and TypeScript, and its clone of upstream (decisions 28 to 30) |
| [`Scripts/oracle_runtime.lock`](../../Scripts/oracle_runtime.lock) | new file | The oracle's two packages and two checked files, by URL and hash |
| [`Scripts/hosts.py`](../../Scripts/hosts.py) | new module | Which host this is, and what differs by host |
| [`Scripts/posix_api.py`](../../Scripts/posix_api.py) | new module | The POSIX twin of `windows_api.py` |
| `toolchain_layout.py`, `verdicts.py`, `host_toolchain.py` | new modules | The toolchain's leaf data, the verdicts, and the resolve above both hosts' |
| `toolchain_windows.py`, `toolchain_provisioned.py`, `bundle.py` | new modules | Each host's resolve, and decision 27 |
| `linux_viewer` | new preset | The viewer on Linux, X11 alone |
| [`CMakePresets.json`](../../CMakePresets.json) | changed | The compiler's root becomes a variable |
| [`Scripts/programs.py`](../../Scripts/programs.py), `toolchains.py`, `sessions.py`, `builds.py`, `pin_checks.py`, `lint_lock.py`, `lint_files.py`, `lint_targets.py`, `lint_tidy.py`, `dev.py` and `gate.py` | changed | Host-aware |
| [`CLAUDE.md`](../../CLAUDE.md), [`README.md`](../../README.md) and [working-style.md](../../.claude/rules/working-style.md) | changed | Name the Linux workspace |

## Decisions

### The host

1. **`hosts.py` is the one place that asks which host this is, and what differs by host lives behind it** (SSC.D529).
   It holds the presets, paths, variables and host twin that differ, as data or a chosen module, so another module reads
   the answer and does not branch on the host. A module branches on `IS_WINDOWS` only where the two hosts do different
   work and no data can say so, and that branch is rare enough to justify itself.
2. **A Windows-only module is imported only on Windows.** `hosts.py` chooses the host's module, and importing `dev.py`
   on Linux loads neither `ctypes.WinDLL` nor `msvcrt`.
3. **`posix_api.py` gives what `windows_api.py` gives, with the same names where the meaning is the same.** It provides
   the process tree, the account's home directory and a process's start time. The tree is a new session held by a watcher, so it stops with its caller, and
   stopping
   it can reach no recycled process group (SSC.D529). The start time is field 22 of `/proc/<pid>/stat`.
4. **The lint lock uses `fcntl.flock` on Linux** (SSC.D310). Its holder record, its 60-minute wait and its report of the
   holder do not change.
5. **No Windows behaviour changes.** Every existing path, refusal, preset and stage on Windows stays as it is, and
   every existing tooling test that runs on Windows keeps passing there.

### The toolchain

6. **The toolchain lives at `~/.local/share/skeleton-solver/toolchain`,** outside the repository and writable without
   root. No agent and no operation installs anything elsewhere.
7. **`Scripts/linux_toolchain.lock` names every download by exact URL and hash:** micromamba, an explicit conda-forge
   package list, the two LLVM wheels and the two source crates. Nothing is resolved at provisioning time.
8. **The lock holds these versions:**

   | Tool | Version | From |
   |---|---|---|
   | GCC, for x64 and ARM64 | 15.2.0 | conda-forge |
   | clang and compiler-rt | 22.1.5 | conda-forge |
   | `llvm-tools-22` and `lld`, with unversioned `llvm-*` links where CMake needs them | 22.1.6 (SSC.D520) | conda-forge |
   | clang-format and clang-tidy | 22.1.8 | PyPI wheels |
   | X11 headers and libraries | as resolved when the lock is written | conda-forge |
   | SDL | 3.4.18 | the `sdl3-src` crate |
   | Dear ImGui | `1.93.1 WIP` | the `dear-imgui-sys` 0.22.0 crate |

9. **CMake, Ninja, QEMU, Python and Git come from the host under `/usr`,** and the oracle's Node is provisioned
   (decision 28). Each is found by absolute path, and the tooling tests need all five.
10. **`provision` is idempotent and verifies before it uses.** A stamp holds the lock's digest. With a matching stamp it
    confirms and changes nothing. Otherwise it downloads to a temporary folder beside the target, checks every hash,
    then replaces the target and writes the stamp last. A failed hash or a failed transfer leaves the previous toolchain
    in place and ends `INCOMPLETE`.
11. **Every other operation needs a matching stamp.** Without one it is refused by name and says to run `provision`. No
    operation provisions as a side effect.

### The deviations, stated

12. **On Linux the clang compiler is pinned to 22.1.5, and clang-format and clang-tidy stay pinned to 22.1.8.**
    conda-forge has no clang 22.1.8. `toolchain_layout.py` holds `PROVISIONED_CLANG_VERSION` beside `LLVM_VERSION`, and
    each tool's version check holds it to its own pin. Windows and WSL keep 22.1.8 throughout.
13. **The `linux_viewer` preset builds the substituted SDL and ImGui, through `FETCHCONTENT_SOURCE_DIR_SDL3` and
    `FETCHCONTENT_SOURCE_DIR_IMGUI`.** The URLs and hashes in
    [demo/third_party/CMakeLists.txt](../../demo/third_party/CMakeLists.txt) do not change, and `windows_viewer` still
    builds the pins. `viewer check` prints the two versions it built.
14. **This host integrates nodes and merges them to the feature branch, and a merge to `main` needs the complete
    verification on the Windows and WSL host** (SSC.D514). `dev.py gate` on Linux is refused by name and says that the
    gate runs on Windows with WSL. The stated deviations are the user's ruling, not an open question.

### The presets

15. **This host runs six of the fifteen presets:** `linux_gcc`, `linux_gcc_fma`, `linux_gcc_exceptions_rtti`,
    `linux_clang`, `linux_clang_fma` and `linux_clang_sanitised`. Every other preset on this host is refused by name.
    The ARM64 presets are among them: the ARM64 cross compiler is provisioned for lint's target alone.
16. **The GCC presets read the compiler's root from `$env{SKELETON_SOLVER_GCC}`,** which the tooling sets, as
    `SKELETON_SOLVER_LLVM` works for clang. It is `/usr/bin` under WSL, so WSL's builds do not change, and the
    provisioned `bin` here. The conda compiler's triple-prefixed name is linked as `g++` and `gcc` in a folder of the
    toolchain, so that one preset spells one name.
17. **`linux_viewer` inherits `linux_gcc`,** adds `SKELETON_SOLVER_VIEWER`, `SDL_WAYLAND`, `SDL_KMSDRM`, `SDL_LIBTHAI`
    and `SDL_LIBURING` off, and is not counted among the fifteen. The viewer preset is `hosts.ROSTER.viewer`.
    `SKELETON_SOLVER_TOOLCHAIN` gives its `CMAKE_PREFIX_PATH`, which finds the X11 headers.
18. **On this host `verify`'s closing presets are `linux_clang_sanitised`, `linux_gcc` and `linux_gcc_fma`,** `verify
    all` is the six, and `render` and the picture comparison take `linux_gcc` as their reference. A verifier's loop runs
    `test linux_clang_sanitised`.
19. **Programs a preset built run in a bare environment of `PATH`, `LANG`, `TMPDIR` and `HOME`,** as WSL's three
    variables do with the home added. `viewer run` alone also passes `DISPLAY`, `XAUTHORITY` and `XDG_RUNTIME_DIR`, so a
    window can open; the frame check keeps its hidden window with the same three.

### Lint

20. **On this host lint's two targets are `x86_64-linux-gnu` and `aarch64-linux-gnu`,** read against the provisioned
    sysroots. `toolchain_layout.LINUX_TARGETS` names them already. What Windows's two targets read does not change.
21. **A finding that only a Linux target raises is judged by whether the gate would also be wrong to pass it** (SSC.D521).
    A real defect is fixed in the code. A finding that comes from the Linux headers alone, and says nothing about the
    code, is a false positive: it goes to the lead, who rules how this host excludes it, and it changes no source and
    no Windows lint result. `gate` on the Windows and WSL host decides a merge to `main` (SSC.D523).
22. **A configuration file is accepted only inside the toolchain.** The provisioned clang needs its conda configuration
    file to find its headers. The refusal in `toolchains.reported_paths` stands for every other path.

### What moves out of scratch

23. **`provision` replaces the session's hand fetching, and `judging.py` replaces its report script.** No scratch script
    is copied into the repository as written: each was a stand-in for something the tooling already does or now does.
24. **The tooling tests pass on Linux.** `dev.py tooling` is `PASS` on this host. A test of Windows behaviour is marked
    to run only on Windows, by name of the reason. New tests cover `hosts.py`, `posix_api.py`, `provision.py` and each
    refusal above. `provision`'s tests reach no network.

### Guidance

25. **`CLAUDE.md`'s Commands section names both hosts.** It names `provision`, the six presets, the deviations in
    decisions 12 and 13, and that `gate` is Windows's. Its clang rule stays: this host's `clang` on `PATH` is Ubuntu's
    18 and is never built with.
26. **`README.md` gains the Linux commands for the viewer,** and
    [working-style.md](../../.claude/rules/working-style.md) no longer names only PowerShell's forms.

### Propagation

27. **`python Scripts/dev.py bundle` writes the current branch's commits not yet on `origin` to
    `build/bundles/<branch-slug>-<short commit>.bundle`** (SSC.D522), verifies it with `git bundle verify`, and prints its
    path and the `git fetch` and `git merge --ff-only` lines that take it in on Windows. This host cannot reach
    `github.com`, so the last fetched
    `origin/<branch>` is the base, or everything fetched from `origin` for a branch made here. It runs on either host and changes no ref.

### The oracle's runtime

28. **`provision` also builds the oracle's runtime at `~/.local/share/skeleton-solver/oracle-runtime`, from
    [`Scripts/oracle_runtime.lock`](../../Scripts/oracle_runtime.lock), under a stamp of its own** (SSC.D633,
    SSC.D634), so that neither lock's change rebuilds the other. The lock names npm's `node-linux-x64@24.6.0`, a repack
    of the nodejs.org release (SSC.F200), and `typescript@5.9.3`, each archive by URL and SHA-256 alone, as the
    toolchain's lock does, and checks `node/bin/node` and `typescript/lib/typescript.js` by SHA-256 once both are
    unpacked; the second hash is the one `COMPILER` pins in `tools/oracle/pins.mjs` (SSC.D650). Decisions 10 and 11
    apply to it as to the toolchain.
29. **`dev.py oracle` hashes `node/bin/node` against the lock before each run,** beyond the stamp that decision 11
    asks of the toolchain, because the repack's authenticity rests on that hash alone (SSC.D650).
30. **`dev.py oracle` runs the exporter on a clone of the upstream checkout at the pinned commit, under
    `build/oracle-upstream`,** with the provisioned TypeScript copied where upstream installs its own
    (`packages/core/node_modules/typescript`). The clone only reads the checkout and its repository: no worktree is
    added and nothing is written there (SSC.D634, SSC.D649). The export is the Windows one byte for byte but for the
    index's runtime line, which names the platform (oracle decision 6, SSC.F203).

## Exit

- On this host, from a fresh clone: `provision`, `check`, `tooling`, `test linux_clang_sanitised`, `verify all` and
  `viewer check` each end `PASS`, with 11,854 passed and exactly the manifest's 59 known reds on each preset run, and
  `viewer run` opens the window.
- `git diff` shows no change to the behaviour of a Windows operation. `gate` on the Windows machine is owed before the
  next merge to `main` and proves it.
