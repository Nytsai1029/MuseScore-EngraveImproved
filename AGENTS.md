# AGENTS.md

Instructions for every coding agent in this repository. Claude Code loads them through `CLAUDE.md`.

MuseScore Engrave Improved is a fork of MuseScore Studio 4.6.5 for finer control over engraving: spacing, ledger
lines, beams, slurs, ties, text. It is a large C++17 / Qt 6 app built with CMake and Ninja. Its scores are saved as
`.msdz` instead of `.mscz`, which keeps the data of the fork apart.

## Where to look

Read the guide of a module before you edit there:

- `src/engraving/AGENTS.md`: score model, layout, style options, file format.
- `src/notation/AGENTS.md`: editing, Engraving Options, Atelier interface.

Follow these procedures (`.agents/skills/<name>/SKILL.md`) when the task needs them:

- `run-tests`: build and run a unit test suite, compare with the known failures, update reference files.
- `check-export`: export without a screen, compare pictures before and after a change.
- `check-ui`: operate the installed app with a script and look at screenshots.
- `update-translations`: after adding, changing, or removing any user-facing string.

`docs/code-style.md` has the code style.

## Approach

- Reason from first principles, and don't assume the stated ask is the real goal. If the motivation is unclear, stop
  and discuss. If the goal is clear but the proposed path isn't the shortest, say so and suggest a better one.
- The maintainer writes specs in Chinese. Reply in the language the user writes in.
- Read nearby code first and keep edits to the requested behavior.
- Other sessions often work in the same checkout. Never revert, overwrite, or commit changes you did not make.
- Don't add or restore online features (cloud, publishing, Learn, Muse Hub). They were removed on purpose. The one
  exception is the update check (`src/framework/update`), which reads the GitHub releases at startup and on request.

## Build and run

```bash
./ninja_build.sh -t installdebug   # first time: configure, build into build.debug/, install into build.install/ (long)
ninja -C build.debug mscore        # after a C++ change
ninja -C build.debug install       # refresh the installed app
build.install/mscore.app/Contents/MacOS/mscore   # run this one, not the binary in build.debug/
```

- Unity builds are on, so a one-line change recompiles a whole chunk. `src/engraving` is built without them.
- Debug builds have line tables only. Configure with `MUSESCORE_DEBUG_INFO=full` to inspect local variables in `lldb`.
- `./ninja_build.sh -t compile_commands` writes a compile database without unity chunks to `build.tooldata/`, for
  clangd.
- Check `pgrep -fl MacOS/mscore` before you install. Don't replace the bundle while the maintainer's app is running.
- Keep only the Debug build in the repository. A release build takes several GB.

## Verify

Run the narrowest step that proves the change, then go as far as the change warrants:

1. `git diff --check`
2. The test suite of the module (`run-tests`). Add focused regression data for a layout, import, playback, or export
   bug.
3. `ninja -C build.debug mscore`, then `ninja -C build.debug install`.
4. An export (`check-export`) for rendering, import, and export changes.
5. Screenshots and the QML errors in `app.log` (`check-ui`) for interface changes.

Report warnings of the environment as such, not as failures. If a test target can't be built or run, say so.

## Architecture

- `muse::*` in `src/framework/` is the reusable framework and knows nothing about music. `mu::*` is the app. Never
  reach from the framework into app code.
- Layers: `framework` → `engraving` (score model and layout, runs headless) → `notation` (editing, commands, UI) →
  `appshell` (assembles the app). `project` (open, save) and `importexport` sit alongside.
- Modules meet only through interfaces. `registerExports()` in `<name>module.cpp` calls
  `ioc()->registerExport<IFoo>(moduleName(), impl)`, and consumers use `ioc()->resolve<IFoo>()`. Don't include the
  internals of a sibling module.

## Strings

Every user-facing string is translatable, in sync with `share/locale/musescore_en.ts`, and translated into Simplified
Chinese in `share/locale/musescore_zh_CN.ts`: the maintainer runs the app in zh_CN. Never edit `musescore_en.ts` by
hand, and never touch the files of other languages, which are those of MuseScore Studio. `update-translations` has the
steps.

## Gotchas

- **Never run the app with `-F` or `-R` on macOS.** They wipe the maintainer's real preferences
  (`~/Library/Preferences/org.musescore.MuseScore4Development.plist`). A different `HOME` does not isolate a run.
- Unity builds can hide a missing `#include`; the `compile_commands` build exposes it.
- A failed assertion only logs `ASSERT FAILED` and carries on (`MUSESCORE_SOFT_ASSERTS`). Look for that line in the
  log.
- Write temporary scores and exports outside the repository, or to `tmp/`. Never stage `tmp/` or scores at the root.

## Commits and PRs

- Write [Conventional Commits](https://www.conventionalcommits.org/) in English, subject and body: `type(scope):
  outcome`, where the outcome is what the user sees. Types: `feat`, `fix`, `refactor`, `perf`, `docs`, `build`,
  `test`, `i18n`, `chore`. The scope is the module; leave it out when a change spans several. Example:
  `fix(engraving): keep hanging grace notes in place after a line break`.
- Older commits have Chinese subjects. Don't copy that format and don't rewrite them.
- Commit on `main`. Create a branch or a PR only when asked, and push only when asked.
- One change per commit. Check `git status --short` and `git diff --stat`, then stage only related files.
- If a string changed, `musescore_en.ts` and `musescore_zh_CN.ts` go into the same commit.
- Never credit an AI assistant: no `Co-Authored-By` trailer, no "Generated with" line. Remove any that a tool adds.
- A PR states the problem, the fix, the affected modules, and the verification commands, with screenshots or exported
  files for rendering and interface changes, and names any test target that could not be run.
