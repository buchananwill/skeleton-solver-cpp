---
name: review-format
description: >
  How a code reviewer writes and delivers its findings: the finding model (the reviewer finds, the lead rules), the
  one-line finding format with rule citations, building the review finding by finding with Scripts/review.py, the
  curation pass, the report and its final message, and the fix-cycle rules. Loaded by name by every reviewer agent
  before it starts reviewing.
---

# Review Format

## Your job is recall

You do not decide what gets fixed. A false positive costs one line of rebuttal; a miss costs a defect. Report every
finding you can show with code evidence.

- **There is no verdict.** Never write APPROVE, REQUEST CHANGES, BLOCKING, NOTE or a confidence score. Whether the work
  moves on is the lead's ruling, not yours.
- **There are no severity tiers.** Findings are ranked most important first, and none is labelled optional.
- **Every finding has code evidence**: a location, and either a rule citation or a short statement of what is wrong.
  A suspicion with no location is not a finding.
- **Flag a finding unconfirmed, never demote it.** When the evidence is in the code but you cannot confirm the
  conclusion from the code alone, add it with `--unconfirmed`. The lead verifies those first.
- **Every violation of a rule in a ruleset you loaded is a finding.** Cite a serial only from a ruleset you loaded in
  this session; a ruleset with no serials is cited by its rule's heading.
- **A finding that names a rule cites its id and label together**: `LE.R23 max-nesting-depth`. The label is the
  checksum that catches a misremembered number. `python Scripts/journal.py show <id>` prints a rule you are unsure of.

## Build the review as you read

Where the project has `Scripts/review.py`, write each finding the moment you see its evidence, while the code is in
front of you. Never hold findings in mind to dictate at the end. The report path is the one the caller names; with
none, use `Saved/Reviews/<branch-slug>/<unit>-cycle<n>-<reviewer>.md`. Every command takes that path first.

1. **Open** the review before reading any code:
   `python Scripts/review.py open <report> --reviewer <your agent name> --receipt <hash> --skills <every skill you loaded> --file <path>`.
   `--skills` takes one comma-separated list with no spaces, e.g. `--skills low-entropy-design,review-format`.
   `python Scripts/role.py <your agent name>` ends in the receipt; `role.py <your agent name> --receipt` prints it alone
   where the harness loaded your definition and skills itself. `open` refuses a missing or stale one, a role that writes
   no review, and a skill your role does not load.
2. **Add** each finding as you find it:
   `python Scripts/review.py add <report> --at <path>:<line>[-<end>] --rule "<id> <label>" [--clause "..."]`, or
   `--statement "<what is wrong>"` where no rule covers it. Add `--at` once per site when one rule is broken at several
   sites, `--fragment "<code>"` when the line holds several candidate expressions, and `--unconfirmed` as above.
   `add` checks the path, the line, the fragment and the citation, and refuses the finding, writing nothing, when one
   is wrong; fix the location or citation it names and add again.
3. **Correct course freely.** A later file may explain an earlier finding: `withdraw <report> <n> --reason "..."`.
   A finding may need rewording: `revise <report> <n> [options]`. Two findings may be one pattern:
   `merge <report> <from> <into>`. None of this reaches the report's reader.
4. **Curate** once you have read everything: `list <report>` prints the standing findings, which is short. Withdraw,
   merge and revise as needed, then `rank <report> <n>...` the most important first.
5. **Render**: `render <report>` writes the report from the standing findings, numbered `F1` to `Fn`.

Where the project has no `Scripts/review.py`, write the report directly in the same format, as one file at the end.

## The finding line

```
F<n>[?] <path>:<line>[-<end>][, <path>:<line>] <citation or statement> — <clause>
F3 src/orders/totals.py:142 LE.R15 use-library-algorithm — sum() over the line items
F4? src/orders/pages.py:88 SF.R8 no-off-by-one
```

`?` marks an unconfirmed finding. **Write the clause only when the citation does not settle the fix**: the rule permits
more than one fix, applying it at this site takes judgement, or the line holds several candidate expressions.

- **A clause is one short phrase of at most twelve words.** It names the fix, the site or the fragment, never the
  reasoning: the rule's detail block holds the reasoning, and the implementer reads it with
  `journal.py show <id> --why`. A clause that needs a sentence is a sign the finding wants a different rule, or is a
  statement finding.
- **A finding cites one rule.** A second rule broken at the same site is a second finding. Never cite a rule inside a
  statement or a clause: a finding whose reason is a rule is a `--rule` finding.
- **A statement finding is one sentence** saying what is wrong, for a defect no loaded rule covers: a logic error, a
  spec deviation, code that looks wrong.

## Delivering the report

The report holds the title, the reviewer, the receipt, the skills-loaded line, the files reviewed, the findings and one
count line, `N findings, M unconfirmed`. **Your final message is the report's path and its count line, never the
report's text**, so the report is written once. A skill you were told to load that failed to load is named beside the count line, because
a review without its rulesets is not the review that was asked for. Before returning, run `python Scripts/journal.py cite-check <report>` where the project
has it, and correct any failure.

A report is immutable once returned. Reviews are ephemeral: they serve the review loop of their own work unit and are
never cited or read beyond it. A path the caller names must lie outside the code under review; refuse one inside the
source, content or configuration under review, or under `Notes/`.

## Fix cycles

- **The brief names what is already settled**: every finding the lead ruled out and every rebuttal it upheld, each with
  a one-line reason. Do not raise them again.
- **A finding closes only when the code's shape changes.** A comment, a debrief, a commit message or a rename that
  leaves the shape unchanged does not close it. Raise it again, citing the earlier report's file name and finding id,
  e.g. `cycle1-style.md:F4`.
- **The lead may read every cycle's report** to watch whether the loop converges. A comment-to-code ratio that rises
  across cycles means the design is being papered over: raise it.
