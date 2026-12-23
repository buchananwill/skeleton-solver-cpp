# Delegate SOP

A delegate here may inherit `CLAUDE.md` and this folder but no skills, agent definitions or hooks (SSC.F146).

- **A brief that names a role:** run `python Scripts/role.py <role>` before anything else, and treat its output as your
  definition and your loaded skills. Its last line is your `Receipt:`. A long output arrives as a preview and a saved
  file: read that file to its end.
- **A Skill tool failure is expected here, and is no excuse to skip a ruleset.** Read
  `.claude/skills/<name>/SKILL.md` whole instead.
- **Hooks do not fire here.** An implementer runs `python Scripts/dev.py format <path ...>` on the C++ it touched and
  `python Scripts/notes_schema.py check` after touching `Notes/`.
