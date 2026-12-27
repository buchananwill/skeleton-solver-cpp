---
title: "Verification Tiers: Fixed Design Decisions"
type: decision-spec
area: core
status: implementing
date: 2026-12-17
part_of: [foundation-decisions.md]
---

# Verification Tiers

This spec narrows node 1's [Foundation](./foundation-decisions.md) spec, cited as "foundation n", to what is verified
at each point in a unit's life (SSC.D86). A cheap run catches most failures early, all three compiler families see each
unit once, and the full gate proves the node as a body.

## 1. Type Roster

```text
python Scripts/dev.py verify         the closing presets of a unit
python Scripts/dev.py verify all     all fifteen presets

loop preset       windows_clang_sanitised
closing presets   windows_clang_sanitised, windows_msvc, linux_gcc_fma
```

## 2. Decisions / Specification

### Tiers

1. **`check` passes before each standalone build or rebuild** (lint 61, SSC.D307). A verification sweep uses decision 8's
   single check for all its presets on the same clean commit.
2. **A build in a unit's fix loop is `test windows_clang_sanitised`**, filtered where the work allows.
3. **A unit closes on one `verify`, after its reviews have converged**: the three closing presets cover MSVC, clang and
   GCC, Windows and Linux, the sanitizers, and an optimised build with FMA available.
4. **A unit closes on `verify all` instead when it changes the guard, the environment check, a compiler or linker
   flag, a preset, or a pinned toolchain**, as a mistake there reaches every preset. The lead says so in the
   verifier's brief. A numeric primitive is left to `gate`, where the bit-for-bit tests name what diverged (SSC.D208).
5. **A node closes on a Linux sweep, and `gate` guards `main` alone** (amended by SSC.D617): `verify all` on the Linux
   workspace on the node's final commit. A merge to `main` needs `gate` on the Windows and WSL host on its final commit,
   after the Opus audit's fixes (SSC.D514, SSC.D616), and no narrower run stands in for that.
6. **A failure in a closing run returns the unit to the loop**, and the closing run is repeated on the new commit.

### The `verify` operation

7. **`verify` is an operation of the one entry point** (foundation 40): it takes no argument or the one target `all`,
   and refuses any other.
8. **It runs `check`, then builds, tests and smoke-runs each of its presets as an unfiltered `test` does**, judged by
   the same reports (foundation 29, 30), and goes on past a failed preset so that one run reports every failure. Its
   `check` waits for lint's clang stage as any `check` does (lint 86 to 91), and its builds and tests never wait on that
   lock (amended by SSC.D296). If `check` returns a failure, the sweep still collects preset results and cannot
   pass. A raised refusal ends the operation immediately (SSC.D309).
9. **It prints one line for each preset and ends with `verify: ` and the verdict of foundation 27**, reporting the
   commit and whether the tree is clean, and it ends `INCOMPLETE` unless the tree was clean at its start and at its end
   on one commit (SSC.D572), by foundation 26's reading. It runs no plant, and its verdict is never the gate's.

### The gate's speed

10. **The gate and `verify` run their presets one at a time until the bound of decision 11 is measured** (amended by
    SSC.D155 and SSC.D167). From then they run presets in parallel, each in its own build directory, with output and
    verdict in the presets' declared order, the same as a serial run's.
11. **Concurrency is bounded so that load does not cause a timeout**, the bound is set from a measurement, and a
    timeout fails and is never retried.
12. **No plant is cached or skipped, and no preset's result is reused from an earlier run.**
13. **Linux presets build on the mounted Windows drive until a measurement shows WSL's own filesystem faster**, and
    moving them is a recorded decision, as foundation 26 confines what the gate deletes.

### Standing texts

14. **The implementing change makes these edits** beside those of foundation 62.

    | Text | Edit |
    |---|---|
    | `CLAUDE.md`, Commands | `verify` and `verify all`, and which tier each operation serves |
    | `standing-cpp-team`, order of work | the build step is the loop preset, a unit closes on `verify` or, under decision 4, `verify all`, and a node on a Linux `verify all`, with `gate` for `main` alone (SSC.D617) |
    | `cpp-verifier` | it runs the tier its brief names and never substitutes a narrower one |

## 3. Deferred (explicitly out of scope)

- Hosted CI: deferred by the scope spec, and it would run the same operations.
- Choosing presets from the files a change touches: a person's judgement under decision 4 until it proves unreliable.

## 4. Retirement

- None.
