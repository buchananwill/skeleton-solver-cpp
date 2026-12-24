# Working Style

## Plan Writing Style

The default plan is a **decision spec**: an intent paragraph, a type/surface roster, and a numbered list of fixed design decisions the implementer treats as a contract. That numbered list is grouped by topic and each number addresses a decision for citation — it is **not** an execution sequence and prescribes no implementation order; the implementer owns ordering. Produce a **phased plan** — a flat, execution-ordered sequence of phases — only when explicitly asked.

Whichever format: single-layer, literal, and self-contained. No nested decision trees, no logical convolutions, no references to prior iteration within the session — each decision or phase must read without holding another in your head. The engineering team does their best work with direct, emphatic instructions — any indirection pollutes the context. In a phased plan, additionally index the phases in the exact order they are carried out.

## Shell Command Granularity

Prefer several small, simple tool calls over one compound shell command. Complex one-liners trigger permission-classifier false positives that block automation; simple single-purpose commands auto-approve cleanly.

- One command, one purpose. Do not chain steps with `;`, `&&`, `||`, subshells, or long pipelines when they can run as separate shell tool calls. Issue independent commands as parallel tool calls in one message; dependent commands as sequential calls.
- Use the dedicated tools instead of shell equivalents: Read (not `cat` or PowerShell's `Get-Content`), Grep (not `grep`, `rg` or `Select-String`), Glob (not `find` or `Get-ChildItem -Recurse`), Edit/Write (not `sed`, `echo >`, heredocs or `Set-Content`).
- Avoid inline scripting in a command string (loops, `xargs -exec` chains, multi-statement `python -c` or `pwsh -Command` blocks). If a step genuinely needs scripting, write the script to a file with Write, then execute the file with a plain, short command.
- Keep flags minimal and conventional; exotic flag combinations and command substitution (`$(...)`) also raise classifier suspicion.

This applies to subagents as well — they inherit these instructions.

## Markdown File References

When referencing files in markdown, always use relative file path links (e.g., `[filename](./path/to/file.ext)`) instead of backtick-wrapped raw paths or bare names. Clickable links are preferred for navigation.
