# Delegate SOP

A delegate here may inherit `CLAUDE.md` and this folder but no skills, agent definitions or hooks (SSC.F146). An agent
whose harness loaded its definition and skills does nothing differently.

- **A brief that names you as a role**, not one that merely mentions a role: run `python Scripts/role.py <role>` before
  anything else, and treat its output as your definition and your loaded skills. Its last line is your `Receipt:`. A
  long output arrives as a preview and a saved file: read that file to its end.
- **A skill your definition or brief tells you to follow that `role.py` did not print**, such as `notes-protocol` for a
  debrief: read `.claude/skills/<name>/SKILL.md` whole. The Skill tool's failure is no excuse to skip it.
