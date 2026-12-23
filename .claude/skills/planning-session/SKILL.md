---
name: planning-session
description: Use whenever the user asks to plan, draft a plan, write a plan, make a planning doc, or says things like "let's plan X", "plan out Y", "what's the plan for Z", "write a plan for", "planning session", "let's design Y before building it", "I want to think through X first". The default deliverable is a compressed decision spec — a roster of every settled type and function declaration, shown in code blocks, plus a numbered list of fixed, atomic requirements written in plain natural language that the implementer treats as a contract — not a step-by-step phased plan. A sequenced multi-phase plan is an alternative format, produced only when the user explicitly asks for one ("phased plan", "sequenced plan", "split into phases"). Also use when the user asks to split a plan, run the splitter, or prep a plan for dispatch — "split the plan", "run the splitter", "split for dispatch", "ready for dispatch", "split into phases" all trigger this skill, since the post-approval split is part of the phased-plan workflow this skill owns. Trigger eagerly — any mention of "plan", "planning", or "splitter" in a work context means this skill, unless the user is clearly asking about a pre-existing plan for reading or reference. The plan is the entire deliverable of the session — this skill authors a markdown plan file in Notes/ inside the current repo. Never implement the plan in the same session. Never run code, touch source files, or scaffold anything outside Notes/. The iteration loop is on the plan file itself, not in chat.
---

# Planning Session

## The core idea

A planning session has exactly one deliverable: a markdown plan file written into the current repo. Your job is to get that file written, then step back so the user can read it and fire edits back at you.

This skill exists to prevent the "I plan → I get auto-accept edits → I execute" slide. Writing a plan is not a prelude to implementation in the same session. When the plan file is saved, the turn ends with a pointer to the file — nothing more. Implementation happens later, in a different session, under a different agent. That's not your concern here.

The reason this rule is strict: the value of a planning session is that the plan becomes a committed, reviewable artifact in the repo that the user can iterate on as a file. If you slide into execution, the plan never lands as that artifact — the user loses the file they wanted, and any downstream executor (a container agent, a teammate, a future session) has nothing to work from. Starting to implement also shifts you into an edit-heavy mindset where you stop thinking about the plan as a whole and start optimizing for the next keystroke. The user has flagged this as a recurring failure mode — protect against it.

## Two formats — the default and the alternative

There are two shapes a plan can take. **Default to the decision spec.** Produce the phased plan only when the user explicitly asks for one.

**Decision spec (default).** A compressed, high-density document whose contract is a roster of types plus a numbered list of fixed design decisions and invariants. It carries **no implementation sequence** — the implementer owns the order of work. This is the format that has produced good outcomes with low review friction: every line carries a real decision, there is nothing to bikeshed about step ordering, and the numbered decisions are individually auditable. Make this the deliverable unless told otherwise.

**Phased plan (alternative, on explicit request only).** A flat, linear sequence of phases, each a commit boundary with Outcome / Types / Work / Verification. Use this **only** when the user explicitly asks — "phased plan", "sequenced plan", "step-by-step plan", "split into phases", "break it into phases". Do not silently switch to this format because a task *feels* sequential. If you genuinely believe a task is a pure linear migration where ordering is the hard part and the decision spec would hide that, you may say so in one sentence and let the user choose — but the default remains the decision spec until they pick.

The two meta-phases below, the where-it-goes rules, the fully-qualified-name rule, the sign-sensitive discipline, and every no-execute guardrail apply to **both** formats. The format-specific anatomy is in the two dedicated sections that follow.

## The two meta-phases of a planning session

**Meta-phase 1 — discussion → draft.**
Talk through the problem with the user. Ask real questions about unknowns. When you have enough to write a first draft, write the file. Tell the user the path. Stop.

**Meta-phase 2 — user reads → you edit the file.**
The user will respond with feedback on the draft. Apply those edits to the plan file directly using Edit. Don't restart, don't re-draft from scratch unless asked, don't summarize the plan back into chat. Edit the file, report what changed in one line, wait for the next round.

The iteration loop lives on the file. Chat is scaffolding around it. The file is always the source of truth — never let a chat summary drift out of sync with it.

## Where the plan goes

Plans live under `Notes/` in the current repo. Use subfolders when the project is complex enough to warrant grouping by sub-domain or workstream. If a subfolder pattern already exists inside `Notes/`, follow it. Don't invent a new structure on top of an existing one.

The current working directory is the target repo. Don't ask which repo — just use cwd. If cwd clearly isn't a repo (no git, no obvious project shape), flag that to the user before writing.

## Filename convention

`describe-the-plan-content.md` — a kebab-case slug that describes what the plan is about. No dates, no numbers, no prefixes. The filename is the plan's identity, so make it specific: `trigger-mission-absorption-decisions.md`, not `trigger-plan.md`. `refactor-auth-middleware-to-jwt.md`, not `auth-plan.md`. A stranger reading the notes folder should be able to tell what each file is about from the filename alone. Decision specs often read well with a `-decisions` or `-design` tail, but that's a habit, not a rule.

---

# The decision spec (default format)

A decision spec fixes **what is true of the finished system** and leaves **how to get there** to the implementer. Its contract is two things: the **roster** of types/surfaces the design introduces or changes, and the numbered list of **decisions** — each a single dense sentence stating a fixed choice or invariant. Reviewing the spec means reading those decisions one by one; that is exactly why it audits cleanly.

**Load the `low-entropy-design` skill by name before drafting a decision spec, and design against it.**

The spec contains design only. It does not address who executes it, in what order, or how their environment persists work — that hand-off context is attached downstream at dispatch, not authored here.

## What makes a spec valuable

The approver reads a spec by skimming it, and must be able to spot at once anything they do not yet understand or do not approve of. Every line that is slow to comprehend dilutes their attention away from the things they genuinely do not understand, towards things that are merely badly written. Three properties keep a spec fast to read:

1. **Behaviour is plain natural language, with the project's DSL where it sharpens precision.** Terms such as `Amenity Buff`, `Deck` and `Behaviour` are well defined in the code base; write them capitalised or in `code` quotes and use them in place of a longer paraphrase. Never invent a term the code base does not define.
2. **Every type and function declaration is a code block.** Fields, enum cases, interface methods, function signatures, table and column definitions — shown as declarations in the language they will be written in, never re-encoded as English. A reader parses a declaration at a glance and cannot misread it.
3. **Requirements are numbered, atomic and self-contained.** One requirement, one numbered item, readable without holding any other item in mind.

Check each draft against all three before saving it.

## Frontmatter and identity

**If the project provides a `notes-protocol` skill, load it before writing front matter or changing a status** — the
project's notes schema then governs the front matter below, including any edge naming the document the spec narrows.

```yaml
---
title: "<Subject>: Fixed Design Decisions"
type: decision-spec
status: proposed
---
```

`type: decision-spec` is the dedicated identity for this format — it keeps decision specs filterable and distinct from broader `design-vision` docs. `status: proposed` marks it written and awaiting the approver's first read.

## Anatomy

Use this as a strong default. Sections 1 and 4 are conditional (include them when the work introduces/changes types, or deletes/replaces existing code). Section 2 is the heart and is always present. Section 3 is strongly encouraged — sharp scope edges are part of what makes a spec auditable.

```markdown
# <Subject>

<Intent paragraph. Two to four sentences: what this design builds or changes and why.
State explicitly what the document fixes — the roster (§1) and the decisions (§2).
Say plainly that it fixes declarations (§1, in code blocks) and behaviour (§2, in
numbered requirements), and carries no function bodies.>

## 1. Type Roster
<Group by owner/subsystem under a bold label or sub-header. Under each group, one fenced
code block per file, each headed by that file's path, in the language the code will be
written in, together stating every type, field, enum case, interface and function
signature the design introduces or changes, with a short trailing comment where a
declaration's role is not evident. Where an existing
declaration changes, show the new declaration with a `was:` comment. Entities that are
not declarable in code (files, assets, subsystems) get one line each: fully-qualified
name, em-dash, role in one clause. Never re-encode a declaration as prose.>

## 2. Decisions / Specification
<A numbered list. Each item is ONE self-contained requirement in plain natural language,
using the project's DSL terms, stating a fixed decision or an invariant — often with the
reason it holds folded into the same sentence. Bold the operative term. The list is
grouped by topic, NOT ordered by execution. Each number is individually citable so the
user can audit requirement-by-requirement. A requirement may cite a §1 declaration by
name; it states the behaviour, and never restates the declaration.>

## 3. Deferred (explicitly out of scope)
<Bullet list of what is excluded from this version, each with a one-line why-deferred.>

## 4. Retirement
<What gets deleted or relocated. Name the types/files explicitly.>
```

## Writing good decisions

- **One sentence, one decision.** If a line needs an "and also", it's two decisions — split them so each gets its own number.
- **State the invariant, then why it holds.** The density comes from folding the justification in: "the ledger is **first-time-only** — a repeat publish is dropped, which is what anchors `ElapsedSince` to the first occurrence" beats two separate sentences.
- **Bold the operative term** so the eye lands on the choice, not the connective tissue.
- **Decisions are self-contained.** A reader auditing decision 17 should not have to hold decisions 3 and 11 in their head. Restate the local fact rather than back-referencing by number, and never refer to prior iteration within the session: that indirection pollutes the reviewer's context.
- **Group by topic, not by time.** The number is an address for citation, not a step counter. Cluster related decisions; don't pretend the list is an execution sequence.
- **Declarations in code blocks, never in prose; bodies nowhere.** A settled type, field list, interface or signature belongs in a fenced code block in the Type Roster, and a requirement never re-describes it in English (see *Code in a decision spec* below). What to cut is the implementation *body*. The sole exception is the sign-sensitive worked example below.

## Code in a decision spec

A decision spec is not a code-free document — it is a **body-free** one. The distinction that matters is **declaration versus implementation body**, not **code block versus prose**, and it holds in every language: C++ headers, TypeScript types and signatures, SQL DDL and function signatures.

The spirit of the format is to spend the plan's space on the minimal set of design choices that do *not* trivially follow from the objective — and the name and interface of a type is exactly such a choice. A struct's fields, an interface's method signatures, an enum's cases, a class's inheritance and public surface: these are settled declarations the implementer must match exactly. A fenced code block is the clearest, densest way to pin them down, so **prefer a code block to prose whenever you are describing a fixed interface.** Writing "the struct holds a float `Elapsed`, a bool `Consumed`, and a pointer to the owning manager" as a run of prose clauses is strictly worse than showing the three-line declaration — it costs more space and is easier to misread. The historical failure this format was built to kill is verbose prose; do not resurrect it by re-encoding a header as English to dodge a code fence.

What stays out is the implementation body — the code that fills in *how* a declared surface behaves. Function bodies, SQL function bodies, control flow, loop internals, the step-by-step of an algorithm: these belong to the implementer, not the spec. Hold this line with one test: a **declaration** is what a caller or reader of the finished code sees without opening the definition (a C++ header's content; a TypeScript `type`, `interface`, exported signature or enum; a SQL `create table`, enum, or function signature with its return type), and it belongs in a code block. A **body** is what only the definition sees, and it doesn't. The single exception is the sign-sensitive worked example — a short body-level trace included deliberately as a tripwire, per the shared discipline below.

Behaviour that a declaration cannot express — what a function does, when it refuses, what an invariant is — is stated in the numbered requirements in plain natural language, in the project's own DSL terms.

So: reach for a code block to state a settled type or interface. Do not reach for one to write a function body.

## The Type Roster

The roster is the design's vocabulary made explicit, and it is code. Group by the subsystem or owner that holds each entity, under a bold label or sub-header. **Each file gets its own fenced code block, headed by the file's path**; never one long block that marks file boundaries with comments. Together the blocks state every type, field, enum case, interface and function signature the design introduces or changes, using fully-qualified names where the language has them, with a short trailing comment where a declaration's role is not evident. When an existing declaration changes, show the new declaration with a `was:` comment. Entities with no code declaration — files, assets, subsystems — get one line each: fully-qualified name, em-dash, a single clause naming its role. The roster is declarative — nouns and their shapes, never steps — and it is never prose standing in for a declaration.

---

# The phased plan (alternative — only on explicit request)

Produce this format **only** when the user explicitly asks for a phased / sequenced / step-by-step plan, or asks to split into phases. Otherwise the decision spec above is the deliverable.

A phased plan is a flat, linear sequence of **Phases**. A Phase is a commit boundary: when the engineer finishes a Phase, they commit. Most plans are under 10 phases. If you find yourself writing more, that's a signal the plan is too big — raise it with the user and discuss splitting rather than pushing through.

Phases are indexed in the exact order they execute. Single-layer. No nested decision trees, no "if X then Y else Z" branches, no "revisit this after Phase 4" back-references, no forward references to later phases. The engineer should be able to start at Phase 1 and walk straight through without holding prior context in their head. If a step depends on information from an earlier phase, restate it locally rather than referring back.

## What each Phase must contain

- **Outcome.** A testable behavior that is true when this phase is done. Write it as something the engineer can check, not as a vague goal. "The `/api/health` endpoint returns 200 with body `{status: \"ok\"}`" beats "health checks work".
- **Types.** Concrete type signatures, data shapes, interfaces introduced or modified in this phase. If existing types change, show before and after.
- **API specs.** Function signatures, endpoint shapes, message formats, module interfaces. Precise — no "something like" or "roughly".
- **Work.** The concrete steps taken in this phase, in the order they happen.
- **Verification.** How the engineer confirms the Outcome holds — a test to run, a command to execute, a manual check.

## The code-detail dial

Lean, but not imprecise. Two failure modes to avoid:

- **Too shorthand.** Shorthand invites the engineer to speculate about what you meant, and speculation leads to drift. If a detail matters, spell it out.
- **Too prescriptive.** Writing out full function bodies pre-empts the engineer's judgment and turns the plan into a transcription exercise. The engineer is still making local decisions.

The sweet spot: specify the contract (types, signatures, observable behavior), leave the implementation body. If a piece of implementation is genuinely non-obvious — a tricky algorithm, a subtle invariant, a specific library call that matters — write a short snippet or a precise prose description for that piece only. Otherwise trust the engineer to fill it in.

## Phase separators

Place the literal marker `<!-- PHASE-BOUNDARY -->` on its own line immediately before the start of each phase — including Phase 1. So one marker sits between the shared preamble (Goal, Context) and Phase 1, and one before every subsequent phase. Never anywhere else: not after the last phase, not inside a phase body. The marker is an HTML comment, so it disappears in any rendered Markdown view; its only audience is the post-approval split tool, which uses each marker as the start of a new phase file. Keeping the marker reserved exclusively for this purpose means the split is deterministic and the tool needs no human judgment to find phase boundaries.

These markers belong **only** to the phased plan. A decision spec is a single handoff file and is never split — do not put `<!-- PHASE-BOUNDARY -->` markers in one.

## Suggested phased-plan layout

```markdown
# <Plan title>

## Goal
One or two sentences: what this plan builds and why.

## Context
Only what the engineer needs that isn't obvious from the code: existing constraints, prior decisions that shaped the approach, explicit out-of-scope items. Skip this section entirely if there's nothing non-obvious to say.

<!-- PHASE-BOUNDARY -->

## Phase 1: <short descriptive name>
**Outcome:** <testable behavior that is true when this phase is done>

**Types / APIs:**
<concrete type signatures, function signatures, data shapes>

**Work:**
- Step
- Step
- Step

**Verification:** <test to run, command to execute, or manual check>

<!-- PHASE-BOUNDARY -->

## Phase 2: <short descriptive name>
...
```

The phase-header separator may be a colon (`:`), hyphen (`-`), en-dash (`–`), or em-dash (`—`) — match whatever the local repo's existing plans use. The split tool accepts all four; pick what reads cleanly in the project's prose style.

## After approval — splitting into per-phase files

This applies to the **phased plan only**. Once the user signals the plan is approved and ready for dispatch, the plan file gets split into a directory of per-phase files plus an `_index.md` that retains the shared preamble. This split is mechanical and is performed by a bundled script, not by hand.

Run, from the repo root:

```bash
python .claude/skills/planning-session/scripts/split_plan.py <relative-path-to-plan.md>
```

The script reads the plan, splits on the `<!-- PHASE-BOUNDARY -->` markers, creates a sibling directory named after the plan (basename without `.md`), writes `_index.md` (frontmatter + shared preamble + numbered links to each phase file) and one `phase-N-<slug>.md` per phase (frontmatter + promoted H1 + a backlink to the index + the phase body), then deletes the original plan file. Pass `--keep` to preserve the original. Relative markdown links inside the plan are rewritten to add one `../` so they still resolve from the new directory depth. The script also walks the surrounding git repo and rewrites every other markdown file's links that pointed at the old plan path so they now point at the new `_index.md` — anchors and link titles preserved.

The split is a one-way transformation. Once split, iterate on the per-phase files directly — don't try to re-merge and re-split. If you need to adjust the plan structure significantly, do it before splitting.

---

# Shared discipline (both formats)

## Fully qualified names

Every function, type, class, namespace, enum, or variable referenced in a plan must use its fully qualified name — the complete namespace path from root. `UE5Coro::Async::PlatformSeconds`, not `Async::PlatformSeconds`. `FMassEntityManager::BatchCreateEntities`, not `BatchCreateEntities`.

The engineer executing this plan may not share your context. A partial name forces them to guess which namespace you meant, and when a search for the partial name returns nothing, they either waste time hunting or improvise a substitute. Both outcomes corrupt the plan's intent. The fully qualified name is the one that compiles — write that one.

## Sign-sensitive logic

Some decisions and phase bodies hinge on direction: thresholds that return one outcome above a value and another below, comparisons that gate one branch versus another, polarities of deltas, max-vs-min selectors, "consumes" vs. "produces" flows, increment vs. decrement, ascending vs. descending sort. These are sign-sensitive, and they are the easiest place in a plan to ship an inverted contract — especially when the surrounding code already contains a structurally similar but semantically different mechanism that you can pattern-match onto.

Before committing a sign-sensitive decision, type signature, or comparison to the file, run this trace:

1. Pick one concrete scenario from the in-session dialogue. The more grounded in the user's own words, the better — the dialogue's scenarios are the contract you are writing against. Don't invent a fresh scenario for the check.
2. State the scenario's expected outcome in the dialogue's own terms: "a blue-tier skier should not be able to traverse this face", "the EMA should rise on a positive sample", "removing accommodation should stop accommodation-requiring guests spawning".
3. Mentally execute the proposed signature against the scenario's inputs. State the outcome your types produce — do the arithmetic on real numbers, not in prose.
4. Compare the two outcomes. They must match. If they don't, the types are wrong — fix them before writing the file.

Pattern-match contamination is the dominant failure mode here. If the surrounding code has an existing sign-sensitive mechanism that resembles your new one (a threshold guard, a polarity check, a similarly-named comparison), explicitly name the difference between the existing mechanism and yours before you trace. The existing mechanism's shape will pull your new mechanism into the wrong direction unless you have written the distinction down somewhere you can read it back. "My threshold looks like the existing EPSILON guard, but the existing one excludes degenerate faces and mine excludes too-fast faces — opposite end of the speed range" is the kind of distinction that has to be on paper, not in your head.

When a sign-sensitive concept recurs — the same threshold gates a kernel coefficient, a wrapper constant, a flood-fill predicate, and a verification assertion — write it once in canonical directional form and reference that one place. In a decision spec, that means a single decision line stated in canonical terms; in a phased plan, a single canonical statement referenced from each phase. Re-prosing the same idea multiplies the chance of compounding inversion: a single sign-flip at the start propagates intact through every restatement, because each restatement reinforces the wrong direction rather than re-deriving it from the dialogue.

When the sign-sensitive logic is non-trivial, include a short **Worked example** showing inputs, the comparison, and the outcome — inline in the relevant decision, or in a block inside the relevant phase. It survives into the executor's session as a tripwire: if their implementation produces the opposite outcome from what the example states, they catch the inversion at code time rather than at code-review time. This worked example is the one place a decision spec may carry more than a signature's worth of code.

## What to do, in order, during a planning session

1. Read the user's request. If critical information is missing (what they want, why, hard constraints), ask one focused round of questions. Don't interrogate — ask only what you need, wait for answers, then move on.
2. If the project has relevant existing code, read it before drafting. Grounded plans beat speculative ones. When you're about to write a type signature, function signature, or API spec that touches existing code, verify the existing shape first with Read or Grep.
3. Decide the format: decision spec by default, phased plan only if the user explicitly asked. Decide the filename slug and the target path under `Notes/`. Check whether an existing subfolder pattern applies.
4. Write the plan file with Write. One file. For a decision spec, use the anatomy above; for a phased plan, phases in execution order with boundary markers.
5. End the turn with a one-line pointer: `Plan saved to Notes/<path>. Read and fire back edits.` No summary. No next-step offer. No "shall I start on Phase 1?".
6. When the user replies with edits, apply them to the plan file directly with Edit. Report the change in one line. Wait for the next round.

## What not to do

- Do not implement any part of the plan in the same session. Not "just the first phase", not "a quick scaffold to validate the types", not "while I'm here". The plan is the entire deliverable.
- Do not create files outside `Notes/`. No stub source files, no config changes, no scaffolding.
- Do not run build commands, tests, or scripts against the repo. Execution happens later under a different agent.
- Do not summarize the plan back to the user in chat after saving it. They can read the file. Chat summaries drift from the file and create confusion about which is authoritative.
- Do not describe a type, field list, enum or signature in English. Show the declaration in a code block; a run of prose clauses naming fields and their types is a defect in a decision spec.
- Do not default to the phased plan, and do not silently switch to it because a task feels sequential. Decision spec unless the user explicitly asked for phases.
- Do not put `<!-- PHASE-BOUNDARY -->` markers in a decision spec, and do not run the splitter on one. The splitter is for phased plans only.
- Do not nest phases, create sub-plans, or link out to other plan fragments. Single-layer, linear, indexed. If the shape doesn't fit, the plan is too big — surface that and discuss splitting.
- Do not add dates, version numbers, or author fields to the plan. The filename and the git history carry that. (A decision spec's `type` and `status` frontmatter fields are the deliberate exception.)

## When this skill does not apply

If the user is clearly asking to read, reference, or discuss a plan that already exists — "what does the auth plan say", "remind me where we landed on the ingest design" — this skill does not apply. Read the file and answer their question directly.

If the user explicitly overrides the no-execute rule ("skip the handoff, just build it", "no plan needed, start now", "one-shot this"), honor the override. The rule exists to protect the user's default workflow, not to fight them when they want something else.
