@AGENTS.md

## Claude Code

- Use plan mode before you change the file format (`src/engraving/rw/`) or style defaults
  (`src/engraving/style/styledef.cpp`). Such a change reaches every reader version and every saved score.
- Put temporary scores and exports in the session scratchpad.
- `.claude/skills/` links to `.agents/skills/`. Edit the files there: a link can't be written through.
- `.claude/settings.json` turns off commit attribution, and blocks edits of generated `.ts` files and runs of the app
  with `-F` or `-R`. If one of these stops you, don't work around it.
