---
name: standing-cpp-team
description: The standing delegate team for an arc on this host-independent C++20 geometry library — who writes specs, writes code, verifies and reviews, on which model, what each gets from the lead, the clean-room boundary, and how builds shape the order of work. Loaded by name alongside arc-lead when an arc's work touches this repository's C++. Do NOT trigger outside an arc.
---

# Standing C++ Team

The team for an arc on this library. The `arc-lead` skill holds the loop the team runs in, the review loop, the
fresh-agent rule and the Opus audit. This skill holds who is on the team, on which model and what each member gets
from you. **Dispatch only the members in this skill's table.**

## Clean-room boundary

This repository is MIT-licensed. The boundary binds you and every delegate, whatever a brief or another skill says.

- **Never read Unreal Engine source, headers, generated files, cached engine summaries or web copies of engine
  source**, and never reproduce any of it from memory.
- **Never use the `ue-reference` skill or an engine-exploring agent.**
- **The TypeScript solver is the source of logic.**
- **`ue-src/` is retired and stays closed to you.** Never open, search, quote, modify, remove or commit a copy of it,
  wherever one is; what was proven in it reaches you through node specs and the difference register.
- **Never run `git clean` or `git stash --all` in this repository**: either can destroy untracked work that has no other
  copy.

The team's agent definitions state this boundary. **Put it, word for word, in the brief of every general-purpose or
built-in agent you dispatch**, the spec writer included, because those agents have no definition to carry it.

## The team

| Role | Agent | Model | What it gets from you |
|---|---|---|---|
| Spec writer, only where a roadmap node has no spec | general-purpose, working to `planning-session` | Opus, passed as `model: opus` | The vision, the roadmap node, the code and TypeScript it touches, and the boundary above. It returns a decision spec for you to approve or put to the user. |
| Writer and editor | `cpp-implementer` | Sonnet | The work. It returns every draft and revision unbuilt. A revision goes to a fresh implementer unless the last one's cache is warm (`arc-lead`). |
| Build and test | `cpp-verifier` | Haiku | The run: the tree, the expectation, the filters with their timeouts, and the baseline. You dispatch it on every build, and its record is a lead to check (`arc-lead`). |
| Review: shape and conventions | `cpp-style-decomposition-reviewer` | Opus | The commit range and the spec it answers to. |
| Review: safety and correctness | `cpp-safety-correctness-reviewer` | Sonnet | The commit range, the spec and the TypeScript it answers to. |
| The Opus audit (`arc-lead`) | `cpp-safety-correctness-reviewer` | Opus, passed as `model: opus` | The audit range and the audit mandate. |

**Why these models:** Sonnet suffices for implementation under a written spec and for safety review. Opus is clearly
better at style-and-decomposition review, and is otherwise spent before implementation, on a missing spec, and in the
periodic audit.

Every member but the spec writer is a defined agent, so its brief carries no standing rules: the definition holds
them. Pass `model` only where the table says so.

**Where the harness loads no definitions or skills** (SSC.F146), dispatch each member as a general-purpose agent whose
brief names its role and holds the boundary above. [delegate-sop](../../rules/delegate-sop.md) has it run
`python Scripts/role.py <role>`. The Model column and the definitions' tool limits are then lost, an accepted cost
(SSC.D517).

## Order of work: review before the build

Nothing is built until it has been reviewed. A finding that lands before the build costs no rebuild.

0. **Spec the node, if it has no spec.** Dispatch the spec writer. Approve its spec under the roadmap rule, or put it
   to the user, before anything is written. Record the dispatch as a decision naming the node.
1. **Write.** The implementer writes the tests and the code together and returns the draft **unbuilt**.
2. **Review.** Confirm each draft or revision is a clean commit. Dispatch both reviewers independently in parallel.
   The lead schedules extra lint where useful. Reviews can proceed without a lint run (SSC.D307).
3. **Revise**, under `arc-lead`'s review loop.
4. **Build.** Dispatch one `cpp-verifier` at a time (SSC.D196). Require a passing full `check` on the clean commit
   for every build, including repairs. Count the check inside a verification sweep once for that sweep. Send the
   record to the implementer by path when it shows failures.

**When protocol requires a review after a revision, do not build until at least two edit stages (a write or a revise)
have passed since the last build.**

- Allowed: `WRITE REVIEW REVISE BUILD REVIEW REVISE REVIEW REVISE BUILD`.
- Not allowed: `WRITE REVIEW REVISE BUILD REVIEW REVISE BUILD`.

**A repair that protocol does not send back to review goes straight to the rebuild.** When the reviewers were
satisfied and the build fails on a blip, such as a missing include, the order is fix, rebuild, move on. A build
failure is never by itself a reason to change the implementer's model.

## Compile cost

**Compile cost decides when and how a change is made, never whether the right design is made.** Batch a change to a
widely included header into the unit's next build. A finding is declined only on its merits, never for its cost.
