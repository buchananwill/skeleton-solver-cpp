# Working in skeleton-solver-cpp

Read [CLAUDE.md](./CLAUDE.md) before exploring or changing this repository. It is the shared source of project
rules, including the clean-room boundary, upstream parity, determinism, library isolation, verification and branch
policy. If you cannot read it, report that before proceeding.

Keep searches within permitted paths. Never inspect Unreal Engine material or the retired `ue-src/` tree, invoke
`ue-reference`, or use an engine-exploring agent. Never run `git clean` or `git stash --all` here.

## Delegate entry point

If dispatched as a delegate, skip the lead's session bootstrap and generic task table below. Read the full assigned
role file before starting its procedure. Follow the body in order, including its preliminary steps, skill loading,
exclusions and conditional instructions. The front matter describes routing and can omit required skills.
Load each requested skill in full from the shared source below, reading in sections if output is truncated.
Preserve any role-specific limits on further reading. Use the role's reporting procedure for missing inputs.

## Start a fresh session as lead

This is a host-independent C++20 straight-skeleton port. The TypeScript solver is the read-only reference until
parity. Use the checkout and current handover for progress. The README and roadmap can lag implementation.

1. Check the branch, commit and local edits with `git status -sb` and `git log -1 --oneline`. Preserve existing work.
2. Read the [journal skill](./.claude/skills/journal/SKILL.md). For project work run `python Scripts/journal.py brief`.
   If the worktree has no selected arc, run `python Scripts/journal.py --arc standalone-solver brief` for this port.
   Follow its reading order for the task. Use `section manual` when resuming an arc. Keep any one-call arc override
   before the subcommand. Check the handover against the current branch before acting. A handover supplies context,
   never authority to resume unrelated work.
3. Select the task guidance below. Run `python Scripts/dev.py agent-check` to diagnose missing instructions or skills
   on a new machine. If the development environment is unavailable, the same inventory runs with plain Python via
   `python Scripts/agent_context.py`.

## Choose guidance by task

Read the relevant files directly if your client does not discover skills under `.claude/skills/`. For a named role,
follow its specific skill list and exclusions over the general task table. Otherwise combine applicable rows.
Follow the linked instructions and preserve their rule identifiers when citing them.

| Task | Read before starting |
|---|---|
| Plan, write or review C++ | [cpp-style](./.claude/skills/cpp-style/SKILL.md), [cpp-safety](./.claude/skills/cpp-safety/SKILL.md), [low-entropy-design](./.claude/skills/low-entropy-design/SKILL.md) and [spec-fidelity](./.claude/skills/spec-fidelity/SKILL.md) |
| Draft a plan or decision spec | [planning-session](./.claude/skills/planning-session/SKILL.md) |
| Review code and report findings | [review-format](./.claude/skills/review-format/SKILL.md) |
| Work on tests, fixtures, oracle comparisons or test seams | [cpp-testing](./.claude/skills/cpp-testing/SKILL.md) |
| Work on notes, spec status or issue lifecycle | [notes-protocol](./.claude/skills/notes-protocol/SKILL.md) and [schema](./Notes/_schema.md) |
| Bootstrap a journal session, look up or record decisions and findings | [journal](./.claude/skills/journal/SKILL.md) |
| Lead a C++ arc | [standing-cpp-team](./.claude/skills/standing-cpp-team/SKILL.md) alongside [arc-lead](./.claude/skills/arc-lead/SKILL.md) |

Use the [notes index](./Notes/_index.md) to locate specifications. For journal context use
`python Scripts/journal.py brief` and `python Scripts/journal.py show <id>`. Never read a journal end to end.

## Delegation during C++ arcs

When leading a C++ arc, launch delegates whenever `standing-cpp-team` and `arc-lead` call for them. This is
standing authorisation for that workflow unless the user directs otherwise. Follow the team's dispatch order,
fresh-context rules, clean-commit checks and review-before-build requirements. Dispatch the two reviewers in
parallel and independently. Start fresh delegates without inherited conversation history
(in Codex, use `fork_turns="none"`). Pass the role path, this entry point, the required boundary and the assignment
inputs explicitly. For independent reviews of the same role, use the same brief, revision and reference material.
Keep previous reviewers' conclusions out of a fresh review unless the role calls for them.
Delegates stay within their assignment and leave team coordination to the lead.

Give each delegate the inputs specified by the team skill. Include its clean-room boundary verbatim in every
general-purpose or built-in delegate brief. For a named role, explicitly direct the delegate to read the complete
linked role file and its required skills before acting. Use the same rubric, rule identifiers, evidence standards,
reporting scripts and finding format as Claude. Do not replace the role file with a summary in the brief.

Map client-specific tools to available equivalents within the role's permissions. Disclose unavailable model or
tool requirements and any unmet review gates. Never count a substitute as a model-specific audit.

## Roles and skills

Use the role body as the assignment instructions. Model names, colours and tool names belong to Claude Code.
Preserve access limits and independent reviews. A self-review cannot stand in for another reviewer.

The authoritative role instructions are the [implementer](./.claude/agents/cpp-implementer.md),
[correctness reviewer](./.claude/agents/cpp-safety-correctness-reviewer.md),
[style reviewer](./.claude/agents/cpp-style-decomposition-reviewer.md) and
[verifier](./.claude/agents/cpp-verifier.md). The team skill defines the spec writer and arc lead assignments.

Resolve skills from `.claude/skills/<name>/SKILL.md`.
A matching name in another client does not establish matching content. Use a mirror only if verified identical.
The lead checks the actual loaded skills against the role body using existing reports or a separate handover.
Record missing or partial loads and follow the role's failure procedure. An inventory pass only checks availability.

## When working outside Claude Code

Do not assume Claude permissions, hooks or delegation run in your client. Apply the same project boundaries to
searches, scripts and delegated work. Use the [role descriptions](./.claude/agents/) for corresponding assignments
when delegation is available and authorised. Report missing skills or independent reviews that affect the task.

Run commands from the repository root. If automatic checks did not run, perform their equivalents yourself.

- After editing covered C++ files, run `python Scripts/dev.py format <path>` on the files you edited.
- After editing notes, run `python Scripts/notes_schema.py check`.

Follow the [command and verification rules](./CLAUDE.md#commands) for the work performed. Report which checks ran,
their outcomes and any checks still outstanding.

Use `python Scripts/dev.py validate-changes` for a read-only selection of checks on staged, unstaged and untracked
work before committing; foundation decision 97 says which checks a change selects. It refuses a file staged and changed
again, so stage a change only once it is final. The full review and verification requirements in CLAUDE.md still apply.
